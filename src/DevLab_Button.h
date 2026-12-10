#ifndef DEVLAB_BUTTON_H
#define DEVLAB_BUTTON_H

#pragma once

#include "DevLabDDP.h"
#include "DevLabDDPConsole.h"
#include "DevLab_I2C_Orchestrator.h"

class DevLab_Button
{
public:
    /* DDP Device ID of the push-button module (DDP_DEVICE_ID in firmware). */
    static constexpr uint16_t DEVICE_ID = 0x0110U;

    /* Factory I2C address of the button module (STARTUP_I2C_ADDRESS). */
    static constexpr uint8_t DEFAULT_ADDRESS = 0x30U;

    /* Button mask (1 = pressed). Button S2 is wired to PA2 on the module. */
    static constexpr uint8_t S2 = 1U << 0;

    explicit DevLab_Button(TwoWire &wire = Wire, uint8_t address = DEFAULT_ADDRESS, uint32_t clock = 400000UL)
    : _bus(wire, clock), _ddp(_bus, DEVICE_ID), _address(address), _clock(clock) {}

    bool begin();
    bool begin(uint8_t sdaPin, uint8_t sclPin, uint32_t clock = 400000UL);
    bool beginRecovered(uint8_t sdaPin, uint8_t sclPin, uint32_t timeoutUs = 20000, bool restart = false);

    /* Reads the debounced button state (command 0x80). `pressed` is true
     * while the button is held. Returns false on an I2C error or if the
     * frame is invalid (bits 7..1 are reserved and always 0). */
    bool readPressed(bool &pressed);

    /* Polling helpers: update() reads the module once and keeps the previous
     * state, so wasPressed()/wasReleased() report edges between two update()
     * calls. Returns false on an I2C error (state is left unchanged). */
    bool update();
    bool isPressed() const { return _state; }
    bool wasPressed() const { return _state && !_previous; }
    bool wasReleased() const { return !_state && _previous; }

    /* Switch to the button module at another address, on the bus already
     * started. It does not change the module. */
    bool connect(uint8_t address);

    /* Writes the addresses of the button modules on the bus into list and
     * returns how many it found (at most maxCount). */
    uint8_t findDevices(uint8_t *list, uint8_t maxCount);
    /* Connects to the module even if its address was changed: tries the current
     * address first and otherwise searches the bus. Returns false when no
     * module, or more than one, is found. */
    bool locate();

    /* I2C address, stored in the module's flash. Changing it or restoring the
     * factory one restarts the module. Both fail if another device already
     * answers at the destination address. */
    bool changeAddress(uint8_t newAddress);
    bool readAddress(uint8_t &reportedAddress);
    bool usingStoredAddress(bool &stored);
    bool resetFactoryAddress();
    bool restart();

    /* User LED (PB5). Each command returns false on an I2C error or if the
     * module does not acknowledge it (firmware without LED support). The module
     * cannot report whether the LED is lit, so there is no state read-back. */
    bool ledOn();
    bool ledOff();
    /* Lights the LED for the stored pulse time and turns it off by itself.
     * Returns false while a previous pulse is still running. */
    bool ledPulse();
    /* Pulse duration in milliseconds: 25 to 1000 in steps of 25 (other values
     * return false). It is stored in the module's flash. */
    bool setPulseTime(uint16_t milliseconds);
    bool readPulseTime(uint16_t &milliseconds);

    bool busReady() const { return _busReady; }
    bool isConnected() const { return _verified; }
    uint8_t address() const { return _address; }
    const DevLabDDP::DeviceInfo &deviceInfo() const { return _info; }
    void printInfo(Print &out = Serial) const;

    DevLabDDP::Master &protocol() { return _ddp; }
    DevLab_I2C_Orchestrator &bus() { return _bus; }

private:
    static constexpr uint8_t CMD_READ_BUTTON = 0x80U;
    static constexpr uint16_t PULSE_UNIT_MS = 25U;
    static constexpr uint16_t PULSE_UNITS_MAX = 40U;

    bool verifyAfterRestart();
    bool sendLedCommand(uint8_t command, uint8_t ackCode);

    DevLab_I2C_Orchestrator _bus;
    DevLabDDP::Master _ddp;
    uint8_t _address;
    uint32_t _clock;
    bool _busReady = false;
    bool _verified = false;
    bool _state = false;
    bool _previous = false;
    DevLabDDP::DeviceInfo _info;
};

#endif
