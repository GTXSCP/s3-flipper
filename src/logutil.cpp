#include "logutil.h"

static String s_log[LOG_MAX_LINE];
static int    s_head = 0;
static int    s_count = 0;

static String stamp() {
  uint32_t ms = millis();
  uint32_t s = ms / 1000;
  char b[16];
  snprintf(b, sizeof(b), "%02u:%02u.%03u", (unsigned)(s / 60), (unsigned)(s % 60), (unsigned)(ms % 1000));
  return String(b);
}

void logAdd(const String& line) {
  s_log[s_head] = "[" + stamp() + "] " + line;
  s_head = (s_head + 1) % LOG_MAX_LINE;
  if (s_count < LOG_MAX_LINE) s_count++;
  Serial.println(s_log[(s_head + LOG_MAX_LINE - 1) % LOG_MAX_LINE]);
}

String logDump() {
  String out;
  out.reserve(s_count * 42 + 8);
  for (int i = 0; i < s_count; i++) {
    int idx = (s_head + LOG_MAX_LINE - s_count + i) % LOG_MAX_LINE;
    out += s_log[idx];
    out += '\n';
  }
  return out;
}

String jsonEscape(const String& in) {
  String out;
  out.reserve(in.length() + 8);
  for (size_t i = 0; i < in.length(); i++) {
    char c = in[i];
    switch (c) {
      case '"':  out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n";  break;
      case '\r': out += "\\r";  break;
      case '\t': out += "\\t";  break;
      default:
        if ((uint8_t)c < 0x20) {
          char b[7];
          snprintf(b, sizeof(b), "\\u%04x", (unsigned)(uint8_t)c);
          out += b;
        } else {
          out += c;
        }
    }
  }
  return out;
}
