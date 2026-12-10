#pragma once
#include <Arduino.h>

// 红外发射：38kHz 载波 + NEC 协议
// 接线：GPIO(IR_TX_PIN) → 100Ω → 红外 LED 正极，LED 负极 → GND
namespace IrTools {

void begin();
void sendNec(uint8_t addr, uint8_t cmd, uint8_t repeat = 1);
void sendRaw(const uint16_t* marks, const uint16_t* spaces, uint16_t len);
int  presetCount();
const char* presetName(int i);
bool sendPreset(int i);

}  // namespace IrTools
