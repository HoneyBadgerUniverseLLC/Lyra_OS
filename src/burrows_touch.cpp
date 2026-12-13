// SPDX-License-Identifier: GPL-3.0-only
#include "burrows_touch.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
namespace lyra {
namespace {
constexpr auto bg=rgb(18,48,55),tile=rgb(45,88,96),fg=rgb(245,245,235),accent=rgb(240,200,80);
constexpr uint16_t colors[]={0,0xffff,0xf800,0x07e0,0x001f,0xffe0,0xf81f,0x07ff};
bool rect(int x,int y,int a,int b,int w,int h){return x>=a&&x<a+w&&y>=b&&y<b+h;}
}
void Burrows::life_reset(){
    tg_clear(&life_);tg_rule(&life_,rule_);
    tg_set(&life_,1,0,1);tg_set(&life_,2,1,1);
    tg_set(&life_,0,2,1);tg_set(&life_,1,2,1);tg_set(&life_,2,2,1);
}
TapResult Burrows::tap(TouchPoint p){
    int x=p.x,y=p.y;
    if(!rect(x,y,0,0,panel_width,panel_height))return TapResult::None;
    if(page_!=Page::Home&&rect(x,y,0,0,240,36)){if(page_==Page::Console)console_.cancel();page_=Page::Home;return TapResult::Redraw;}
    if(page_==Page::Home){
        if(rect(x,y,8,48,108,104))page_=Page::Paint;
        else if(rect(x,y,124,48,108,104))page_=Page::Reversi;
        else if(rect(x,y,8,160,108,104))page_=Page::Info;
        else if(rect(x,y,124,160,108,104))return TapResult::Calibrate;
        else if(rect(x,y,8,272,108,40))page_=Page::Console;
        else if(rect(x,y,124,272,108,40)){page_=Page::Tessera;if(!life_.birth)life_reset();}
        else return TapResult::None;
        return TapResult::Redraw;
    }
    if(page_==Page::Console)return console_.tap(p)?TapResult::Redraw:TapResult::None;
    if(page_==Page::Tessera){
        if(rect(x,y,8,56,224,224)){
            unsigned a=(quadrant_%2)*32+(x-8)/7,b=(quadrant_/2)*32+(y-56)/7;
            tg_set(&life_,a,b,!tg_get(&life_,a,b));
        }else if(rect(x,y,0,284,48,36))tg_step(&life_);
        else if(rect(x,y,48,284,48,36))tg_random(&life_,seed_++);
        else if(rect(x,y,96,284,48,36)){rule_=(rule_+1)%3;tg_rule(&life_,rule_);}
        else if(rect(x,y,144,284,48,36))quadrant_=(quadrant_+1)%4;
        else if(rect(x,y,192,284,48,36))life_reset();
        else if(rect(x,y,184,36,56,20))life_.wrap=!life_.wrap;
        else return TapResult::None;
        return TapResult::Redraw;
    }
    if(page_==Page::Paint){
        if(rect(x,y,20,42,200,200))pixels_[((y-42)/10)*20+(x-20)/10]=ink_;
        else if(rect(x,y,8,250,224,28))ink_=uint8_t((x-8)/28);
        else if(rect(x,y,8,284,224,28))std::fill_n(pixels_,400,0);
        else return TapResult::None;
        return TapResult::Redraw;
    }
    if(page_==Page::Reversi){
        if(rect(x,y,8,50,224,224)){if(!game_.move((x-8)/28,(y-50)/28))return TapResult::None;}
        else if(rect(x,y,8,284,108,28)){if(!game_.pass())return TapResult::None;}
        else if(rect(x,y,124,284,108,28))game_=vega::Reversi();
        else return TapResult::None;
        return TapResult::Redraw;
    }
    return TapResult::None;
}
uint16_t Burrows::pixel(int x,int y) const{
    if(!rect(x,y,0,0,240,320))return 0;
    auto text=[&](int a,int b,int scale,const char* s){return text_at(x,y,a,b,scale,s);};
    if(page_==Page::Home){
        if(text(8,8,2,"BURROWS TOUCH")||text(8,26,1,"LYRA/OS 0.1.0"))return fg;
        const char* names[]={"PAINT","REVERSI","INFO","CALIBRATE"};
        for(int i=0;i<4;++i){int a=8+116*(i%2),b=48+112*(i/2);
            if(text(a+8,b+40, i==3?1:2,names[i]))return fg;
            if(rect(x,y,a,b,108,104))return tile;
        }
        if(text(18,284,2,"CONSOLE")||text(130,284,2,"TESSERA"))return fg;
        if(rect(x,y,8,272,108,40)||rect(x,y,124,272,108,40))return tile;
        return bg;
    }
    const char* titles[]={"","PAINT","REVERSI","INFO","CONSOLE","TESSERA"};
    if(text(8,12,2,"BACK")||text(88,12,2,titles[int(page_)]))return fg;
    if(y<36)return tile;
    if(page_==Page::Console){
        for(unsigned i=0;i<console_rows;++i)if(text(4,40+11*int(i),1,console_.line(i)))return fg;
        if(text(4,136,1,">")||text(12,136,1,console_.input()))return accent;
        if(rect(x,y,0,130,240,26))return rgb(8,25,29);
        unsigned n;auto keys=touch_keys(n,console_.symbols());
        for(unsigned i=0;i<n;++i){auto k=keys[i];if(!rect(x,y,k.x,k.y,k.w,k.h))continue;
            int width=int(std::strlen(k.label))*12;
            if(text(k.x+(k.w-width)/2,k.y+(k.h-14)/2,2,k.label))return fg;
            return rect(x,y,k.x+1,k.y+1,k.w-2,k.h-2)?tile:bg;
        }
        return bg;
    }
    if(page_==Page::Tessera){
        char info[30];std::snprintf(info,sizeof info,"G%lu P%lu Q%u",(unsigned long)life_.generation,(unsigned long)life_.population,quadrant_+1);
        if(text(4,40,1,info)||text(186,40,1,life_.wrap?"WRAP":"EDGE"))return fg;
        if(rect(x,y,184,36,56,20))return tile;
        if(rect(x,y,8,56,224,224)){
            unsigned a=(quadrant_%2)*32+(x-8)/7,b=(quadrant_/2)*32+(y-56)/7;
            if((x-8)%7==0||(y-56)%7==0)return bg;
            return tg_get(&life_,a,b)?rgb(80,220,120):rgb(8,25,29);
        }
        const char* names[]={"STEP","RAND",rule_==0?"LIFE":rule_==1?"HIGH":"SEED","VIEW","RESET"};
        for(int i=0;i<5;++i){if(text(i*48+3,298,1,names[i]))return fg;if(rect(x,y,i*48+1,285,46,34))return tile;}
        return bg;
    }
    if(page_==Page::Paint){
        if(rect(x,y,20,42,200,200))return colors[pixels_[((y-42)/10)*20+(x-20)/10]];
        if(rect(x,y,8,250,224,28)){
            int i=(x-8)/28;
            if((x-8)%28==0||y==250||y==277)return i==ink_?accent:bg;
            return colors[i];
        }
        if(text(92,291,2,"CLEAR"))return fg;
        if(rect(x,y,8,284,224,28))return tile;
    }else if(page_==Page::Reversi){
        char score[32];std::snprintf(score,sizeof score,"B %u W %u",game_.count(1),game_.count(2));
        if(text(8,40,1,score)||text(90,40,1,game_.finished()?"GAME OVER":game_.turn()==1?"BLACK TURN":"WHITE TURN"))return fg;
        if(rect(x,y,8,50,224,224)){
            int cx=(x-8)/28,cy=(y-50)/28,dx=(x-8)%28-14,dy=(y-50)%28-14;
            int d=dx*dx+dy*dy;auto c=game_.at(cx,cy);
            if(c&&d<=100)return c==1?0:0xffff;
            if(!c&&d<=4&&game_.legal(cx,cy,game_.turn()))return accent;
            return (x-8)%28==0||(y-50)%28==0?bg:rgb(30,130,75);
        }
        if(text(32,291,2,"PASS")||text(136,291,2,"RESET"))return fg;
        if(rect(x,y,8,284,108,28)||rect(x,y,124,284,108,28))return tile;
    }else{
        if(text(12,52,2,"LYRA/OS")||text(12,84,2,"ESP32")||text(12,116,2,"240X320 LCD")||text(12,148,2,"TOUCH READY")||text(12,180,2,"SERIAL READY"))return fg;
    }
    return bg;
}
void Burrows::row(int y,uint8_t (&bytes)[panel_width*2]) const{
    for(int x=0;x<panel_width;++x){auto p=pixel(x,y);bytes[x*2]=uint8_t(p>>8);bytes[x*2+1]=uint8_t(p);}
}
}
