#include <Arduino.h>
#include "target.h"

TBeam1W2Board board;

#ifdef DISPLAY_CLASS
  DISPLAY_CLASS display;
  MomentaryButton user_btn(PIN_USER_BTN, 1000, true);
  UITask ui_task(&board, &display);
#endif

static SPIClass spi;

RADIO_CLASS radio = new Module(P_LORA_NSS, P_LORA_DIO_1, P_LORA_RESET, P_LORA_BUSY, spi);

WRAPPER_CLASS radio_driver(radio, board);

ESP32RTCClock fallback_clock;
AutoDiscoverRTCClock rtc_clock(fallback_clock);

#if ENV_INCLUDE_GPS
  #include <helpers/sensors/MicroNMEALocationProvider.h>
  NmeaGpsDriver gps_driver(Serial1);
  MicroNMEALocationProvider nmea(gps_driver, &rtc_clock);
  EnvironmentSensorManager sensors = EnvironmentSensorManager(nmea);
#else
  EnvironmentSensorManager sensors;
#endif

// RF switch for the LilyGO XY16E3AXP33 (LR2021) module, taken from LilyGO's t_beam_1w_lr2021.md:
//   sub-GHz TX  -> DIO8 HIGH
//   sub-GHz RX  -> all LOW
//   2.4GHz RX   -> DIO6 HIGH,  2.4GHz TX -> DIO7 HIGH  (not used by MeshCore on sub-GHz presets)
static const uint32_t rfswitch_dios[] = {
  RADIOLIB_LR2021_DIO5,
  RADIOLIB_LR2021_DIO6,
  RADIOLIB_LR2021_DIO7,
  RADIOLIB_LR2021_DIO8,
  RADIOLIB_NC,
};

static const Module::RfSwitchMode_t rfswitch_table[] = {
  //                    DIO5  DIO6  DIO7  DIO8
  { LR2021::MODE_STBY,  { LOW,  LOW,  LOW,  LOW  } },
  { LR2021::MODE_RX,    { LOW,  LOW,  LOW,  LOW  } },  // sub-GHz RX
  { LR2021::MODE_TX,    { LOW,  LOW,  LOW,  HIGH } },  // sub-GHz TX (PA on)
  { LR2021::MODE_RX_HF, { LOW,  HIGH, LOW,  LOW  } },  // 2.4GHz RX
  { LR2021::MODE_TX_HF, { LOW,  LOW,  HIGH, LOW  } },  // 2.4GHz TX
  END_OF_MODE_TABLE,
};

bool radio_init() {
  fallback_clock.begin();
  rtc_clock.begin(Wire);

  // Initialize SPI for radio
  spi.begin(P_LORA_SCLK, P_LORA_MISO, P_LORA_MOSI);

  // GPS serial initialized by EnvironmentSensorManager::begin()
  // Radio LDO (GPIO40) is switched on in TBeam1W2Board::begin() before this runs.

  bool success = radio.std_init(&spi);
  if (success) {
    radio.setRfSwitchTable(rfswitch_dios, rfswitch_table);
  }
  return success;
}

mesh::LocalIdentity radio_new_identity() {
  RadioNoiseListener rng(radio);
  return mesh::LocalIdentity(&rng);
}
