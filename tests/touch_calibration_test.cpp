// SPDX-License-Identifier: GPL-3.0-only
#include "touch_calibration.hpp"
#include <cassert>
int main(){
    using namespace lyra;
    for(int swap=0;swap<2;++swap)for(int rx=0;rx<2;++rx)for(int ry=0;ry<2;++ry){
        RawTouch raw[4];
        for(int i=0;i<4;++i){
            int x=(i==0||i==3)?400:3600,y=(i<2)?500:3500;
            if(rx)x=4000-x;
            if(ry)y=4000-y;
            raw[i]=swap?RawTouch{y,x}:RawTouch{x,y};
        }
        Calibration c;assert(c.fit(raw));
        for(int i=0;i<4;++i){auto p=c.map(raw[i]);assert(p.x==targets[i].x&&p.y==targets[i].y);}
        uint8_t b[calibration_bytes];assert(c.encode(b));
        Calibration restored;assert(restored.decode(b));
        for(int i=0;i<4;++i){auto p=restored.map(raw[i]);assert(p.x==targets[i].x&&p.y==targets[i].y);}
        for(unsigned i=0;i<calibration_bytes;++i){b[i]^=1;assert(!restored.decode(b));b[i]^=1;}
        auto p=c.map({2000,2000});assert(p.x==119&&p.y==159);
    }
    RawTouch bad[4]={{100,100},{100,100},{100,100},{100,100}};
    Calibration c;assert(!c.fit(bad));assert(c.map({0,0}).x==-1);
}
