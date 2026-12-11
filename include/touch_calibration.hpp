// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
namespace lyra {
struct RawTouch { int x=0,y=0; };
struct TouchPoint { int x=0,y=0; };
constexpr TouchPoint targets[]={{24,24},{215,24},{215,295},{24,295}};
constexpr unsigned calibration_bytes=18;
struct Calibration {
    bool swap=false,valid=false;
    int x0=0,x1=0,y0=0,y1=0;
    bool fit(const RawTouch (&samples)[4]);
    bool encode(uint8_t (&bytes)[calibration_bytes]) const;
    bool decode(const uint8_t (&bytes)[calibration_bytes]);
    TouchPoint map(RawTouch sample) const;
};
}
