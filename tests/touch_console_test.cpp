// SPDX-License-Identifier: GPL-3.0-only
#include "touch_console.hpp"
#include <cassert>
#include <cstring>
using namespace lyra;
static void key(TouchConsole& c,char value){
    unsigned n;auto keys=touch_keys(n);
    for(unsigned i=0;i<n;++i)if(keys[i].value==value){assert(c.tap({keys[i].x+keys[i].w/2,keys[i].y+keys[i].h/2}));return;}
    assert(false);
}
int main(){
    TouchConsole c;
    assert(!c.tap({-1,160}));assert(!c.tap({240,160}));
    for(char k:"PING")if(k)key(c,k);
    key(c,13);assert(!std::strcmp(c.line(6),"PONG"));
    for(char k:"CALC 2+3")if(k)key(c,k);
    key(c,13);assert(!std::strcmp(c.line(6),"5"));
    key(c,'A');key(c,8);assert(!std::strcmp(c.input(),""));
    for(int i=0;i<250;++i)key(c,'Z');
    assert(std::strlen(c.input())==console_columns);key(c,13);
}
