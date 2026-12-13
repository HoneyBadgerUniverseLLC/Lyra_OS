// SPDX-License-Identifier: GPL-3.0-only
#include "shell.hpp"
#include "app_core.hpp"
#include "life_stripe.hpp"
#include <cstring>
#include <cstdio>
#include <cstdint>
#include <cctype>
namespace lyra {
namespace { Recalibrate recalibrate=nullptr; Extension extension=nullptr; }
void set_extension(Extension fn){extension=fn;}
void set_recalibrate(Recalibrate fn){recalibrate=fn;}
void execute(const char* line,Output out){
    if(!line||!out)return;
    char input[192]{};
    auto n=std::strlen(line);
    if(n>=sizeof input){out("Command too long.\r\n");return;}
    for(std::size_t i=0;i<n;++i)input[i]=char(std::toupper(static_cast<unsigned char>(line[i])));
    if(!n)return;
    if(extension&&extension(input,out))return;
    if(!std::strcmp(input,"HELP"))out("HELP VER SYS APPS PILOT PING CALC expression HBLIFE hex CALIBRATE WIFI DNS PEER\r\n");
    else if(!std::strcmp(input,"VER"))out("Lyra/OS 0.1.0-dev | Honey Badger Universe LLC\r\n");
    else if(!std::strcmp(input,"SYS"))out("Lyra/OS: ESP32 CYD target; hardware depends on firmware profile. Use WIFI STATUS for network.\r\n");
    else if(!std::strcmp(input,"APPS"))out("CALC | PILOT (console) | TESSERA (touch) | HBLIFE (bounded Life worker)\r\n");
    else if(!std::strcmp(input,"CALIBRATE"))out(recalibrate&&recalibrate()?"Calibration restarted.\r\n":"Touch not available.\r\n");
    else if(!std::strcmp(input,"TESSERA"))out("Open TESSERA from the touch desktop.\r\n");
    else if(!std::strcmp(input,"PING"))out("PONG\r\n");
    else if(!std::strncmp(input,"CALC ",5)){
        int64_t value=0;char buffer[48];
        if(vega::calculate(input+5,value)){
            std::snprintf(buffer,sizeof buffer,"%lld\r\n",static_cast<long long>(value));out(buffer);
        }else out("Invalid expression.\r\n");
    }else if(!std::strncmp(input,"HBLIFE ",7)){
        char result[17];
        if(vega::life_stripe(input+7,result)){out("HBLIFE ");out(result);out("\r\n");}
        else out("Usage: HBLIFE HEX (3-10 packed rows, including halos)\r\n");
    }else out("Unknown command. Type HELP.\r\n");
}
void Console::feed(char c,Output out){
    if(c=='\n'&&last_cr_){last_cr_=false;return;}
    last_cr_=c=='\r';
    if(c=='\r'||c=='\n'){
        if(!length_&&!overflow_&&!pilot_.waiting())return;
        out("\r\n");
        if(overflow_)out("Command too long.\r\n");
        else{line_[length_]=0;if(!pilot_.submit(line_,out))execute(line_,out);}
        length_=0;overflow_=false;if(!pilot_.active())out("lyra$ ");
    }else if(c==8||c==127){
        if(length_&&!overflow_){--length_;out("\b \b");}
    }else if(c>=32&&c<=126){
        if(length_<sizeof line_-1&&!overflow_){line_[length_++]=c;char echo[]={c,0};out(echo);}
        else overflow_=true;
    }
}
}
