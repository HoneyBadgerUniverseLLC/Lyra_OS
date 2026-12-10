// SPDX-License-Identifier: GPL-3.0-only
#include "shell.hpp"
#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
namespace { void output(const char* s){std::fputs(s,stdout);std::fflush(stdout);} }
extern "C" void app_main(){
    // Console only: do not drive unverified LCD, touch or expansion pins.
    auto err=uart_driver_install(UART_NUM_0,512,0,0,nullptr,0);
    if(err!=ESP_OK){ESP_LOGE("lyra","UART initialization failed: %s",esp_err_to_name(err));return;}
    lyra::Console shell;
    output("\r\nLyra/OS 0.1.0-dev | serial bring-up\r\nType HELP.\r\nlyra$ ");
    for(;;){uint8_t c;if(uart_read_bytes(UART_NUM_0,&c,1,pdMS_TO_TICKS(100))==1)shell.feed(char(c),output);}
}
