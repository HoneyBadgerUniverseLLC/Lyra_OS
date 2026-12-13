// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "touch_calibration.hpp"
#include "pilot_session.hpp"
#include <cstddef>
namespace lyra {
struct Key {int x,y,w,h;char value;const char* label;};
constexpr unsigned console_columns=38,console_rows=8;
const Key* touch_keys(unsigned& count,bool symbols=false);
class TouchConsole {
    hb_pilot::Session pilot_;
    bool symbols_=false;
    char input_[192]{};
    unsigned length_=0;
    char lines_[console_rows][console_columns+1]{};
    unsigned cursor_=0;
    void newline();
    void append(const char*);
    static TouchConsole* active_;
    static void output(const char*);
public:
    bool tap(TouchPoint p);
    bool symbols() const{return symbols_;}
    void cancel(){pilot_.cancel();length_=0;input_[0]=0;symbols_=false;}
    const char* line(unsigned i) const{return i<console_rows?lines_[i]:"";}
    const char* input() const{return input_+(length_>console_columns?length_-console_columns:0);}
};
}
