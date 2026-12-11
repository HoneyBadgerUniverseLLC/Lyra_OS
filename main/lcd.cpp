// SPDX-License-Identifier: GPL-3.0-only
#include "lcd.hpp"
#include "boot_screen.hpp"
#include "sdkconfig.h"
#include "esp_log.h"
#if CONFIG_LYRA_PANEL_ILI9341 || CONFIG_LYRA_PANEL_ST7789
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_attr.h"
#include <initializer_list>
namespace {
constexpr auto dc=GPIO_NUM_2, bl=GPIO_NUM_21;
constexpr auto host=SPI2_HOST;
spi_device_handle_t spi=nullptr;
DMA_ATTR uint8_t row[lyra::panel_width*2];
void delay(unsigned ms){vTaskDelay(pdMS_TO_TICKS(ms));}
esp_err_t send(bool data,const uint8_t* bytes,unsigned n){
    if(!n)return ESP_OK;
    auto err=gpio_set_level(dc,data);
    if(err!=ESP_OK)return err;
    spi_transaction_t t{};t.length=n*8;
    if(n<=4){t.flags=SPI_TRANS_USE_TXDATA;for(unsigned i=0;i<n;++i)t.tx_data[i]=bytes[i];}
    else t.tx_buffer=bytes;
    return spi_device_polling_transmit(spi,&t);
}
esp_err_t cmd(uint8_t c,std::initializer_list<uint8_t> p={}){
    auto err=send(false,&c,1);
    if(err!=ESP_OK)return err;
    if(!p.size())return ESP_OK;
    // Copy short command parameters into DMA-capable memory.
    unsigned i=0;for(auto b:p)row[i++]=b;
    return send(true,row,i);
}
#define LCD_TRY(expr) do { auto e=(expr); if(e!=ESP_OK){ESP_LOGE("lyra-lcd","%s: %s",#expr,esp_err_to_name(e));return false;} } while(0)
}
namespace lyra {
bool lcd_start(){
    gpio_config_t pins{};pins.pin_bit_mask=(1ULL<<dc)|(1ULL<<bl);pins.mode=GPIO_MODE_OUTPUT;
    LCD_TRY(gpio_config(&pins));LCD_TRY(gpio_set_level(bl,0));
    spi_bus_config_t bus{};bus.mosi_io_num=13;bus.miso_io_num=-1;bus.sclk_io_num=14;bus.quadwp_io_num=-1;bus.quadhd_io_num=-1;bus.data4_io_num=-1;bus.data5_io_num=-1;bus.data6_io_num=-1;bus.data7_io_num=-1;bus.max_transfer_sz=sizeof row;
    LCD_TRY(spi_bus_initialize(host,&bus,SPI_DMA_CH_AUTO));
    spi_device_interface_config_t dev{};dev.clock_speed_hz=10000000;dev.spics_io_num=15;dev.queue_size=1;
#if CONFIG_LYRA_PANEL_ST7789
    dev.mode=3;
#else
    dev.mode=0;
#endif
    LCD_TRY(spi_bus_add_device(host,&dev,&spi));
    LCD_TRY(cmd(0x01));delay(150);
    LCD_TRY(cmd(0x28));
#if CONFIG_LYRA_PANEL_ILI9341
    LCD_TRY(cmd(0xc0,{0x23}));LCD_TRY(cmd(0xc1,{0x10}));LCD_TRY(cmd(0xc5,{0x3e,0x28}));LCD_TRY(cmd(0xc7,{0x86}));
    LCD_TRY(cmd(0xb1,{0x00,0x18}));LCD_TRY(cmd(0x36,{0x48}));
#else
    // V1.3 dual-USB CYD first-light report: horizontal mirror. Toggle MX only.
    LCD_TRY(cmd(0x36,{0x40}));
#endif
    LCD_TRY(cmd(0x3a,{0x55}));LCD_TRY(cmd(0x11));delay(150);
#if CONFIG_LYRA_PANEL_ST7789
    LCD_TRY(cmd(0x21));
#else
    LCD_TRY(cmd(0x20));
#endif
    LCD_TRY(cmd(0x2a,{0,0,0,239}));LCD_TRY(cmd(0x2b,{0,0,1,63}));LCD_TRY(cmd(0x2c));
    for(int y=0;y<panel_height;++y){boot_row(y,row);LCD_TRY(send(true,row,sizeof row));}
    LCD_TRY(cmd(0x29));delay(30);LCD_TRY(gpio_set_level(bl,1));
    ESP_LOGI("lyra-lcd","Boot test transmitted; verify orientation, colors and all four edges physically");
    return true;
}
bool lcd_draw(RowRenderer render){
    if(!spi||!render)return false;
    LCD_TRY(cmd(0x2a,{0,0,0,239}));LCD_TRY(cmd(0x2b,{0,0,1,63}));LCD_TRY(cmd(0x2c));
    for(int y=0;y<panel_height;++y){render(y,row);LCD_TRY(send(true,row,sizeof row));}
    return true;
}
bool lcd_mark(int x,int y,uint16_t color){
    if(!spi||x<0||x>=panel_width||y<0||y>=panel_height)return false;
    int x0=x>7?x-7:0,x1=x+7<panel_width?x+7:panel_width-1;
    int y0=y>7?y-7:0,y1=y+7<panel_height?y+7:panel_height-1;
    LCD_TRY(cmd(0x2a,{uint8_t(x0>>8),uint8_t(x0),uint8_t(x1>>8),uint8_t(x1)}));
    LCD_TRY(cmd(0x2b,{uint8_t(y0>>8),uint8_t(y0),uint8_t(y1>>8),uint8_t(y1)}));
    LCD_TRY(cmd(0x2c));
    for(int i=0;i<=x1-x0;++i){row[2*i]=uint8_t(color>>8);row[2*i+1]=uint8_t(color);}
    for(int j=y0;j<=y1;++j)LCD_TRY(send(true,row,2*(x1-x0+1)));
    return true;
}
}
#else
namespace lyra { bool lcd_start(){return false;} bool lcd_draw(RowRenderer){return false;} bool lcd_mark(int,int,uint16_t){return false;} }
#endif
