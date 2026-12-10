#include "DevLab_Button.h"

bool DevLab_Button::begin() {
    _verified = false;
    _bus.setClock(_clock);
    _busReady = _bus.begin();
    if (!_busReady) return false;
    return (_verified = _ddp.matchesExpectedDevice(_address, &_info));
}

bool DevLab_Button::begin(uint8_t sdaPin, uint8_t sclPin, uint32_t clock) {
    _verified = false;
    _clock = clock;
    _bus.setClock(_clock);
    _busReady = _bus.begin(sdaPin, sclPin);
    if (!_busReady) return false;
    return (_verified = _ddp.matchesExpectedDevice(_address, &_info));
}

bool DevLab_Button::beginRecovered(uint8_t sdaPin, uint8_t sclPin, uint32_t timeoutUs, bool restart) {
    _verified = false;
    _bus.setClock(_clock);
    _busReady = _bus.beginRecovered(sdaPin, sclPin, timeoutUs, restart);
    if (!_busReady) return false;
    return (_verified = _ddp.matchesExpectedDevice(_address, &_info));
}

bool DevLab_Button::connect(uint8_t address) {
    _verified = false;
    _state = _previous = false;
    DevLabDDP::DeviceInfo info;
    if (!_busReady || !_ddp.matchesExpectedDevice(address, &info)) return false;
    _address = address;
    _info = info;
    return (_verified = true);
}

uint8_t DevLab_Button::findDevices(uint8_t *list, uint8_t maxCount) {
    uint8_t count = 0U;
    if (!_busReady) return count;
    for (uint8_t address = 0x08U; address <= 0x77U && count < maxCount; ++address) {
        if (_bus.ping(address) && _ddp.matchesExpectedDevice(address)) list[count++] = address;
    }
    return count;
}

bool DevLab_Button::locate() {
    if (connect(_address)) return true;

    /* Adopt a module found on the bus only when there is no ambiguity. */
    uint8_t found[2];
    return findDevices(found, 2U) == 1U && connect(found[0]);
}

/* The module reboots after an address change, a factory reset or a restart. */
static constexpr uint16_t RESTART_MS = 300U;

bool DevLab_Button::verifyAfterRestart() {
    delay(RESTART_MS);
    return (_verified = _ddp.matchesExpectedDevice(_address, &_info));
}

bool DevLab_Button::changeAddress(uint8_t newAddress) {
    if (!_verified) return false;
    if (newAddress == _address) return true;
    if (!_ddp.setI2cAddress(_address, newAddress)) return false;
    _address = newAddress;
    return true;
}

bool DevLab_Button::readAddress(uint8_t &reportedAddress) {
    return _verified && _ddp.getI2cAddress(_address, reportedAddress);
}

bool DevLab_Button::usingStoredAddress(bool &stored) {
    uint8_t value = 0U;
    if (!_verified || !_ddp.readCommand(_address, CMD_GET_I2C_STATUS, &value, 1U)) return false;
    stored = value != 0U;
    return true;
}

bool DevLab_Button::resetFactoryAddress() {
    if (!_verified) return false;
    if (_address != DEFAULT_ADDRESS && _ddp.ping(DEFAULT_ADDRESS)) return false;

    /* The delay covers the flash write. */
    uint8_t response = 0U;
    if (!_ddp.readCommand(_address, CMD_RESET_FACTORY, &response, 1U, 50U) ||
        (response & 0x0FU) != RESP_FACTORY_RESET) return false;

    /* The module keeps answering at the old address until it restarts. */
    if (!_ddp.reset(_address)) return false;
    _address = DEFAULT_ADDRESS;
    return verifyAfterRestart();
}

bool DevLab_Button::restart() {
    return _verified && _ddp.reset(_address) && verifyAfterRestart();
}

void DevLab_Button::printInfo(Print &out) const {
    DevLabDDP::printDeviceInfo(out, _address, _info, _ddp.expectedDeviceId());
}

bool DevLab_Button::readPressed(bool &pressed) {
    if (!_verified) return false;
    uint8_t raw = 0U;
    if (!_ddp.readCommand(_address, CMD_READ_BUTTON, &raw, 1U, 2U) ||
        (raw & 0xFEU) != 0U) return false;
    pressed = (raw & S2) != 0U;
    return true;
}

bool DevLab_Button::update() {
    bool pressed;
    if (!readPressed(pressed)) return false;
    _previous = _state;
    _state = pressed;
    return true;
}

bool DevLab_Button::sendLedCommand(uint8_t command, uint8_t ackCode) {
    if (!_verified) return false;
    uint8_t ack = 0U;
    // The upper nibble of the acknowledgement carries the button state.
    return _ddp.readCommand(_address, command, &ack, 1U, 2U) &&
           (ack & 0x0FU) == ackCode;
}

bool DevLab_Button::ledOn() {
    return sendLedCommand(CMD_USRLED_ON, RESP_USRLED_ON);
}

bool DevLab_Button::ledOff() {
    return sendLedCommand(CMD_USRLED_OFF, RESP_USRLED_OFF);
}

bool DevLab_Button::ledPulse() {
    return sendLedCommand(CMD_USRLED_TOGGLE, RESP_USRLED_TOGGLE);
}

bool DevLab_Button::setPulseTime(uint16_t milliseconds) {
    if (!_verified || milliseconds % PULSE_UNIT_MS != 0U) return false;
    const uint16_t units = milliseconds / PULSE_UNIT_MS;
    if (units < 1U || units > PULSE_UNITS_MAX) return false;

    // Two-step DDP setter: the selector is acknowledged first, then the value
    // is acknowledged again once the module has stored it.
    uint8_t ack = 0U;
    if (!_ddp.readCommand(_address, CMD_SET_TOGGLE_TIME, &ack, 1U, 10U) ||
        (ack & 0x0FU) != RESP_TOGGLE_TIME_SET) return false;
    return _ddp.readCommand(_address, (uint8_t)units, &ack, 1U, 20U) &&
           (ack & 0x0FU) == RESP_TOGGLE_TIME_SET;
}

bool DevLab_Button::readPulseTime(uint16_t &milliseconds) {
    if (!_verified) return false;
    uint8_t units = 0U;
    if (!_ddp.readCommand(_address, CMD_GET_TOGGLE_TIME, &units, 1U, 5U) ||
        units < 1U || units > PULSE_UNITS_MAX) return false;
    milliseconds = (uint16_t)units * PULSE_UNIT_MS;
    return true;
}
