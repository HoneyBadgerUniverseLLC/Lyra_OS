// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
namespace lyra {
bool valid_wpa2(const char* ssid,const char* pass);
bool valid_dns_name(const char* host);
void secure_wipe(void* data,std::size_t n);
}
