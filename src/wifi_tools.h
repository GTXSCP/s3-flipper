#pragma once
#include <Arduino.h>
#include <vector>

struct ApInfo {
  String  ssid;
  String  bssid;
  int32_t rssi;
  uint8_t channel;
  uint8_t enc;
};

namespace WifiTools {

void begin(const char* ssid, const char* pass, uint8_t channel);
void loop();

// ---------- 扫描 ----------
void scanStart();
int  scanState();                       // 0 空闲 / 1 进行中 / 2 完成 / 3 失败
const std::vector<ApInfo>& scanResults();

// ---------- Deauth（解除认证洪水） ----------
bool deauthStart(const String& bssid, uint8_t channel, const String& targetMac,
                 uint32_t count, uint16_t delayMs);
void deauthStop();
bool deauthRunning();
uint32_t deauthSent();

// ---------- Beacon Flood（伪造热点洪水） ----------
bool beaconStart(const std::vector<String>& ssids, uint16_t delayMs);
void beaconStop();
bool beaconRunning();
uint32_t beaconSent();

// ---------- 抓包（EAPOL / 4-way handshake -> pcap） ----------
bool sniffStart(uint8_t channel);
void sniffStop();
bool sniffRunning();
uint32_t sniffPackets();
uint32_t sniffEapol();
String   sniffFile();

}  // namespace WifiTools
