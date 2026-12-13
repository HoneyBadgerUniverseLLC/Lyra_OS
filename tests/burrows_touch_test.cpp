// SPDX-License-Identifier: GPL-3.0-only
#include "burrows_touch.hpp"
#include <cassert>
int main(){
    using namespace lyra;
    Burrows d;
    assert(d.tap({-1,0})==TapResult::None);
    assert(d.tap({232,48})==TapResult::None);
    assert(d.tap({20,60})==TapResult::Redraw&&d.page()==Page::Paint);
    assert(d.tap({25,47})==TapResult::Redraw&&d.pixel(25,47)==0xffff);
    assert(d.tap({80,260})==TapResult::Redraw);
    assert(d.tap({35,47})==TapResult::Redraw&&d.pixel(35,47)==0xf800);
    assert(d.tap({100,300})==TapResult::Redraw&&d.pixel(25,47)==0);
    assert(d.tap({10,10})==TapResult::Redraw&&d.page()==Page::Home);
    assert(d.tap({140,60})==TapResult::Redraw&&d.page()==Page::Reversi);
    assert(d.tap({106,120})==TapResult::Redraw);
    assert(d.tap({106,120})==TapResult::None);
    assert(d.tap({150,300})==TapResult::Redraw);
    assert(d.tap({10,10})==TapResult::Redraw);
    assert(d.tap({20,170})==TapResult::Redraw&&d.page()==Page::Info);
    uint8_t row[480];for(int y=0;y<320;++y)d.row(y,row);
    assert(d.tap({10,10})==TapResult::Redraw);
    assert(d.tap({140,170})==TapResult::Calibrate);
    assert(d.tap({180,290})==TapResult::Redraw&&d.page()==Page::Tessera);
    auto before=d.pixel(11,59);
    assert(d.tap({11,59})==TapResult::Redraw&&d.pixel(11,59)!=before);
    assert(d.tap({20,300})==TapResult::Redraw);
    assert(d.tap({165,300})==TapResult::Redraw);
    assert(d.tap({208,300})==TapResult::Redraw);
    assert(d.tap({10,10})==TapResult::Redraw&&d.page()==Page::Home);
}
