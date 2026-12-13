// SPDX-License-Identifier: GPL-3.0-only
#include "shell.hpp"
#include "lcd.hpp"
#include "touch.hpp"
#include "network.hpp"
#include "sdkconfig.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
#include <cstring>
namespace { void output(const char* s){if(lyra::network_entry_active()&&!std::strcmp(s,"lyra$ "))return;std::fputs(s,stdout);std::fflush(stdout);} }
extern "C" void app_main(){
    // LCD and touch are opt-in; serial remains independent.
    auto err=uart_driver_install(UART_NUM_0,512,0,0,nullptr,0);
    if(err!=ESP_OK){ESP_LOGE("lyra","UART initialization failed: %s",esp_err_to_name(err));return;}
#if CONFIG_LYRA_PANEL_ILI9341 || CONFIG_LYRA_PANEL_ST7789
    if(!lyra::lcd_start()) ESP_LOGW("lyra","LCD initialization failed; serial shell remains available");
#if CONFIG_LYRA_TOUCH
    else if(!lyra::touch_start()) ESP_LOGW("lyra","Touch initialization failed; serial shell remains available");
#endif
#endif
    lyra::set_extension(lyra::network_command);
    lyra::set_recalibrate(lyra::touch_recalibrate);
    static lyra::Console shell;
    output("\r\nLyra/OS 0.1.0-dev | serial console\r\nType HELP.\r\nlyra$ ");
    for(;;){uint8_t c;if(uart_read_bytes(UART_NUM_0,&c,1,pdMS_TO_TICKS(25))==1){
        if(!lyra::network_serial_feed(char(c),output)){
            lyra::network_serial_context(true);shell.feed(char(c),output);lyra::network_serial_context(false);
        }
    }lyra::touch_poll();lyra::network_poll();}
}
