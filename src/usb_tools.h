#pragma once
#include <Arduino.h>

// BadUSB：把开发板当 USB 键盘，跑 DuckyScript 子集
// 前提：板子要有原生 USB（ESP32-S3 的 USB-OTG 口），走 CH343 那个口不行。
namespace UsbTools {

void begin();
bool ready();                       // 键盘对象是否初始化成功
void listJson(String& out);         // /badusb/*.duck 列表
bool save(const String& name, const String& body);
bool run(const String& name);
void stop();
bool running();
uint16_t linesDone();
String currentScript();

}  // namespace UsbTools
