#include <Arduino.h>
#include <Wire.h>
#include <DevLabDDP.h>

#if defined(ARDUINO_ARCH_RP2040)
/* Both pin pairs below use I2C0, exposed as Wire by these variants. */
#define I2C_BUS Wire
#if defined(PIN_WIRE1_SDA) && defined(PIN_WIRE1_SCL) && \
    PIN_WIRE1_SDA == 24U && PIN_WIRE1_SCL == 25U
/* Pulsar connector pins. Core 3.1.0 incorrectly assigns them to Wire1. */
constexpr uint8_t I2C_SDA = 24U, I2C_SCL = 25U;
#else
/* Generic RP2040/RP2350 wiring. */
constexpr uint8_t I2C_SDA = 12U, I2C_SCL = 13U;
#endif
constexpr uint32_t I2C_CLOCK_HZ = 100000U;
#elif defined(ARDUINO_ARCH_ESP32)
#define I2C_BUS Wire
constexpr uint8_t I2C_SDA = 6U, I2C_SCL = 7U;
constexpr uint32_t I2C_CLOCK_HZ = 400000U;
#elif defined(ARDUINO_ARCH_STM32)
/* STM32duino: default I2C pins of the selected board. */
#define I2C_BUS Wire
constexpr uint8_t I2C_SDA = SDA, I2C_SCL = SCL;
constexpr uint32_t I2C_CLOCK_HZ = 400000U;
#elif defined(ARDUINO_ARCH_AVR)
/* AVR has fixed I2C pins (Uno/Nano: A4/A5). 100 kHz: 400 kHz fails through
 * the level shifter on the UNO. */
#define I2C_BUS Wire
constexpr uint8_t I2C_SDA = SDA, I2C_SCL = SCL;
constexpr uint32_t I2C_CLOCK_HZ = 100000U;
#else
#error "Use an ESP32, RP2040, RP2350, STM32, or AVR master"
#endif

constexpr uint8_t BUTTON_ADDRESS = 0x30U;
constexpr uint16_t BUTTON_DEVICE_ID = DevLabDDP::DEVICE_BUTTON;
constexpr uint8_t BUTTON_MASK = 0x01U;
constexpr uint16_t RESPONSE_DELAY_MS = 2U;
constexpr uint32_t PRINT_INTERVAL_MS = 200U;

DevLab_I2C_Orchestrator orchestrator(I2C_BUS, I2C_CLOCK_HZ);
DevLabDDP::Master master(orchestrator, BUTTON_DEVICE_ID);

void setup() {
  Serial.begin(115200);
  delay(1000);

  if (!orchestrator.begin(I2C_SDA, I2C_SCL)) {
    Serial.println("I2C initialization failed; check pins and wiring");
  }

  // Wait until the module answers with the expected device ID.
  DevLabDDP::DeviceInfo info;
  while (!master.matchesExpectedDevice(BUTTON_ADDRESS, &info)) {
    Serial.println("Waiting for the button module at 0x30 (ID 0x0110)...");
    delay(2000);
  }
  DevLabDDP::printDeviceInfo(Serial, BUTTON_ADDRESS, info, BUTTON_DEVICE_ID);
}

void loop() {
  int raw = master.readButtons(BUTTON_ADDRESS, RESPONSE_DELAY_MS);

  if (raw < 0) {
    Serial.println("Read error");
  } else {
    bool pressed = (raw & BUTTON_MASK) != 0;
    Serial.print("Button: ");
    Serial.print(pressed ? "PRESSED " : "RELEASED");
    Serial.print("  (raw = 0x");
    Serial.print(raw, HEX);
    Serial.println(")");
  }

  delay(PRINT_INTERVAL_MS);
}
