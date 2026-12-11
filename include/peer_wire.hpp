// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace lyra {
inline int hex_digit(char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;}
inline bool decode_hex(const char* s,uint8_t* dst,size_t n){if(!s||std::strlen(s)!=2*n)return false;for(size_t i=0;i<n;++i){int a=hex_digit(s[2*i]),b=hex_digit(s[2*i+1]);if(a<0||b<0)return false;dst[i]=uint8_t(16*a+b);}return true;}
inline void encode_hex(const uint8_t* src,size_t n,char* out){constexpr char h[]="0123456789abcdef";for(size_t i=0;i<n;++i){out[2*i]=h[src[i]>>4];out[2*i+1]=h[src[i]&15];}out[2*n]=0;}
inline bool peer_greeting(const char* line,char (&nonce)[33]){if(std::strlen(line)!=38||std::strncmp(line,"VEGA1 ",6))return false;for(unsigned i=6;i<38;++i)if(hex_digit(line[i])<0)return false;std::memcpy(nonce,line+6,32);nonce[32]=0;return true;}
inline bool peer_message(const char* nonce,unsigned seq,const char* payload,char* out,size_t cap){int n=std::snprintf(out,cap,"%s:%u:%s",nonce,seq,payload);return n>=0&&size_t(n)<cap;}
}
