// SPDX-License-Identifier: MIT
// See esp32c5_i2c_bus.h. The reopen quirk and timeout-restore are verified on
// hardware; the lock mirrors the fleet's proven shared-bus mutex.
#include "esp32c5_i2c_bus.h"
#include <Arduino.h>
#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace Esp32C5 {
namespace I2cBus {

static int      s_sda = -1, s_scl = -1;
static uint32_t s_hz  = 100000;
static bool     s_up  = false;
static SemaphoreHandle_t s_mux = nullptr;

// Pulse SCL (open drain, never driven high) until SDA reads high, `most` times at
// most. Both pins must already be inputs. Leaves SCL released.
static void clockUntilReleased(int sda, int scl, int most) {
    digitalWrite(scl, HIGH);   // level first, so taking the pin over is not a clock
    pinMode(scl, OUTPUT_OPEN_DRAIN);
    for (int i = 0; i < most && digitalRead(sda) == LOW; i++) {
        digitalWrite(scl, LOW);  delayMicroseconds(5);
        digitalWrite(scl, HIGH); delayMicroseconds(5);
    }
}

// A chip reset that cuts a read short leaves the slave still driving SDA low,
// waiting for the clocks of the byte it was sending. It keeps its power, so it
// stays that way across further resets. Clock high with data low is that state:
// clock the byte out, then send a stop. A healthy bus is only looked at.
static void freeAtStart(int sda, int scl) {
    pinMode(sda, INPUT_PULLUP);
    pinMode(scl, INPUT_PULLUP);
    delayMicroseconds(50);
    if (digitalRead(sda) == HIGH || digitalRead(scl) == LOW) return;

    clockUntilReleased(sda, scl, 27);   // up to three bytes
    if (digitalRead(sda) == HIGH) {     // stop: SDA low, then released, SCL high
        digitalWrite(sda, HIGH);        // level first, as above
        pinMode(sda, OUTPUT_OPEN_DRAIN);
        digitalWrite(sda, LOW);  delayMicroseconds(5);
        digitalWrite(sda, HIGH); delayMicroseconds(5);
    }
    pinMode(sda, INPUT_PULLUP);
    pinMode(scl, INPUT_PULLUP);
}

void begin(int sda, int scl, uint32_t hz) {
    if (!s_up) freeAtStart(sda, scl);   // only before the controller owns the pins
    s_sda = sda; s_scl = scl; s_hz = hz;
    if (!s_mux) s_mux = xSemaphoreCreateMutex();
    Wire.begin(sda, scl, hz);
    s_up = true;
}

void reopen() {
    if (!s_up) return;
    Wire.end();
    Wire.begin(s_sda, s_scl, s_hz);
}

bool recover() {
    if (!s_up) return false;   // not initialised -- cannot recover
    pinMode(s_sda, INPUT_PULLUP);
    pinMode(s_scl, INPUT_PULLUP);
    // Not wedged: SDA is already released. Report that (it is a statement about
    // SDA only, not about whether the bus or any peripheral is actually usable).
    if (digitalRead(s_sda) == HIGH) { reopen(); return true; }

    // Pulse SCL up to 9 times so a mid-byte slave can finish and release SDA.
    clockUntilReleased(s_sda, s_scl, 9);
    // Honest result: sample SDA now, BEFORE reopening the controller, and return
    // exactly that -- SDA observed released (high). If a slave is still holding it
    // low the pulses did not free it, and we say so rather than claim a recovery
    // we cannot see. This asserts nothing about bus usability beyond that sample.
    const bool released = (digitalRead(s_sda) == HIGH);
    reopen();   // restart the controller after the sample
    return released;
}

bool lock(uint32_t timeoutMs) {
    if (!s_mux) return true;   // not initialised: single owner, nothing to serialise
    const TickType_t ticks = (timeoutMs == UINT32_MAX) ? portMAX_DELAY
                                                       : pdMS_TO_TICKS(timeoutMs);
    return xSemaphoreTake(s_mux, ticks) == pdTRUE;
}

void unlock() {
    if (s_mux) xSemaphoreGive(s_mux);
}

TimeoutGuard::TimeoutGuard(uint16_t timeoutMs) : saved_(Wire.getTimeOut()) {
    Wire.setTimeOut(timeoutMs);
}
TimeoutGuard::~TimeoutGuard() {
    Wire.setTimeOut(saved_);
}

}  // namespace I2cBus
}  // namespace Esp32C5
