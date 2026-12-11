// SPDX-License-Identifier: GPL-3.0-only
#include "peer_wire.hpp"
#include <cassert>
#include <cstring>
int main(){char nonce[33],msg[100];uint8_t key[2];char h[5];assert(lyra::peer_greeting("VEGA1 0123456789abcdef0123456789abcdef",nonce));assert(!lyra::peer_greeting("VEGA1 0123456789abcdef0123456789abcdeg",nonce));assert(lyra::peer_message(nonce,0,"PING",msg,sizeof msg));assert(!strcmp(msg,"0123456789abcdef0123456789abcdef:0:PING"));assert(!lyra::peer_message(nonce,0,"PING",msg,3));assert(lyra::decode_hex("00Af",key,2)&&key[0]==0&&key[1]==175);assert(!lyra::decode_hex("00Ax",key,2));assert(!lyra::decode_hex("00",key,2));lyra::encode_hex(key,2,h);assert(!strcmp(h,"00af"));}
