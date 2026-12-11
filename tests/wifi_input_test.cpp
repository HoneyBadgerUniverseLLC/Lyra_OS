// SPDX-License-Identifier: GPL-3.0-only
#include "wifi_input.hpp"
#include <cassert>
#include <cstring>
using namespace lyra;
int main(){
    assert(valid_wpa2("Case Sensitive SSID","Aa1!2345"));
    assert(!valid_wpa2("","Aa1!2345"));
    assert(!valid_wpa2("abc","short"));
    assert(!valid_wpa2("abc","1234567\n"));
    char hex[65];std::memset(hex,'A',64);hex[64]=0;assert(valid_wpa2("abc",hex));hex[63]='Z';assert(!valid_wpa2("abc",hex));
    secure_wipe(hex,sizeof hex);for(auto c:hex)assert(c==0);
    assert(valid_dns_name("example.com"));assert(valid_dns_name("a-b.local"));
    assert(!valid_dns_name("-a.com"));assert(!valid_dns_name("a-.com"));assert(!valid_dns_name("a..com"));assert(!valid_dns_name("http://example.com"));assert(!valid_dns_name("a b"));
}
