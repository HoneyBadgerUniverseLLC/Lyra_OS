# CYD hardware qualification

Target candidate: ESP32-2432S028R, 2.8-inch resistive touchscreen.
Confirm actual revision and LCD controller (ILI9341 versus ST7789) before
enabling the driver. Published original-board pin candidates:
TFT SPI2 SCK14 MOSI13 MISO12 CS15 DC2 backlight21; touch SCK25 MOSI32
MISO39 CS33 IRQ36; SD SPI3 SCK18 MOSI23 MISO19 CS5. Touch and SD require
separate bus ownership or software touch SPI. These are not verified on
the physical board. Do not drive unused pins or assume PSRAM.

An original CYD flash backup is present in VegaOS/backups/cyd-v1.3-20261210.
Verify the attached serial identity and independently verify recovery
backup before flash. No proprietary firmware or credentials in Git.

Reference: https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display
