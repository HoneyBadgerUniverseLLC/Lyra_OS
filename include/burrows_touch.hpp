// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "boot_screen.hpp"
#include "touch_calibration.hpp"
#include "reversi.hpp"
#include "touch_console.hpp"
#include "../apps/tesseragrid/engine.h"
namespace lyra {
enum class Page { Home, Paint, Reversi, Info, Console, Tessera };
enum class TapResult { None, Redraw, Calibrate };
class Burrows {
    Page page_=Page::Home;
    uint8_t ink_=1, pixels_[20*20]{};
    vega::Reversi game_;
    TouchConsole console_;
    tg_grid life_{};
    unsigned rule_=0, quadrant_=0;
    uint32_t seed_=1;
    void life_reset();
public:
    Page page() const{return page_;}
    TapResult tap(TouchPoint p);
    uint16_t pixel(int x,int y) const;
    void row(int y,uint8_t (&bytes)[panel_width*2]) const;
};
}
