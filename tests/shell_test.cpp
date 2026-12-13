// SPDX-License-Identifier: GPL-3.0-only
#include "shell.hpp"
#include <cassert>
#include <string>
static std::string result;
static void output(const char* s){result+=s;}
int main(){
    lyra::execute("ping",output);assert(result=="PONG\r\n");result.clear();
    lyra::execute("calc 2+12",output);assert(result=="14\r\n");result.clear();
    lyra::execute("HBLIFE 001c0000",output);assert(result=="HBLIFE 0808\r\n");result.clear();
    lyra::execute("HBLIFE zz",output);assert(result.find("Usage:")==0);result.clear();
    lyra::Console shell;
    for(char c:std::string("PING\r\n"))shell.feed(c,output);
    assert(result=="PING\r\nPONG\r\nlyra$ ");result.clear();
    for(int i=0;i<200;++i)shell.feed('A',output);
    shell.feed('\n',output);assert(result.find("Command too long.")!=std::string::npos);
    result.clear();
    for(char c:std::string("PILOT\r\nA:$A\r\nT:$A\r\nE:\r\n/RUN\r\nFred\r\n/QUIT\r\n"))shell.feed(c,output);
    assert(result.find("Fred\r\n[END]")!=std::string::npos);
    assert(result.find("PILOT closed.")!=std::string::npos);
    result.clear();lyra::execute("REBOOT",output);assert(result.find("Unknown command.")==0);
}
