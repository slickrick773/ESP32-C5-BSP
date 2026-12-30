// SPDX-License-Identifier: MIT
// Host test for the CST3530 (2.8" board) read path: a short/partial I2C packet
// must never be published as a coordinate, and a complete packet must decode to
// the native-portrait coordinate the bit layout implies. Compiles against the
// REAL 2.8" touch driver, paralleling test_touch.cpp (the FT6336 / 3.5" one).
#include <cstdio>
#include <Arduino.h>
#include <Wire.h>
#include <freertos/semphr.h>
#include "testutil.h"
#include "../../src/chip/esp32c5_i2c_bus.h"
#include "../../src/board/ws_c5_28/ws_c5_28_touch.h"

namespace Bus = Esp32C5::I2cBus;

// Build a 9-byte CST3530 first-contact packet (register 0xD0070000 layout):
//   p[3]&0x0F = count, p[8]&0xF0 = finger-down,
//   nx = ((p[7]&0x0F)<<8)|p[4], ny = ((p[7]&0xF0)<<4)|p[5].
static void packet(uint8_t out[9], unsigned count, bool down, uint16_t nx, uint16_t ny) {
    for (int i = 0; i < 9; i++) out[i] = 0;
    out[3] = (uint8_t)(count & 0x0F);
    out[4] = (uint8_t)(nx & 0xFF);
    out[5] = (uint8_t)(ny & 0xFF);
    out[7] = (uint8_t)(((nx >> 8) & 0x0F) | ((ny >> 4) & 0xF0));
    out[8] = down ? 0xF0 : 0x00;
}

// The CST3530 can be asleep at start-up and answer only once a finger lands.
// A missed probe in begin() must not leave touch dead until the next reset.
// Runs first: the driver's state starts fresh with the process.
static void testLateAnswer() {
    using WsC5_28::Touch::SampleStatus;
    std::printf("Touch keeps asking for a chip that missed the start-up probe:\n");
    uint8_t full[9];
    packet(full, 1, true, 100, 200);
    mockWireSetResponse(9, full, 9);

    int probes = g_wireProbeCount, writes = g_wireWriteCount;
    unsigned requests = g_wireRequestCount;
    CHECK(WsC5_28::Touch::readSample().status == SampleStatus::Unavailable,
          "readSample() before begin() is Unavailable");
    CHECK(g_wireProbeCount == probes && g_wireWriteCount == writes &&
              g_wireRequestCount == requests, "and does not touch the bus");

    g_wireEndTransStatus = 2;     // address not acknowledged
    CHECK(!WsC5_28::Touch::begin() && !WsC5_28::Touch::present(),
          "begin() reports a silent chip as not present");

    probes = g_wireProbeCount; writes = g_wireWriteCount; requests = g_wireRequestCount;
    int gives = g_giveCount;
    for (int i = 0; i < 3; i++)
        CHECK(WsC5_28::Touch::readSample().status == SampleStatus::Unavailable,
              "a silent chip reads as Unavailable, not Error or Released");
    CHECK(g_wireProbeCount == probes + 3, "each sample asks once");
    CHECK(g_wireWriteCount == writes && g_wireRequestCount == requests,
          "with the address only: no data byte, no read");
    CHECK(g_giveCount == gives + 3, "and releases the bus lock each time");

    g_takeResult = pdFALSE;
    probes = g_wireProbeCount;
    CHECK(WsC5_28::Touch::readSample().status == SampleStatus::Unavailable &&
              g_wireProbeCount == probes, "a busy bus is not probed");
    g_takeResult = pdTRUE;

    g_wireEndTransStatus = 0;     // a finger lands and the chip wakes
    mockWireSetResponse(9, full, 9);
    gives = g_giveCount;
    const auto first = WsC5_28::Touch::readSample();
    CHECK(first.status == SampleStatus::Contact && first.x == 100 && first.y == 200,
          "the sample that finds the chip also returns the touch");
    CHECK(WsC5_28::Touch::present(), "present() is true once it has answered");
    CHECK(g_giveCount == gives + 1, "the lock is released exactly once");

    probes = g_wireProbeCount;
    mockWireSetResponse(9, full, 9);
    WsC5_28::Touch::readSample();
    CHECK(g_wireProbeCount == probes, "a chip that has answered is no longer probed");

    g_wireEndTransStatus = 2;
    CHECK(WsC5_28::Touch::readSample().status == SampleStatus::Error &&
              WsC5_28::Touch::present(), "a later silent read is an Error, not absence");
    g_wireEndTransStatus = 0;
}

