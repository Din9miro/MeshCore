#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <helpers/ESP32Board.h>
#include "variant.h"

// LilyGo T-Beam 1W2 with LR2021 + external PA (XY16E3AXP33 module)
//
// LDO_EN (GPIO 40): HIGH powers the LR2021 + LNA (separate LDO chip on the board)
// TCXO:             supplied by the LR2021 itself (3.0V)
// PA/LNA path:      switched by LR2021 DIO5-DIO8 (RadioLib RF switch table, see target.cpp)
// GPIO 21:          radio DIO11, an INPUT to the MCU - not an LNA enable like on the SX1262 board
// PA needs VCC 4.0-8.0V; 7.4V battery (2A+) recommended. Sub-GHz max 22dBm in, 2.4GHz PA max 8dBm.

class TBeam1W2Board : public ESP32Board {
public:
  enum FanMode { FAN_ON, FAN_OFF, FAN_AUTO };

private:
  bool radio_powered = false;
  bool _stopped = false;
  KeyValueStore* _prefs = nullptr;
  FanMode _mode = FAN_AUTO;
  int _lo_c = FAN_DEFAULT_LO_C;
  int _hi_c = FAN_DEFAULT_HI_C;
  bool _thermal_on = false;  // onoff hysteresis; TX boost must not latch this
  bool _fan_on = true;
  float _temp_c = NAN;
  bool _tx_active = false;
  bool _tx_cooldown_active = false;
  uint32_t _tx_until_ms = 0;
  TaskHandle_t _fan_task = nullptr;
  mutable portMUX_TYPE _fan_mux = portMUX_INITIALIZER_UNLOCKED;

  void startFanTask();
  void updateFan();
  void setFanOutputLocked(bool enabled);
  float readNtcTempC();
  int cooldownSecsLocked();
  bool isTxCoolingLocked(uint32_t now);
  bool ntcImplausible(float temp_c) const;
  bool persistKey(const char* key, const char* value);
  static bool parseIntArg(const char* text, int& value);
  void loadFanPrefs();
  const char* modeNameLocked() const;
  static void fanTaskThunk(void* arg);

public:
  void begin();
  void attachDynamicPrefs(KeyValueStore* prefs);
  bool handleCommand(const char* command, uint32_t sender_timestamp, char* reply) override;
  void onBeforeTransmit() override;
  void onAfterTransmit() override;
  uint16_t getBattMilliVolts() override;
  const char* getManufacturerName() const override;
  void powerOff() override;

  void setFanEnabled(bool enabled);
  bool isFanEnabled() const;
};
