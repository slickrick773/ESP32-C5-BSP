# 3.5-inch microSD test

Build with `pio run -d examples/sd_35`. For verified ROM-loader flashing, see
[c5flash](../../tools/c5flash/README.md). Monitor USB serial at 115200. Flash
only to the Waveshare ESP32-C5-Touch-LCD-3.5, with a FAT-formatted card fitted.

The test mounts the card (up to three tries, since a good card can miss its
first start-up after a reset), prints its type and size, writes a 47-byte file
`/bsp_sd_test.txt`, reads it back, compares it, deletes it, and prints `PASS`
or `FAIL`. Nothing else on the card is touched. No display is rendered and the
backlight stays off.

## Hardware result

On November 10, 2026 a 3.5-inch board with a 29.8 GB SDHC card reported:

```
[sd_35] mounted: SDHC/SDXC, 29850 MB
[sd_35] wrote and read back 47 bytes: match
[sd_35] result: PASS
```

That is one card, one board, at the example's 4 MHz SPI clock.

## Wiring and startup

The card shares the display's SPI bus: SCLK 6, MOSI 7, MISO 2, with its own
chip select on GPIO 9. `WsC5_35::begin(0)` resets the SPI peripheral and drives
both the display and SD chip selects inactive before the card is used.

## With the display running

A bench build (not this example) mounted the card through the display
library's SPI object and, across 12 full-screen redraws, wrote a 4 KB file in
pieces between the 480 strips sent to the panel, then read it back each time.
All 12 files matched. The owner reported the screen looked normal afterwards.
With TFT_eSPI, pass `tft.getSPIinstance()` to `SD.begin()` so both devices
use one SPI object.

## Faster clocks

The example stays at 4 MHz. On December 16, 2026 a bench build (not this
example) wrote and read back 8 MB at each of five settings up to 25 MHz (24 MHz
given), with the display idle and redrawing, without an error: one board, one
29.7 GB card. To go faster, change `kSpiHz`.
Separate ESP-IDF firmware also ran a card at a true 20 MHz with Wi-Fi hopping,
without an error. [Speeds and limits](../../docs/BOARD-WS-C5-35.md#microsd).

## Limits

Clocks above 24 MHz, other card types and sizes, large files, and hot
insertion are unverified in this BSP. Card and display traffic were
interleaved from one task; use from two tasks at once is untested.
