#pragma once
#include <stdint.h>
namespace Lab {
constexpr uint8_t N=4, TOWERS=4;
constexpr uint8_t SOURCE[N]={25,26,27,14};
constexpr uint8_t SENSE[N]={34,35,32,33}; // ADC1
constexpr uint8_t LED[N]={16,17,18,19};  // ESP32-WROOM-32
constexpr char LINE[N]={'R','Y','B','N'};
constexpr uint8_t SDA_PIN=21, SCL_PIN=22;
constexpr uint8_t LCD_COLS=20, LCD_ROWS=4;
constexpr char AP_NAME[]="Signal-Lab-Demo";
constexpr char AP_PASS[]="ChangeThisDemoPassword"; // change for your lab
constexpr uint16_t SETTLE_MS=15, ADC_SAMPLES=64;
constexpr uint8_t CONFIRM_SCANS=3, CAL_SCANS=5;
// Update actual values after measuring individual resistors with power OFF.
constexpr float RS[N]={1500,1500,1500,1500};
constexpr float RL[N][TOWERS]={
  {470,470,470,470}, {470,470,470,470},
  {470,470,470,470}, {470,470,470,470}
};
constexpr float HIGH_V[N]={3.3f,3.3f,3.3f,3.3f};
constexpr float LOW_V[N]={0,0,0,0};
// Optional measured effective GPIO output resistance (ohms).
constexpr float ROUT[N]={0,0,0,0};
// Optional per-channel two-point correction (raw volts -> corrected volts).
constexpr float ADC_GAIN[N]={1,1,1,1};
constexpr float ADC_OFFSET[N]={0,0,0,0};
constexpr float KM_PER_TOWER=2.0f;
constexpr float NO_SHORT_V=0.100f;
// ESP32 classic ADC at 11 dB can report a nonzero floor near 0 V.
 // Reject cross readings >= 200 mV; the weakest nominal bolted short is ~366 mV.
constexpr float CAL_MAX_V=0.200f;
constexpr float CAL_STABILITY_V=0.040f;
constexpr float MAX_ERROR_V=0.060f;
constexpr float MIN_MARGIN_V=0.015f;
constexpr float NORMAL_MIN_DIAG=2.10f;  // allow clipping near 3.3V
constexpr float FAULT_MIN_DIAG=0.80f;
constexpr float DIAG_TOL_V=0.25f;
// Increment this tag if changing ADC calibration or wiring, to invalidate stored baseline.
constexpr uint32_t CAL_VERSION=0x02000102;
}
