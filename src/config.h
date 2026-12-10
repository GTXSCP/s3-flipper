#pragma once

// ================== 基本信息 ==================
#define FW_NAME     "S3-Flipper"
#define FW_VERSION  "1.4.0"

// 默认热点
#ifndef AP_SSID
#define AP_SSID "S3-Flipper"
#endif
#ifndef AP_PASS
#define AP_PASS "flipper1234"     // 必须 >= 8 位
#endif
#define AP_CHANNEL 1

// 抓包文件上限（字节），超过后自动停止，防止 LittleFS 写满
#define PCAP_MAX_BYTES (2 * 1024 * 1024)

// BLE
#define BLE_MAX_DEV    40
#define BLE_NAME_LEN   33

// 日志
#define LOG_MAX_LINE   48

// ================== 外设 ==================
// 红外发射：GPIO -> 100R -> 红外 LED 正极，负极 -> GND
#define IR_TX_PIN   4
#define IR_LEDC_CH  0
