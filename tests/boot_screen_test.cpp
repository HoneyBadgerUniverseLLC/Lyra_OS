// SPDX-License-Identifier: GPL-3.0-only
#include "boot_screen.hpp"
#include <cassert>
int main(){
    using namespace lyra;
    assert(boot_pixel(-1,0)==0&&boot_pixel(240,319)==0);
    assert(boot_pixel(0,0)==boot_pixel(239,319));
    assert(boot_pixel(12,134)==0xf800);
    assert(boot_pixel(48,134)==0x07e0);
    assert(boot_pixel(84,134)==0x001f);
    uint8_t row[panel_width*2];
    for(int y=0;y<panel_height;++y){boot_row(y,row);for(int x=0;x<panel_width;++x)assert(((row[2*x]<<8)|row[2*x+1])==boot_pixel(x,y));}
}
