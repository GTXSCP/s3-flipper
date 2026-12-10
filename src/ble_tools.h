#pragma once
#include <Arduino.h>
#include "config.h"

struct BleDev {
  uint8_t  bda[6];
  char     mac[18];
  char     name[BLE_NAME_LEN];
  int8_t   rssi;
  uint8_t  addrType;
  bool     tracker;
  uint16_t seen;
  uint32_t lastMs;
  uint8_t  adv[31];      // 原始广播数据（供"学它"复用）
  uint8_t  advLen;
};

namespace BleTools {

void begin();
void loop();

// 扫描
void scanStart(uint32_t seconds);
void scanStop();
bool scanRunning();
int  deviceCount();
String devicesJson();

// 广播洪水
//   set: apple / windows / google / samsung / xiaomi / all
//   advMs = 每次广播挂多久（默认 90），gapMs = 两次之间空档（默认 15）
//   每包都会换一次 BLE 随机地址，绕开系统按 (地址,内容) 去重
void spamStart(const String& set, uint16_t advMs, uint16_t gapMs);
void spamStop();
bool spamRunning();
uint32_t spamSent();
uint16_t spamRate();          // 每秒实际发出包数

// 把扫描列表里第 idx 台设备的原始广播存成模板并开始连发
// （型号 ID 对不上时，先扫描真实设备，再"学它"最稳）
bool spamLearn(int idx, uint16_t advMs, uint16_t gapMs);

// 自定义广播（任意名称）
void advStart(const String& name);
void advStop();
bool advRunning();

}  // namespace BleTools
