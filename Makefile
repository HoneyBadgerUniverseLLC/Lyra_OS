CXX ?= c++
CXXFLAGS = -std=c++17 -Wall -Wextra -Werror -Iinclude
.PHONY: host test
host:
	mkdir -p .host-build
	$(CXX) $(CXXFLAGS) src/shell.cpp src/app_core.cpp tools/host.cpp -o .host-build/lyra
test: host
	$(CXX) $(CXXFLAGS) tests/pilot_session_test.cpp -o .host-build/pilot_session_test
	.host-build/pilot_session_test
	$(CXX) -std=c++17 -Wall -Wextra -Werror -Iinclude tests/pilot_conformance.cpp -o .host-build/pilot_conformance
	python3 tests/pilot_conformance.py
	$(CXX) $(CXXFLAGS) src/shell.cpp src/app_core.cpp tests/shell_test.cpp -o .host-build/shell_test
	.host-build/shell_test
	$(CXX) $(CXXFLAGS) src/app_core.cpp tests/app_core_test.cpp -o .host-build/app_core_test
	.host-build/app_core_test
	$(CXX) $(CXXFLAGS) src/reversi.cpp tests/reversi_test.cpp -o .host-build/reversi_test
	.host-build/reversi_test
	$(CXX) $(CXXFLAGS) src/protocol.cpp tests/protocol_test.cpp -o .host-build/protocol_test
	.host-build/protocol_test
	$(CXX) $(CXXFLAGS) tests/life_stripe_test.cpp -o .host-build/life_stripe_test
	.host-build/life_stripe_test
	$(CC) -std=c11 -Wall -Wextra -Werror apps/tesseragrid/engine_test.c -o .host-build/tessera_engine_test
	.host-build/tessera_engine_test
	$(CXX) $(CXXFLAGS) src/boot_screen.cpp tests/boot_screen_test.cpp -o .host-build/boot_screen_test
	.host-build/boot_screen_test
	$(CXX) $(CXXFLAGS) src/touch_calibration.cpp tests/touch_calibration_test.cpp -o .host-build/touch_calibration_test
	.host-build/touch_calibration_test
	$(CXX) $(CXXFLAGS) src/boot_screen.cpp src/burrows_touch.cpp src/touch_console.cpp src/shell.cpp src/app_core.cpp src/reversi.cpp tests/burrows_touch_test.cpp -o .host-build/burrows_touch_test
	.host-build/burrows_touch_test
	$(CXX) $(CXXFLAGS) src/touch_console.cpp src/shell.cpp src/app_core.cpp tests/touch_console_test.cpp -o .host-build/touch_console_test
	.host-build/touch_console_test
	$(CXX) $(CXXFLAGS) src/wifi_input.cpp tests/wifi_input_test.cpp -o .host-build/wifi_input_test
	.host-build/wifi_input_test
	$(CXX) $(CXXFLAGS) tests/peer_wire_test.cpp -o .host-build/peer_wire_test
	.host-build/peer_wire_test
