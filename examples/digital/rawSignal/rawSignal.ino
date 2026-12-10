/**
 * @file rawSignal.ino
 * @brief Reads the SIGNAL pin of the button module with a digital input.
 *
 * This does not use I2C. SIGNAL is the button itself, with a 10k pull-up and a
 * 100nF capacitor on the module:
 *
 *   HIGH = released
 *   LOW  = pressed
 *
 * The signal is raw: the I2C commands return it debounced by the firmware, here
 * a press may show a few quick changes (bounce). The sketch prints every change
 * with the time since the previous one.
 *
 * Wiring (header J2 of the module):
 *   SIGNAL -> SIGNAL_PIN
 *   GND    -> GND
 *   VCC    -> 3.3 V
 * On a 3.3 V board do not power the module with 5 V: SIGNAL follows VCC.
 *
 * Open the Serial monitor at 115200 baud.
 *
 * @author Jonathan Mejorado
 * @organization UNIT Electronics MX
 */

#include <Arduino.h>

// Change it to the pin where you connected SIGNAL.
#if defined(ARDUINO_ARCH_AVR)
constexpr int SIGNAL_PIN = 2;
#elif defined(ARDUINO_ARCH_STM32)
constexpr int SIGNAL_PIN = PB0;
#elif defined(ARDUINO_ARCH_ESP32)
constexpr int SIGNAL_PIN = 4;
#else
constexpr int SIGNAL_PIN = 15;
#endif

int lastLevel = HIGH;
uint32_t lastChangeUs = 0U;

void printLevel(int level) {
  Serial.print(level == LOW ? "SIGNAL=0  pressed" : "SIGNAL=1  released");
}

void setup() {
  Serial.begin(115200);
  delay(2000U);
  // The pull-up only matters if the wire is disconnected.
  pinMode(SIGNAL_PIN, INPUT_PULLUP);

  Serial.print("Reading SIGNAL on pin ");
  Serial.println(SIGNAL_PIN);
  lastLevel = digitalRead(SIGNAL_PIN);
  lastChangeUs = micros();
  printLevel(lastLevel);
  Serial.println();
}

void loop() {
  const int level = digitalRead(SIGNAL_PIN);
  if (level == lastLevel) return;

  const uint32_t now = micros();
  printLevel(level);
  Serial.print("  after ");
  Serial.print((now - lastChangeUs) / 1000.0f, 2);
  Serial.println(" ms");
  lastLevel = level;
  lastChangeUs = now;
}
