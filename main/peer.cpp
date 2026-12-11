// SPDX-License-Identifier: GPL-3.0-only
#include "peer.hpp"
#include "sdkconfig.h"
#if CONFIG_LYRA_PEER
#include "peer_wire.hpp"
#include "life_stripe.hpp"
#include "wifi_input.hpp"
#include "mbedtls/ssl.h"
#include "mbedtls/version.h"
#include "psa/crypto.h"
#include "esp_random.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include <atomic>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
namespace {
std::atomic<int> state{0}; // idle, working, ping+life passed, failed, memory, mismatch
uint8_t credential[32]{};uint32_t address=0;
const int suites[]={MBEDTLS_TLS_PSK_WITH_AES_128_GCM_SHA256,0};
const unsigned char identity[]="vega";
struct Session {
 int fd=-1;mbedtls_ssl_config cfg;mbedtls_ssl_context ssl;psa_key_id_t mac=0;int64_t deadline=0;
 Session(){mbedtls_ssl_config_init(&cfg);mbedtls_ssl_init(&ssl);}
 ~Session(){mbedtls_ssl_free(&ssl);mbedtls_ssl_config_free(&cfg);if(mac)psa_destroy_key(mac);if(fd>=0)close(fd);}
 bool live()const{return esp_timer_get_time()<deadline;}
 static int tx(void* p,const unsigned char* b,size_t n){auto r=send(static_cast<Session*>(p)->fd,b,n,0);return r<0?(errno==EAGAIN||errno==EWOULDBLOCK||errno==EINTR?MBEDTLS_ERR_SSL_WANT_WRITE:MBEDTLS_ERR_SSL_INTERNAL_ERROR):int(r);}
 static int rx(void* p,unsigned char* b,size_t n){auto r=recv(static_cast<Session*>(p)->fd,b,n,0);return r<0?(errno==EAGAIN||errno==EWOULDBLOCK||errno==EINTR?MBEDTLS_ERR_SSL_WANT_READ:MBEDTLS_ERR_SSL_INTERNAL_ERROR):int(r);}
 static bool retry(int n){return n==MBEDTLS_ERR_SSL_WANT_READ||n==MBEDTLS_ERR_SSL_WANT_WRITE;}
 static void pause(){vTaskDelay(1);}
 bool open(){
  deadline=esp_timer_get_time()+15000000;fd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(fd<0||fcntl(fd,F_SETFL,O_NONBLOCK)<0)return false;
  sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(4627);a.sin_addr.s_addr=address;
  if(connect(fd,reinterpret_cast<sockaddr*>(&a),sizeof a)<0){if(errno!=EINPROGRESS)return false;fd_set w;FD_ZERO(&w);FD_SET(fd,&w);timeval t{5,0};if(select(fd+1,nullptr,&w,nullptr,&t)!=1)return false;int e=0;socklen_t len=sizeof e;if(getsockopt(fd,SOL_SOCKET,SO_ERROR,&e,&len)||e)return false;}
  if(psa_crypto_init()!=PSA_SUCCESS)return false;
  auto attrs=psa_key_attributes_init();psa_set_key_type(&attrs,PSA_KEY_TYPE_HMAC);psa_set_key_bits(&attrs,256);psa_set_key_usage_flags(&attrs,PSA_KEY_USAGE_SIGN_MESSAGE);psa_set_key_algorithm(&attrs,PSA_ALG_HMAC(PSA_ALG_SHA_256));
  auto rc=psa_import_key(&attrs,credential,sizeof credential,&mac);psa_reset_key_attributes(&attrs);if(rc!=PSA_SUCCESS)return false;
  if(mbedtls_ssl_config_defaults(&cfg,MBEDTLS_SSL_IS_CLIENT,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT))return false;
  mbedtls_ssl_conf_min_tls_version(&cfg,MBEDTLS_SSL_VERSION_TLS1_2);mbedtls_ssl_conf_max_tls_version(&cfg,MBEDTLS_SSL_VERSION_TLS1_2);mbedtls_ssl_conf_ciphersuites(&cfg,suites);
#if MBEDTLS_VERSION_MAJOR < 4
  mbedtls_ssl_conf_rng(&cfg,[](void*,unsigned char* b,size_t n){esp_fill_random(b,n);return 0;},nullptr);
#endif
  if(mbedtls_ssl_conf_psk(&cfg,credential,sizeof credential,identity,sizeof identity-1)||mbedtls_ssl_setup(&ssl,&cfg))return false;
  lyra::secure_wipe(credential,sizeof credential);mbedtls_ssl_set_bio(&ssl,this,tx,rx,nullptr);
  while(live()){int r=mbedtls_ssl_handshake(&ssl);if(!r)return true;if(!retry(r))return false;pause();}return false;
 }
 bool line(char* b,size_t cap){size_t n=0;while(live()&&n+1<cap){unsigned char c=0;int r=mbedtls_ssl_read(&ssl,&c,1);if(r==1){if(c=='\n'){b[n]=0;return true;}if(c<32||c>126)return false;b[n++]=char(c);}else if(retry(r))pause();else return false;}return false;}
 bool request(const char* nonce,unsigned seq,const char* payload){char msg[128],frame[180];uint8_t digest[32];size_t n=0;if(!lyra::peer_message(nonce,seq,payload,msg,sizeof msg)||psa_mac_compute(mac,PSA_ALG_HMAC(PSA_ALG_SHA_256),reinterpret_cast<uint8_t*>(msg),strlen(msg),digest,sizeof digest,&n)!=PSA_SUCCESS||n!=32)return false;lyra::encode_hex(digest,32,frame);int len=snprintf(frame+64,sizeof frame-64," %s\n",payload);if(len<0||size_t(len)>=sizeof frame-64)return false;size_t total=64+size_t(len),off=0;while(off<total&&live()){int r=mbedtls_ssl_write(&ssl,reinterpret_cast<unsigned char*>(frame+off),total-off);if(r>0)off+=size_t(r);else if(retry(r))pause();else return false;}return off==total;}
};
int qualify(){Session s;char line[516],nonce[33];if(!s.open()||!s.line(line,sizeof line)||!lyra::peer_greeting(line,nonce)||!s.request(nonce,0,"PING")||!s.line(line,sizeof line)||strcmp(line,"PONG"))return 3;
 if(!s.request(nonce,1,"RUN HBLIFE 001c0000")||!s.line(line,sizeof line)||strcmp(line,"OK"))return 3;
 char output[64]{};size_t used=0;bool done=false;for(unsigned i=0;i<12;++i){if(!s.line(line,sizeof line))return 3;if(!strcmp(line,"DONE")){done=true;break;}if(strncmp(line,"O ",2))return 3;size_t n=strlen(line+2);if(n%2||n/2>=sizeof output-used||!lyra::decode_hex(line+2,reinterpret_cast<uint8_t*>(output+used),n/2))return 3;used+=n/2;}
 if(!done){return 3;}
 char local[17],expected[32];
 if(!vega::life_stripe("001c0000",local)){return 5;}
 snprintf(expected,sizeof expected,"HBLIFE %s\r\n",local);
 s.request(nonce,2,"QUIT");
 return used==strlen(expected)&&!memcmp(output,expected,used)?2:5;
}
void worker(void*){int r=qualify();lyra::secure_wipe(credential,sizeof credential);state.store(r);vTaskDelete(nullptr);}
}
namespace lyra {
bool peer_busy(){return state.load()==1;}
const char* peer_status(){switch(state.load()){case 1:return "Peer qualification running.\r\n";case 2:return "Authenticated PONG; HBLIFE matched local result 0808.\r\n";case 3:return "Peer connection/authentication/protocol failed.\r\n";case 4:return "Insufficient memory for peer TLS.\r\n";case 5:return "Peer HBLIFE result mismatch.\r\n";default:return "Peer inactive.\r\n";}}
bool peer_start(uint32_t ip,const char* hex_key){if(peer_busy())return false;if(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<48*1024){state.store(4);return false;}if(!decode_hex(hex_key,credential,sizeof credential)){secure_wipe(credential,sizeof credential);return false;}address=ip;state.store(1);if(xTaskCreate(worker,"lyra_peer",8192,nullptr,3,nullptr)!=pdPASS){secure_wipe(credential,sizeof credential);state.store(4);return false;}return true;}
}
#else
namespace lyra {bool peer_busy(){return false;}const char* peer_status(){return "Peer disabled in this profile.\r\n";}bool peer_start(uint32_t,const char*){return false;}}
#endif
