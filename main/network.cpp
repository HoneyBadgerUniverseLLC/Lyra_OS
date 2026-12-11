// SPDX-License-Identifier: GPL-3.0-only
#include "network.hpp"
#include "peer.hpp"
#include "wifi_input.hpp"
#include "sdkconfig.h"
#include <cstring>
#if CONFIG_LYRA_WIFI
#include "esp_wifi.h"
#include "esp_wifi_default.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/netdb.h"
#include "lwip/inet.h"
#include <atomic>
#include <cstdio>
namespace {
esp_netif_t* sta=nullptr;
bool initialized=false,started=false,retry=false,serial_context=false;
TickType_t attempted=0;
enum class Entry {None,Ssid,Pass,PeerKey};
uint32_t peer_address=0;
Entry entry=Entry::None;
char ssid[33]{},pass[65]{};
unsigned used=0;
bool overflow=false,skip_lf=false;
TickType_t last_input=0;
std::atomic<int> dns_state{0}; // idle, working, ready, failed
char dns_host[254]{},dns_address[16]{};
void report(lyra::Output out,const char* what,esp_err_t e){
    char b[96];std::snprintf(b,sizeof b,"%s: %s\r\n",what,esp_err_to_name(e));out(b);
}
void clear_entry(){
    lyra::secure_wipe(ssid,sizeof ssid);lyra::secure_wipe(pass,sizeof pass);
    entry=Entry::None;used=0;overflow=false;
}
bool stop(lyra::Output out){
    retry=false;
    if(started){
        esp_wifi_disconnect();auto e=esp_wifi_stop();
        if(e!=ESP_OK){report(out,"Wi-Fi stop",e);return false;}started=false;
    }
    if(initialized){auto e=esp_wifi_deinit();if(e!=ESP_OK){report(out,"Wi-Fi deinit",e);return false;}initialized=false;}
    if(sta){esp_netif_destroy_default_wifi(sta);sta=nullptr;}
    return true;
}
bool on(lyra::Output out){
    if(started)return true;
    if(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<64*1024||
       heap_caps_get_largest_free_block(MALLOC_CAP_DMA)<4096){out("Insufficient internal/DMA memory.\r\n");return false;}
    auto e=esp_netif_init();if(e!=ESP_OK&&e!=ESP_ERR_INVALID_STATE){report(out,"netif",e);return false;}
    e=esp_event_loop_create_default();if(e!=ESP_OK&&e!=ESP_ERR_INVALID_STATE){report(out,"events",e);return false;}
    if(!sta)sta=esp_netif_create_default_wifi_sta();
    if(!sta){out("Station allocation failed.\r\n");return false;}
    esp_netif_set_hostname(sta,"lyra-01");
    if(!initialized){
        wifi_init_config_t cfg=WIFI_INIT_CONFIG_DEFAULT();cfg.nvs_enable=0;
        e=esp_wifi_init(&cfg);if(e!=ESP_OK){report(out,"Wi-Fi init",e);stop(out);return false;}initialized=true;
    }
    e=esp_wifi_set_storage(WIFI_STORAGE_RAM);
    if(e==ESP_OK)e=esp_wifi_set_mode(WIFI_MODE_STA);
    if(e==ESP_OK)e=esp_wifi_start();
    if(e!=ESP_OK){report(out,"Wi-Fi start",e);stop(out);return false;}
    started=true;return true;
}
bool connect(lyra::Output out){
    if(!lyra::valid_wpa2(ssid,pass)){out("Invalid WPA2 SSID or key.\r\n");return false;}
    if(!on(out))return false;
    retry=false;esp_wifi_disconnect();
    wifi_config_t cfg{};
    std::memcpy(cfg.sta.ssid,ssid,std::strlen(ssid));std::memcpy(cfg.sta.password,pass,std::strlen(pass));
    cfg.sta.threshold.authmode=WIFI_AUTH_WPA2_PSK;
    cfg.sta.scan_method=WIFI_ALL_CHANNEL_SCAN;
    cfg.sta.pmf_cfg.capable=true;
    auto e=esp_wifi_set_config(WIFI_IF_STA,&cfg);lyra::secure_wipe(&cfg,sizeof cfg);
    if(e==ESP_OK)e=esp_wifi_connect();
    attempted=xTaskGetTickCount();retry=e==ESP_OK;
    if(e!=ESP_OK){report(out,"Connect",e);return false;}
    out("Connecting (session only). Use WIFI STATUS.\r\n");return true;
}
bool online(esp_netif_ip_info_t& ip){
    wifi_ap_record_t ap{};
    return started&&sta&&esp_wifi_sta_get_ap_info(&ap)==ESP_OK&&esp_netif_get_ip_info(sta,&ip)==ESP_OK&&ip.ip.addr;
}
void status(lyra::Output out){
    if(!started){out("Wi-Fi off.\r\n");return;}
    wifi_ap_record_t ap{};
    if(esp_wifi_sta_get_ap_info(&ap)!=ESP_OK){out("Wi-Fi on; not associated.\r\n");return;}
    char b[100];std::snprintf(b,sizeof b,"RSSI %d dBm / channel %u\r\n",int(ap.rssi),unsigned(ap.primary));out(b);
    esp_netif_ip_info_t ip{};
    if(!online(ip)){out("Waiting for DHCP.\r\n");return;}
    std::snprintf(b,sizeof b,"IP: " IPSTR "\r\nGateway: " IPSTR "\r\n",IP2STR(&ip.ip),IP2STR(&ip.gw));out(b);
    esp_netif_dns_info_t dns{};
    if(esp_netif_get_dns_info(sta,ESP_NETIF_DNS_MAIN,&dns)==ESP_OK&&dns.ip.type==ESP_IPADDR_TYPE_V4){
        std::snprintf(b,sizeof b,"DNS: " IPSTR "\r\n",IP2STR(&dns.ip.u_addr.ip4));out(b);
    }
}
void dns_worker(void*){
    addrinfo hints{};hints.ai_family=AF_INET;hints.ai_socktype=SOCK_STREAM;
    addrinfo* result=nullptr;
    int e=getaddrinfo(dns_host,nullptr,&hints,&result);
    bool ok=false;
    if(e==0&&result&&result->ai_addr&&result->ai_addrlen>=sizeof(sockaddr_in)){
        const auto* a=reinterpret_cast<const sockaddr_in*>(result->ai_addr);
        ok=inet_ntop(AF_INET,&a->sin_addr,dns_address,sizeof dns_address)!=nullptr;
    }
    if(result)freeaddrinfo(result);
    dns_state.store(ok?2:3);vTaskDelete(nullptr);
}
void dns_result(lyra::Output out){
    int state=dns_state.load();
    if(state==0)out("No DNS lookup.\r\n");
    else if(state==1)out("DNS lookup running.\r\n");
    else if(state==2){out(dns_host);out(": ");out(dns_address);out("\r\n");}
    else out("DNS lookup failed.\r\n");
}
}
#endif
namespace lyra {
void network_serial_context(bool active){
#if CONFIG_LYRA_WIFI
    serial_context=active;
#else
    (void)active;
#endif
}
bool network_command(const char* line,Output out){
    if(std::strncmp(line,"WIFI",4)!=0&&std::strncmp(line,"DNS",3)!=0&&std::strncmp(line,"PEER",4)!=0)return false;
#if CONFIG_LYRA_WIFI
    if(!std::strcmp(line,"PEER")||!std::strcmp(line,"PEER STATUS"))out(peer_status());
#if CONFIG_LYRA_PEER
    else if(!std::strncmp(line,"PEER TEST ",10)){
        if(!serial_context||peer_busy()||dns_state.load()==1){out("Use local USB serial; peer and DNS must be idle.\r\n");return true;}
        esp_netif_ip_info_t ip{};in_addr dest{};
        if(!online(ip)||inet_pton(AF_INET,line+10,&dest)!=1||dest.s_addr==ip.ip.addr||dest.s_addr==ip.gw.addr||(dest.s_addr&ip.netmask.addr)!=(ip.ip.addr&ip.netmask.addr)||(dest.s_addr&~ip.netmask.addr)==0||(dest.s_addr&~ip.netmask.addr)==~ip.netmask.addr){out("Use an on-link peer IPv4 address.\r\n");return true;}
        clear_entry();peer_address=dest.s_addr;entry=Entry::PeerKey;skip_lf=true;last_input=xTaskGetTickCount();out("Vega PSK (64 hex, hidden; ESC cancels): ");
    }
#endif
    else if(!std::strcmp(line,"WIFI")||!std::strcmp(line,"WIFI HELP"))out("WIFI CONNECT / STATUS / OFF\r\nDNS host / DNS\r\n");
    else if(!std::strcmp(line,"WIFI STATUS"))status(out);
    else if(!std::strcmp(line,"WIFI OFF")){
        if(peer_busy())out("Peer busy; retry after qualification.\r\n");
        else if(dns_state.load()==1)out("DNS busy; retry after lookup.\r\n");
        else if(stop(out))out("Wi-Fi off; session credentials discarded.\r\n");
    }else if(!std::strcmp(line,"WIFI CONNECT")){
        if(peer_busy()){out("Peer busy; retry after qualification.\r\n");return true;}
        if(!serial_context){out("Use local USB serial for Wi-Fi setup.\r\n");return true;}
        if(dns_state.load()==1){out("DNS busy; retry after lookup.\r\n");return true;}
        clear_entry();entry=Entry::Ssid;skip_lf=true;last_input=xTaskGetTickCount();
        out("SSID (case sensitive, ESC cancels): ");
    }else if(!std::strcmp(line,"DNS"))dns_result(out);
    else if(!std::strncmp(line,"DNS ",4)){
        esp_netif_ip_info_t ip{};
        if(peer_busy())out("Peer busy; retry after qualification.\r\n");
        else if(!online(ip))out("Connect Wi-Fi first.\r\n");
        else if(dns_state.load()==1)out("DNS lookup already running.\r\n");
        else if(!valid_dns_name(line+4))out("Invalid hostname.\r\n");
        else{std::strcpy(dns_host,line+4);dns_address[0]=0;dns_state.store(1);
            if(xTaskCreate(dns_worker,"lyra_dns",4096,nullptr,3,nullptr)!=pdPASS){dns_state.store(3);out("DNS task unavailable.\r\n");}
            else out("Lookup started. Type DNS for result.\r\n");
        }
    }else out("Use WIFI HELP.\r\n");
#else
    out("Network disabled in this firmware profile.\r\n");
#endif
    return true;
}
bool network_serial_feed(char c,Output out){
#if CONFIG_LYRA_WIFI
    if(skip_lf){skip_lf=false;if(c=='\n')return true;}
    if(entry==Entry::None)return false;
    last_input=xTaskGetTickCount();
    if(c==27){clear_entry();out("\r\nCancelled.\r\nlyra$ ");return true;}
    auto* buf=entry==Entry::Ssid?ssid:pass;
    unsigned cap=entry==Entry::Ssid?sizeof ssid:sizeof pass;
    if(c=='\r'||c=='\n'){
        skip_lf=c=='\r';out("\r\n");
        if(overflow||!used){clear_entry();out("Invalid entry.\r\nlyra$ ");return true;}
        if(entry==Entry::Ssid){entry=Entry::Pass;used=0;out("WPA2 key (hidden): ");}
        else if(entry==Entry::PeerKey){bool ok=peer_start(peer_address,pass);clear_entry();out(ok?"Peer test started. Use PEER STATUS.\r\n":"Peer test could not start.\r\n");out("lyra$ ");}
        else{connect(out);clear_entry();out("lyra$ ");}
    }else if(c==8||c==127){
        if(used&&!overflow){buf[--used]=0;out("\b \b");}
    }else if(c>=32&&c<=126){
        if(used<cap-1&&!overflow){buf[used++]=c;buf[used]=0;char echo[]={entry!=Entry::Ssid?'*':c,0};out(echo);}
        else overflow=true;
    }
    return true;
#else
    (void)c;(void)out;return false;
#endif
}
bool network_entry_active(){
#if CONFIG_LYRA_WIFI
    return entry!=Entry::None;
#else
    return false;
#endif
}
void network_poll(){
#if CONFIG_LYRA_WIFI
    auto now=xTaskGetTickCount();
    if(entry!=Entry::None&&now-last_input>=pdMS_TO_TICKS(120000))clear_entry();
    if(started&&retry&&now-attempted>=pdMS_TO_TICKS(15000)){
        attempted=now;wifi_ap_record_t ap{};if(esp_wifi_sta_get_ap_info(&ap)!=ESP_OK)esp_wifi_connect();
    }
#endif
}
}
