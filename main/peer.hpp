// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
namespace lyra {
bool peer_busy();
const char* peer_status();
bool peer_start(uint32_t ip,const char* hex_key);
}
