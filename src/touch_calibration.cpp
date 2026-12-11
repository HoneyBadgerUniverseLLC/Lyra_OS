// SPDX-License-Identifier: GPL-3.0-only
#include "touch_calibration.hpp"
#include <cstdlib>
namespace lyra {
namespace {
uint32_t checksum(const uint8_t* b){
    uint32_t h=2166136261u;
    for(unsigned i=0;i<14;++i){h^=b[i];h*=16777619u;}
    return h;
}
bool endpoints(int a,int b){return a>=0&&a<=4095&&b>=0&&b<=4095&&std::abs(a-b)>=1000;}
int avg(int a,int b){return (a+b)/2;}
int clamp(int v,int max){return v<0?0:v>max?max:v;}
int scale(int v,int a,int b,int first,int last,int max){
    if(a==b)return 0;
    return clamp(first+(v-a)*(last-first)/(b-a),max);
}
}
bool Calibration::fit(const RawTouch (&s)[4]){
    valid=false;
    for(auto p:s)if(p.x<0||p.x>4095||p.y<0||p.y>4095)return false;
    int dx=avg(s[1].x,s[2].x)-avg(s[0].x,s[3].x);
    int dy=avg(s[1].y,s[2].y)-avg(s[0].y,s[3].y);
    swap=std::abs(dy)>std::abs(dx);
    auto x=[&](int i){return swap?s[i].y:s[i].x;};
    auto y=[&](int i){return swap?s[i].x:s[i].y;};
    x0=avg(x(0),x(3));x1=avg(x(1),x(2));
    y0=avg(y(0),y(1));y1=avg(y(2),y(3));
    int xs=std::abs(x1-x0),ys=std::abs(y1-y0);
    if(xs<1000||ys<1000)return false;
    if(std::abs(x(0)-x(3))>xs/5||std::abs(x(1)-x(2))>xs/5||
       std::abs(y(0)-y(1))>ys/5||std::abs(y(2)-y(3))>ys/5)return false;
    valid=true;return true;
}
bool Calibration::encode(uint8_t (&b)[calibration_bytes]) const{
    if(!valid||!endpoints(x0,x1)||!endpoints(y0,y1))return false;
    b[0]='L';b[1]='Y';b[2]='C';b[3]=1;b[4]=swap?1:0;b[5]=0;
    int values[]={x0,x1,y0,y1};
    for(int i=0;i<4;++i){b[6+2*i]=uint8_t(values[i]);b[7+2*i]=uint8_t(values[i]>>8);}
    auto h=checksum(b);for(int i=0;i<4;++i)b[14+i]=uint8_t(h>>(8*i));
    return true;
}
bool Calibration::decode(const uint8_t (&b)[calibration_bytes]){
    valid=false;
    if(b[0]!='L'||b[1]!='Y'||b[2]!='C'||b[3]!=1||b[4]>1||b[5]!=0)return false;
    uint32_t h=0;for(int i=0;i<4;++i)h|=uint32_t(b[14+i])<<(8*i);
    if(h!=checksum(b))return false;
    int v[4];for(int i=0;i<4;++i)v[i]=b[6+2*i]|(int(b[7+2*i])<<8);
    if(!endpoints(v[0],v[1])||!endpoints(v[2],v[3]))return false;
    swap=b[4];x0=v[0];x1=v[1];y0=v[2];y1=v[3];valid=true;return true;
}
TouchPoint Calibration::map(RawTouch s) const{
    if(!valid)return {-1,-1};
    if(swap){int t=s.x;s.x=s.y;s.y=t;}
    return {scale(s.x,x0,x1,targets[0].x,targets[1].x,239),
            scale(s.y,y0,y1,targets[0].y,targets[2].y,319)};
}
}
