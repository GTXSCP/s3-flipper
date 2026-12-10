#include "usb_tools.h"
#include "config.h"
#include "logutil.h"

#include <LittleFS.h>
#include <USB.h>
#include <USBHIDKeyboard.h>

namespace {

USBHIDKeyboard g_kbd;
bool g_inited = false;
volatile bool g_run = false;
TaskHandle_t g_task = nullptr;
uint16_t g_lines = 0;
String g_current;
String g_scriptBody;

// DuckyScript 常用键名 -> HID 键值
struct KeyMap { const char* name; uint8_t value; };
const KeyMap KEYMAP[] = {
  {"ENTER",     KEY_RETURN},
  {"RETURN",    KEY_RETURN},
  {"TAB",       KEY_TAB},
  {"ESC",       KEY_ESC},
  {"ESCAPE",    KEY_ESC},
  {"SPACE",     ' '},
  {"BACKSPACE", KEY_BACKSPACE},
  {"DELETE",    KEY_DELETE},
  {"INSERT",    KEY_INSERT},
  {"HOME",      KEY_HOME},
  {"END",       KEY_END},
  {"PAGEUP",    KEY_PAGE_UP},
  {"PAGEDOWN",  KEY_PAGE_DOWN},
  {"UP",        KEY_UP_ARROW},
  {"DOWN",      KEY_DOWN_ARROW},
  {"LEFT",      KEY_LEFT_ARROW},
  {"RIGHT",     KEY_RIGHT_ARROW},
  {"CAPSLOCK",  KEY_CAPS_LOCK},
  {"F1",  KEY_F1},  {"F2",  KEY_F2},  {"F3",  KEY_F3},  {"F4",  KEY_F4},
  {"F5",  KEY_F5},  {"F6",  KEY_F6},  {"F7",  KEY_F7},  {"F8",  KEY_F8},
  {"F9",  KEY_F9},  {"F10", KEY_F10}, {"F11", KEY_F11}, {"F12", KEY_F12},
};
const int KEYMAP_N = sizeof(KEYMAP) / sizeof(KEYMAP[0]);

uint8_t lookupKey(const String& name) {
  for (int i = 0; i < KEYMAP_N; i++) {
    if (name.equalsIgnoreCase(KEYMAP[i].name)) return KEYMAP[i].value;
  }
  if (name.length() == 1) return (uint8_t)name[0];
  return 0;
}

// 一行 DuckyScript
void runLine(const String& raw) {
  String line = raw;
  line.trim();
  if (line.length() == 0 || line.startsWith("REM") || line.startsWith("//")) return;

  int sp = line.indexOf(' ');
  String cmd = (sp < 0) ? line : line.substring(0, sp);
  String arg = (sp < 0) ? String("") : line.substring(sp + 1);
  cmd.toUpperCase();

  if (cmd == "DELAY") {
    uint32_t ms = (uint32_t)arg.toInt();
    if (ms > 60000) ms = 60000;
    vTaskDelay(pdMS_TO_TICKS(ms ? ms : 100));
    return;
  }
  if (cmd == "STRING" || cmd == "TEXT") {
    g_kbd.print(arg);
    return;
  }
  if (cmd == "STRINGLN") {
    g_kbd.println(arg);
    return;
  }

  // 修饰键组合：CTRL / ALT / SHIFT / GUI / WIN / SUPER
  uint8_t mod = 0;
  String rest = line;
  bool hasMod = false;
  while (true) {
    int s2 = rest.indexOf(' ');
    String head = (s2 < 0) ? rest : rest.substring(0, s2);
    head.toUpperCase();
    uint8_t m = 0;
    if (head == "CTRL" || head == "CONTROL") m = KEY_LEFT_CTRL;
    else if (head == "ALT") m = KEY_LEFT_ALT;
    else if (head == "SHIFT") m = KEY_LEFT_SHIFT;
    else if (head == "GUI" || head == "WIN" || head == "SUPER" || head == "CMD") m = KEY_LEFT_GUI;
    if (!m) break;
    mod |= m;
    hasMod = true;
    rest = (s2 < 0) ? String("") : rest.substring(s2 + 1);
    rest.trim();
    if (rest.length() == 0) break;
  }

  if (hasMod) {
    uint8_t k = lookupKey(rest);
    if (!k && rest.length()) k = (uint8_t)rest[0];
    if (!k) return;
    g_kbd.press(mod);
    g_kbd.press(k);
    delay(20);
    g_kbd.releaseAll();
    return;
  }

  uint8_t k = lookupKey(line);
  if (k) {
    g_kbd.press(k);
    delay(10);
    g_kbd.releaseAll();
  }
}

void scriptTask(void*) {
  g_lines = 0;
  int start = 0;
  while (g_run && start <= (int)g_scriptBody.length()) {
    int nl = g_scriptBody.indexOf('\n', start);
    String line = (nl < 0) ? g_scriptBody.substring(start)
                           : g_scriptBody.substring(start, nl);
    start = (nl < 0) ? (int)g_scriptBody.length() + 1 : nl + 1;
    if (line.endsWith("\r")) line.remove(line.length() - 1);

    runLine(line);
    g_lines++;
    vTaskDelay(pdMS_TO_TICKS(15));      // 给系统反应时间，太快会被丢键
  }
  g_kbd.releaseAll();
  g_run = false;
  g_task = nullptr;
  logAdd("BadUSB 脚本结束: " + g_current + " / " + String(g_lines) + " 行");
  vTaskDelete(NULL);
}

}  // namespace

