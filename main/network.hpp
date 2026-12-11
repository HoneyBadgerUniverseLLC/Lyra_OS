// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "shell.hpp"
namespace lyra {
bool network_command(const char* line,Output out);
bool network_serial_feed(char c,Output out);
void network_serial_context(bool active);
void network_poll();
bool network_entry_active();
}
