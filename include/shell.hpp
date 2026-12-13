// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
#include "pilot_session.hpp"
namespace lyra {
using Output = void(*)(const char*);
using Recalibrate = bool(*)();
using Extension = bool(*)(const char*,Output);
void set_extension(Extension fn);
void set_recalibrate(Recalibrate fn);
void execute(const char* line,Output out);
class Console {
    hb_pilot::Session pilot_;
    char line_[192]{};
    std::size_t length_=0;
    bool overflow_=false,last_cr_=false;
public:
    void feed(char c,Output out);
};
}
