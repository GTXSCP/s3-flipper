#include "ir_tools.h"
#include "config.h"
#include "logutil.h"

namespace {

bool g_ready = false;

// ---- NEC 时序（微秒）----
const uint16_t NEC_HDR_MARK  = 9000;
const uint16_t NEC_HDR_SPACE = 4500;
const uint16_t NEC_BIT_MARK  = 560;
const uint16_t NEC_ONE_SPACE = 1690;
const uint16_t NEC_ZERO_SPACE = 560;

inline void carrierOn()  { ledcWrite(IR_LEDC_CH, 128); }   // 8bit 分辨率下 128 ≈ 50% 占空
inline void carrierOff() { ledcWrite(IR_LEDC_CH, 0); }

void mark(uint16_t us) {
  carrierOn();
  delayMicroseconds(us);
  carrierOff();
}

void space(uint16_t us) {
  delayMicroseconds(us);
}

void sendByte(uint8_t b) {
  for (uint8_t i = 0; i < 8; i++) {
    mark(NEC_BIT_MARK);
    space((b & 0x01) ? NEC_ONE_SPACE : NEC_ZERO_SPACE);
    b >>= 1;                     // NEC 低位先发
  }
}

// 预设码（NEC：addr / ~addr / cmd / ~cmd）——示例值，不同品牌不同，可用自定义码覆盖
struct Preset { const char* name; uint8_t addr; uint8_t cmd; };
const Preset PRESETS[] = {
  {"三星电视 电源",   0x07, 0x02},
  {"LG 电视 电源",    0x04, 0x08},
  {"通用 音量+",      0x00, 0x10},
  {"通用 音量-",      0x00, 0x11},
  {"通用 静音",       0x00, 0x0C},
  {"通用 播放/暂停",  0x00, 0x45},
};
const int PRESET_N = sizeof(PRESETS) / sizeof(PRESETS[0]);

}  // namespace

namespace IrTools {

void begin() {
  ledcSetup(IR_LEDC_CH, 38000, 8);       // 38kHz 载波，8 位分辨率
  ledcAttachPin(IR_TX_PIN, IR_LEDC_CH);
  ledcWrite(IR_LEDC_CH, 0);
  g_ready = true;
  logAdd("红外已就绪: GPIO" + String(IR_TX_PIN) + " / 38kHz NEC");
}

void sendNec(uint8_t addr, uint8_t cmd, uint8_t repeat) {
  if (!g_ready) begin();
  if (repeat == 0) repeat = 1;
  for (uint8_t r = 0; r < repeat; r++) {
    mark(NEC_HDR_MARK);
    space(NEC_HDR_SPACE);
    sendByte(addr);
    sendByte((uint8_t)~addr);
    sendByte(cmd);
    sendByte((uint8_t)~cmd);
    mark(NEC_BIT_MARK);              // 结束位
    if (r + 1 < repeat) space(40000);
  }
  logAdd("IR NEC 发送 addr=0x" + String(addr, HEX) + " cmd=0x" + String(cmd, HEX) +
         " x" + String(repeat));
}

void sendRaw(const uint16_t* marks, const uint16_t* spaces, uint16_t len) {
  if (!g_ready) begin();
  for (uint16_t i = 0; i < len; i++) {
    mark(marks[i]);
    if (i + 1 < len) space(spaces[i]);
  }
}

int presetCount() { return PRESET_N; }

const char* presetName(int i) {
  if (i < 0 || i >= PRESET_N) return "";
  return PRESETS[i].name;
}

bool sendPreset(int i) {
  if (i < 0 || i >= PRESET_N) return false;
  sendNec(PRESETS[i].addr, PRESETS[i].cmd, 2);
  return true;
}

}  // namespace IrTools
