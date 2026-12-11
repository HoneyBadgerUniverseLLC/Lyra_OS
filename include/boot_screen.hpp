// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
namespace lyra {
constexpr int panel_width=240, panel_height=320;
constexpr uint16_t rgb(unsigned r,unsigned g,unsigned b){return uint16_t(((r&248)<<8)|((g&252)<<3)|(b>>3));}
bool text_at(int x,int y,int left,int top,int scale,const char* text);
// Row renderer: RGB565, no allocation, independent of controller or framebuffer.
uint16_t boot_pixel(int x,int y);
void boot_row(int y,uint8_t (&bytes)[panel_width*2]);
}
