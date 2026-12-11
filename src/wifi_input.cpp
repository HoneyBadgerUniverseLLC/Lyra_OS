// SPDX-License-Identifier: GPL-3.0-only
#include "wifi_input.hpp"
#include <cstring>
namespace lyra {
void secure_wipe(void* data,std::size_t n){auto* p=static_cast<volatile unsigned char*>(data);while(n--)*p++=0;}
bool valid_wpa2(const char* ssid,const char* pass){
    if(!ssid||!pass)return false;
    auto n=std::strlen(ssid),m=std::strlen(pass);
    if(!n||n>32||m<8||m>64)return false;
    for(unsigned i=0;i<n;++i)if(ssid[i]<32||ssid[i]>126)return false;
    for(unsigned i=0;i<m;++i){
        char c=pass[i];if(c<32||c>126)return false;
        if(m==64&&!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return false;
    }
    return true;
}
bool valid_dns_name(const char* s){
    if(!s||!*s||std::strlen(s)>253)return false;
    unsigned n=0;char last=0;
    for(;*s;++s){
        char c=*s;
        if(c=='.'){if(!n||last=='-')return false;n=0;}
        else{
            bool alnum=(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9');
            if((!alnum&&c!='-')||(!n&&c=='-')||++n>63)return false;
        }
        last=c;
    }
    return n&&last!='-';
}
}
