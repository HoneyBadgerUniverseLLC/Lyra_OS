// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
namespace lyra { using RowRenderer=void(*)(int,uint8_t (&)[480]); bool lcd_draw(RowRenderer render); bool lcd_start(); bool lcd_mark(int x,int y,uint16_t color); }
