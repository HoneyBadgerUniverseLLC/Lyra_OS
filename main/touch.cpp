// SPDX-License-Identifier: GPL-3.0-only
#include "touch.hpp"
#include "touch_calibration.hpp"
#include "burrows_touch.hpp"
#include "lcd.hpp"
#include "sdkconfig.h"
#if CONFIG_LYRA_TOUCH
#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include "esp_log.h"
#include <algorithm>
#if CONFIG_LYRA_BURROWS
#include "nvs.h"
#include "nvs_flash.h"
#endif
namespace {
constexpr auto clk=GPIO_NUM_25,mosi=GPIO_NUM_32,cs=GPIO_NUM_33,miso=GPIO_NUM_39,irq=GPIO_NUM_36;
bool ready=false,held=false;
unsigned stage=0,stable=0,released=0;
lyra::RawTouch samples[4]{},previous{};
lyra::Calibration cal;
#if CONFIG_LYRA_BURROWS
lyra::Burrows desktop;
bool storage_ready=false;
bool load_cal(){
    nvs_handle_t handle;
    if(nvs_open("lyra_touch",NVS_READONLY,&handle)!=ESP_OK)return false;
    uint8_t bytes[lyra::calibration_bytes];size_t n=sizeof bytes;
    auto err=nvs_get_blob(handle,"panel_v1",bytes,&n);nvs_close(handle);
    return err==ESP_OK&&n==sizeof bytes&&cal.decode(bytes);
}
bool save_cal(){
    if(!storage_ready)return false;
    uint8_t bytes[lyra::calibration_bytes];if(!cal.encode(bytes))return false;
    nvs_handle_t handle;
    if(nvs_open("lyra_touch",NVS_READWRITE,&handle)!=ESP_OK)return false;
    auto err=nvs_set_blob(handle,"panel_v1",bytes,sizeof bytes);
    if(err==ESP_OK)err=nvs_commit(handle);
    nvs_close(handle);return err==ESP_OK;
}
void desktop_row(int y,uint8_t (&row)[480]){desktop.row(y,row);}
void draw_desktop(){if(!lyra::lcd_draw(desktop_row))ESP_LOGW("lyra-touch","Desktop render failed");}
#endif
void tick(){esp_rom_delay_us(2);}
uint8_t transfer(uint8_t data){
    uint8_t r=0;
    for(int bit=7;bit>=0;--bit){
        gpio_set_level(mosi,(data>>bit)&1);tick();
        gpio_set_level(clk,1);tick();
        r=uint8_t((r<<1)|gpio_get_level(miso));
        gpio_set_level(clk,0);tick();
    }
    return r;
}
int read_axis(uint8_t command){
    gpio_set_level(cs,0);tick();transfer(command);
    int high=transfer(0),low=transfer(0);
    gpio_set_level(cs,1);tick();return ((high<<8)|low)>>3 &4095;
}
bool read_sample(lyra::RawTouch& s){
    if(gpio_get_level(irq))return false;
    int xs[5],ys[5];
    for(int i=0;i<5;++i){xs[i]=read_axis(0xd0);ys[i]=read_axis(0x90);}
    if(gpio_get_level(irq))return false;
    std::sort(xs,xs+5);std::sort(ys,ys+5);
    if(xs[4]-xs[0]>250||ys[4]-ys[0]>250||xs[2]<30||xs[2]>4065||ys[2]<30||ys[2]>4065)return false;
    s={xs[2],ys[2]};return true;
}
void target(){
    auto p=lyra::targets[stage];
    lyra::lcd_mark(p.x,p.y,0xffe0);
    ESP_LOGI("lyra-touch","Tap target %u/4 at %d,%d, then release",stage+1,p.x,p.y);
}
}
namespace lyra {
bool touch_start(){
    gpio_config_t out{};out.pin_bit_mask=(1ULL<<clk)|(1ULL<<mosi)|(1ULL<<cs);out.mode=GPIO_MODE_OUTPUT;
    gpio_config_t in{};in.pin_bit_mask=(1ULL<<miso)|(1ULL<<irq);in.mode=GPIO_MODE_INPUT;
    // Preload inactive chip-select before enabling the output.
    if(gpio_set_level(cs,1)!=ESP_OK||gpio_config(&out)!=ESP_OK||gpio_config(&in)!=ESP_OK)return false;
    gpio_set_level(cs,1);gpio_set_level(clk,0);gpio_set_level(mosi,0);
    ready=true;
#if CONFIG_LYRA_BURROWS
    // Never erase or reformat NVS on initialization failure.
    auto err=nvs_flash_init();storage_ready=err==ESP_OK;
    if(!storage_ready)ESP_LOGW("lyra-touch","NVS unavailable: %s; calibration is RAM-only",esp_err_to_name(err));
    if(storage_ready&&load_cal()){stage=4;held=true;ESP_LOGI("lyra-touch","Saved calibration restored");draw_desktop();return true;}
#endif
    target();return true;
}
bool touch_recalibrate(){
    if(!ready)return false;
    stage=0;stable=0;held=true;released=0;cal.valid=false;
    lcd_draw(boot_row);target();return true;
}
void touch_poll(){
    if(!ready)return;
    if(gpio_get_level(irq)){
        stable=0;if(++released>=2){held=false;released=2;}return;
    }
    released=0;if(held)return;
    RawTouch s;
    if(!read_sample(s)){stable=0;return;}
    if(stable&& (std::abs(s.x-previous.x)>120||std::abs(s.y-previous.y)>120))stable=0;
    previous=s;if(++stable<2)return;
    stable=0;held=true;
    ESP_LOGI("lyra-touch","RAW %d %d",s.x,s.y);
    if(stage<4){
        auto p=targets[stage];lcd_mark(p.x,p.y,0x07e0);
        samples[stage++]=s;
        if(stage<4){target();return;}
        if(!cal.fit(samples)){stage=0;ESP_LOGW("lyra-touch","Calibration rejected; repeat four targets");target();return;}
        #if CONFIG_LYRA_BURROWS
        if(save_cal())ESP_LOGI("lyra-touch","Calibration saved");
        else ESP_LOGW("lyra-touch","Calibration RAM-only; saving failed");
        draw_desktop();
#else
        ESP_LOGI("lyra-touch","Calibrated (RAM only)");
#endif
    }else{
        auto p=cal.map(s);
#if CONFIG_LYRA_BURROWS
        auto result=desktop.tap(p);
        if(result==TapResult::Calibrate){touch_recalibrate();}
        else if(result==TapResult::Redraw)draw_desktop();
#else
        lcd_mark(p.x,p.y,0xf81f);
#endif
        ESP_LOGI("lyra-touch","POINT %d %d",p.x,p.y);
    }
}
}
#else
namespace lyra { bool touch_start(){return false;} void touch_poll(){} bool touch_recalibrate(){return false;} }
#endif
