#pragma once
#include <Arduino.h>
#include "config.h"

// 环形日志：串口 + 网页终端
void   logAdd(const String& line);
String logDump();

// JSON 字符串转义（防止 SSID / 设备名里的引号把 JSON 打坏）
String jsonEscape(const String& in);
