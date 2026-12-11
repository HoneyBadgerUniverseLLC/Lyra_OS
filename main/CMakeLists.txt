idf_component_register(SRCS "main.cpp" "lcd.cpp" "touch.cpp" "../src/touch_calibration.cpp" "../src/boot_screen.cpp" "../src/burrows_touch.cpp" "../src/shell.cpp" "../src/app_core.cpp" "../src/reversi.cpp" "../src/protocol.cpp" INCLUDE_DIRS "../include" REQUIRES esp_hw_support esp_system esp_driver_uart esp_driver_spi esp_driver_gpio)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
