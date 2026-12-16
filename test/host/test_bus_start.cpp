// SPDX-License-Identifier: MIT
// Host tests for what I2cBus::begin() does to a bus the last reset left stuck.
// Only the first begin() of a run looks at the lines, so each case is its own
// run: no argument is a healthy bus, else "held", "stuck" or "clock_low".
#include <cstdio>
#include <cstring>
#include <Arduino.h>
#include <Wire.h>
#include "testutil.h"
#include "../../src/chip/esp32c5_i2c_bus.h"

namespace Bus = Esp32C5::I2cBus;

int main(int argc, char** argv) {
    const char* which = argc > 1 ? argv[1] : "healthy";
    g_failures = 0;
    std::printf("begin() with the bus %s:\n", which);

    if (!std::strcmp(which, "healthy")) {
        g_sdaMode = SDA_HIGH;
        Bus::begin(27, 26, 100000);
        CHECK(g_sclWriteCount == 0, "a healthy bus gets no clocks");
        CHECK(g_pinWriteCount[27] == 0, "and no stop");

        // Later calls must leave the pins to the running controller.
        g_sdaMode = SDA_STUCK_LOW;
        Bus::begin(27, 26, 100000);
        CHECK(g_sclWriteCount == 0, "a repeat begin() never clocks the bus");
    } else if (!std::strcmp(which, "held")) {
        g_sdaMode = SDA_RELEASE_AFTER; g_sdaReleaseAtSclWrites = 11;   // the idle level, then five clocks
        Bus::begin(27, 26, 100000);
        CHECK(g_sclWriteCount == 11, "clocks stop as soon as SDA is released");
        CHECK(g_pinLevel[26] == HIGH, "SCL is left high");
        CHECK(g_pinWriteCount[27] == 3 && g_pinLevel[27] == HIGH, "then a stop: SDA low, released");
        CHECK(g_sclWritesAtWireBegin == 11, "all before the bus is opened");
    } else if (!std::strcmp(which, "stuck")) {
        g_sdaMode = SDA_STUCK_LOW;
        Bus::begin(27, 26, 100000);
        CHECK(g_sclWriteCount == 1 + 2 * 27, "gives up after 27 clocks");
        CHECK(g_pinWriteCount[27] == 0, "no stop while SDA is still held");
    } else if (!std::strcmp(which, "clock_low")) {
        g_sdaMode = SDA_STUCK_LOW; g_sclStuckLow = true;
        Bus::begin(27, 26, 100000);
        CHECK(g_sclWriteCount == 0, "both lines low is a different fault: not driven");
    } else {
        CHECK(false, "unknown case");
    }
    CHECK(g_wireBeginCount >= 1, "the bus is opened in every case");

    std::printf("test_bus_start (%s): %d failure(s)\n", which, g_failures);
    return g_failures;
}
