// SPDX-License-Identifier: GPL-3.0-only
#include "boot_screen.hpp"
namespace lyra {
namespace {
struct Glyph {char c; uint8_t row[7];};
constexpr Glyph font[]={
 {'L',{16,16,16,16,16,16,31}}, {'Y',{17,17,10,4,4,4,4}},
 {'R',{30,17,17,30,20,18,17}}, {'A',{14,17,17,31,17,17,17}},
 {'O',{14,17,17,17,17,17,14}}, {'S',{15,16,16,14,1,1,30}},
 {'B',{30,17,17,30,17,17,30}}, {'T',{31,4,4,4,4,4,4}},
 {'E',{31,16,16,30,16,16,31}}, {'G',{14,17,16,23,17,17,14}},
 {'D',{30,17,17,17,17,17,30}}, {'I',{14,4,4,4,4,4,14}},
 {'P',{30,17,17,30,16,16,16}}, {'U',{17,17,17,17,17,17,14}},
 {'C',{14,17,16,16,16,17,14}}, {'H',{17,17,17,31,17,17,17}},
 {'N',{17,25,21,19,17,17,17}}, {'0',{14,17,19,21,25,17,14}},
 {'1',{4,12,4,4,4,4,14}}, {'.',{0,0,0,0,0,6,6}},
 {'/',{1,2,2,4,8,8,16}}, {'W',{17,17,17,21,21,21,10}},
 {'M',{17,27,21,21,17,17,17}}, {'F',{31,16,16,30,16,16,16}},
 {'K',{17,18,20,24,20,18,17}}, {'V',{17,17,17,17,17,10,4}},
 {'Q',{14,17,17,17,21,18,13}}, {'X',{17,17,10,4,10,17,17}},
 {'Z',{31,1,2,4,8,16,31}}, {'J',{7,2,2,2,18,18,12}},
 {'2',{14,17,1,2,4,8,31}}, {'3',{30,1,1,14,1,1,30}},
 {'4',{2,6,10,18,31,2,2}}, {'5',{31,16,16,30,1,1,30}},
 {'6',{14,16,16,30,17,17,14}}, {'7',{31,1,2,4,8,8,8}},
 {'8',{14,17,17,14,17,17,14}}, {'9',{14,17,17,15,1,1,14}}
};
}
bool text_at(int x,int y,int left,int top,int scale,const char* text){
    if(x<left||y<top||y>=top+7*scale)return false;
    unsigned col=unsigned((x-left)/scale),i=col/6;
    for(unsigned j=0;j<i;++j)if(!text[j])return false;
    char c=text[i];if(!c||col%6==5)return false;
    for(const auto& g:font)if(g.c==c)return (g.row[(y-top)/scale]>>(4-col%6))&1;
    return false;
}
uint16_t boot_pixel(int x,int y){
    if(x<0||x>=panel_width||y<0||y>=panel_height)return 0;
    if(x<2||x>=238||y<2||y>=318)return rgb(210,225,235);
    if(text_at(x,y,29,28,5,"LYRA/OS"))return rgb(239,245,249);
    if(text_at(x,y,31,76,2,"0.1.0"))return rgb(170,210,220);
    if(text_at(x,y,18,103,2,"BOOT TEST"))return rgb(255,210,90);
    if(y>=134&&y<190&&x>=12&&x<228){
        constexpr uint16_t colors[]={0xf800,0x07e0,0x001f,0xffff,0x0000,0xffe0};
        return colors[(x-12)/36];
    }
    if(y>=208&&y<274&&x>=12&&x<228)return ((x-12)/12+(y-208)/11)%2?0xffff:0;
    if(text_at(x,y,18,289,2,"SERIAL READY"))return rgb(205,225,230);
    return rgb(15,40,58);
}
void boot_row(int y,uint8_t (&bytes)[panel_width*2]){
    for(int x=0;x<panel_width;++x){auto p=boot_pixel(x,y);bytes[2*x]=uint8_t(p>>8);bytes[2*x+1]=uint8_t(p);}
}
}
