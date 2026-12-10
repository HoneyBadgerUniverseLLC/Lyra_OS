idf_component_register(SRCS "main.cpp" "../src/shell.cpp" "../src/app_core.cpp" "../src/reversi.cpp" "../src/protocol.cpp" INCLUDE_DIRS "../include" REQUIRES esp_hw_support esp_system esp_driver_uart)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