namespace UsbTools {

void begin() {
  // 不在这里 g_kbd.begin()：插上 USB 就变键盘会打断用户，改成跑脚本时再起
  g_inited = false;
}

bool ready() { return true; }

void listJson(String& out) {
  out = "[";
  File dir = LittleFS.open("/badusb");
  if (dir && dir.isDirectory()) {
    File f = dir.openNextFile();
    bool first = true;
    while (f) {
      if (!f.isDirectory()) {
        if (!first) out += ",";
        first = false;
        out += "{\"n\":\"" + jsonEscape(String(f.name())) + "\",\"sz\":" + String((uint32_t)f.size()) + "}";
      }
      f = dir.openNextFile();
    }
  }
  out += "]";
}

bool save(const String& name, const String& body) {
  String safe = name;
  safe.replace("/", "_");
  safe.replace("..", "_");
  if (!safe.length()) return false;
  if (!safe.endsWith(".duck")) safe += ".duck";
  if (!LittleFS.exists("/badusb")) LittleFS.mkdir("/badusb");
  File f = LittleFS.open("/badusb/" + safe, "w");
  if (!f) return false;
  f.print(body);
  f.close();
  logAdd("BadUSB 保存脚本: " + safe + " (" + String(body.length()) + " B)");
  return true;
}

bool run(const String& name) {
  if (g_run) return false;

  String safe = name;
  safe.replace("/", "_");
  if (!safe.endsWith(".duck")) safe += ".duck";
  File f = LittleFS.open("/badusb/" + safe, "r");
  if (!f) { logAdd("BadUSB 找不到脚本: " + safe); return false; }
  g_scriptBody = f.readString();
  f.close();
  if (!g_scriptBody.length()) return false;

  if (!g_inited) {
    g_kbd.begin();
    g_inited = true;
    delay(300);                 // 让主机枚举完 HID
  }

  g_current = safe;
  g_lines = 0;
  g_run = true;
  BaseType_t r = xTaskCreatePinnedToCore(scriptTask, "badusb", 6144, nullptr, 3, &g_task, 1);
  if (r != pdPASS) { g_run = false; return false; }
  logAdd("BadUSB 开始: " + safe);
  return true;
}

void stop() {
  g_run = false;
  uint32_t t0 = millis();
  while (g_task && millis() - t0 < 1000) delay(5);
  g_kbd.releaseAll();
}

bool running() { return g_run; }
uint16_t linesDone() { return g_lines; }
String currentScript() { return g_current; }

}  // namespace UsbTools