int main() {
    g_failures = 0;
    Bus::begin(0, 1, 100000);     // 2.8" bus pins (SDA 0 / SCL 1)
    g_takeResult = pdTRUE;        // read() takes lock(0); let it succeed
    g_wireEndTransStatus = 0;     // register-address writes and the ack all ACK

    testLateAnswer();

    // From here the chip answers begin()'s probe (status 0), as on a normal start.
    WsC5_28::Touch::begin();

    std::printf("Touch::read() rejects a short packet:\n");
    uint16_t x = 0xFFFF, y = 0xFFFF;
    uint8_t full[9];
    packet(full, 1, true, 100, 200);
    // requestFrom reports only 4 of 9 bytes: a dropped transfer -> must reject.
    mockWireSetResponse(4, full, 9);
    bool got = WsC5_28::Touch::read(x, y);
    CHECK(got == false, "read() returns false on a short (partial) packet");
    CHECK(x == 0xFFFF && y == 0xFFFF, "read() publishes no coordinate on a short read");
    mockWireSetResponse(4, full, 9);
    const auto bad = WsC5_28::Touch::readSample();
    CHECK(bad.status == WsC5_28::Touch::SampleStatus::Error,
          "readSample() classifies a short packet as Error");

    std::printf("Touch::read() accepts a complete packet:\n");
    x = 0; y = 0;
    packet(full, 1, true, 100, 200);
    mockWireSetResponse(9, full, 9);
    got = WsC5_28::Touch::read(x, y);
    CHECK(got == true, "read() returns true on a complete 1-contact packet");
    CHECK(x == 100 && y == 200, "read() decodes the correct native coordinate");
    mockWireSetResponse(9, full, 9);
    const auto contact = WsC5_28::Touch::readSample();
    CHECK(contact.status == WsC5_28::Touch::SampleStatus::Contact,
          "readSample() classifies a valid point as Contact");
    CHECK(contact.x == 100 && contact.y == 200,
          "readSample() publishes the valid coordinate");

    std::printf("Touch::read() treats finger-up as no touch:\n");
    x = 0xFFFF; y = 0xFFFF;
    packet(full, 0, false, 0, 0);     // count 0, down flag clear -> a real lift
    mockWireSetResponse(9, full, 9);
    got = WsC5_28::Touch::read(x, y);
    CHECK(got == false, "read() returns false on a finger-up packet");
    CHECK(x == 0xFFFF && y == 0xFFFF, "read() publishes no coordinate on finger-up");
    mockWireSetResponse(9, full, 9);
    const auto lift = WsC5_28::Touch::readSample();
    CHECK(lift.status == WsC5_28::Touch::SampleStatus::Released,
          "readSample() distinguishes a confirmed release");

    std::printf("Touch::read() rejects an out-of-range coordinate:\n");
    x = 0xFFFF; y = 0xFFFF;
    packet(full, 1, true, 240, 0);    // nx == PANEL_W -> out of bounds
    mockWireSetResponse(9, full, 9);
    got = WsC5_28::Touch::read(x, y);
    CHECK(got == false, "read() returns false when nx >= 240");

    g_takeResult = pdFALSE;
    const auto busy = WsC5_28::Touch::readSample();
    CHECK(busy.status == WsC5_28::Touch::SampleStatus::Unavailable,
          "readSample() distinguishes a busy shared bus");
    g_takeResult = pdTRUE;

    std::printf("Touch::toLandscape() maps native->landscape at rotation 1:\n");
    int sx = -1, sy = -1;
    WsC5_28::Touch::toLandscape(100, 200, sx, sy);
    // sx = y = 200; sy = (PANEL_W-1) - x = 239 - 100 = 139.
    CHECK(sx == 200 && sy == 139, "toLandscape(100,200) -> (200,139)");

    std::printf("test_touch_28: %d failure(s)\n", g_failures);
    return g_failures;
}
