# S3-Flipper — ESP32-S3 的 Wi-Fi / BLE 工具箱

一块 ESP32-S3 开发板，上电后开热点，手机连上就得到一个类似 Flipper Zero 的操作台：
Wi-Fi 扫描、Deauth 洪水、Beacon 洪泛、握手嗅探（导出 pcap）、钓鱼门户，
以及 BLE 扫描、设备追踪器识别、Apple / Samsung / Google / Windows 弹窗广播洪水、自定义广播名。

全部功能都在网页里点，不需要装 App；纯 Arduino 框架，不依赖任何第三方库。

---

## 1. 硬件与烧录

**硬件**：任意 ESP32-S3 模组（N8R2 / N16R8 都行，建议 ≥ 8MB Flash）。
只需要板载 USB，不用接线。

**PlatformIO（推荐）**

```bash
cd esp32s3-flipper
pio run -t upload          # 烧固件
pio run -t uploadfs        # 可选：上传自定义门户页 data/portal/index.html
pio device monitor         # 串口看日志
```

**Arduino IDE**

1. 开发板管理器装 `esp32` 3.x；
2. 打开 `src/main.cpp`（把 `src/` 下所有文件放到同一个 sketch 目录）；
3. 开发板选 `ESP32S3 Dev Module`；
4. Flash Size = 8MB，Partition Scheme = `8M with spiffs (3MB APP/1.5MB SPIFFS)`；
   `LittleFS.begin()` 挂载的分区标签是 `spiffs`，选错分区会提示挂载失败（此时抓包/凭据落盘不可用，其它功能照常）；
5. PSRAM 有就开，没有就关；上传。

**如果编译报 `default_8MB.csv` 找不到**：把 `platformio.ini` 里改成 `board_build.partitions = default.csv`，
并把 `board_build.flash_size` 改成 `4MB`。

### 1.1 直接拿「一个文件烧进去」的镜像

`bin` 必须由 xtensa 工具链编出来，所以给你两条一键路径，选一条即可：

**路线 A：本机一条命令（Windows PowerShell）**

```powershell
cd esp32s3-flipper
.\tools\build.ps1 -Upload -Port COM5
```

`build.ps1` 会：没有 PlatformIO 就 `pip install platformio` → 编译 → 打包 LittleFS → 调
`merge_bins.ps1` 拼镜像 → 直接调 `flash.ps1` 烧进去。产物在 `release/`：

| 文件 | 说明 | 烧录地址 |
|---|---|---|
| `S3-Flipper-full.bin` | 引导 + 分区表 + 固件 + 文件系统，**整片一次写完** | `0x0` |
| `S3-Flipper-app.bin` | 只有引导/分区/固件，不含门户页资源 | `0x0` |
| `SHA256SUMS.txt` | 校验和 | — |

只想编译不烧：`.\tools\build.ps1`；指定口/波特率：`.\tools\flash.ps1 -Port COM5 -Baud 460800`；
烧之前先全擦：`.\tools\flash.ps1 -Erase`。

> 如果提示「在此系统上禁止运行脚本」，用
> `powershell -ExecutionPolicy Bypass -File .\tools\build.ps1 -Upload -Port COM5` 跑一次，
> 或者先 `Set-ExecutionPolicy -Scope CurrentUser RemoteSigned`。

**路线 B：云端编译，直接下载 bin（本机零工具链）**

1. GitHub 网页新建一个空仓库（**不要**勾选 README / .gitignore）；
2. 本地一条命令推上去（`tools/publish.ps1` 会做 init + commit + push）：

```powershell
cd esp32s3-flipper
.\tools\publish.ps1 -Repo https://github.com/你的用户名/s3-flipper.git
```

   手敲等价命令：

```bash
git init -b main
git add -A
git commit -m "S3-Flipper 1.2.0"
git remote add origin https://github.com/你的用户名/s3-flipper.git
git push -u origin main
```

3. 打开 `https://github.com/你的用户名/s3-flipper/actions`，`build-firmware` 会自动跑
   （首次约 4~6 分钟，之后有缓存 1~2 分钟）；
4. 点进那次运行 → 页面底部 **Artifacts** → 下载 `S3-Flipper-firmware.zip`；
5. 解压得到：

```
S3-Flipper-1.2.0-full.bin    ← 引导+分区表+固件+文件系统，烧 0x0
S3-Flipper-1.2.0-app.bin     ← 不含门户页资源，也烧 0x0
SHA256SUMS.txt
FLASH.txt                    ← 里面就写着烧录命令
```

6. 烧：

```bash
esptool.py --chip esp32s3 -p COM5 -b 921600 write_flash -z 0x0 S3-Flipper-1.2.0-full.bin
```

补充说明：

- 工作流对两种目录结构都成立：仓库根目录直接是工程，或者根目录下放 `esp32s3-flipper/`；
- 手动重跑：Actions 页右上 **Run workflow**，可以填 `flash_size`（4MB / 8MB / 16MB）；
- 4MB 板子：把 `platformio.ini` 里 `board_build.flash_size` 改 `4MB`、
  `board_build.partitions` 改 `default.csv`，再改这个工作流里的 `flash_size`；
- 没有装 git 的话：仓库页 `Add file → Create new file`，文件名填
  `.github/workflows/build.yml`，把本仓库同名文件内容粘进去提交，
  其余文件用 `Add file → Upload files` 拖进去（**注意**：网页拖拽常常会漏掉 `.github` 这种点开头的目录，所以这一个文件建议手建）。

**手动 esptool（不想用脚本时）**

```bash
esptool.py --chip esp32s3 -p COM5 -b 921600 write_flash -z 0x0 S3-Flipper-full.bin
```

拆开烧（用 PlatformIO 的原始产物）就是这四行：

```bash
esptool.py --chip esp32s3 -p COM5 -b 921600 write_flash -z \
  0x0     .pio/build/esp32-s3-devkitc-1/bootloader.bin \
  0x8000  .pio/build/esp32-s3-devkitc-1/partitions.bin \
  0xe000  .pio/build/esp32-s3-devkitc-1/boot_app0.bin \
  0x10000 .pio/build/esp32-s3-devkitc-1/firmware.bin
# 门户自定义页可选：spiffs 偏移见 .pio/build/<env>/partitions.csv（default_8MB 是 0x610000）
esptool.py --chip esp32s3 -p COM5 -b 921600 write_flash 0x610000 .pio/build/esp32-s3-devkitc-1/littlefs.bin
```

**Arduino IDE 导出二进制**：`项目 → 导出已编译的二进制文件`，
得到 `*.ino.bootloader.bin` / `*.ino.partitions.bin` / `*.ino.bin`，按下表烧：

```bash
esptool.py --chip esp32s3 -p COM5 -b 921600 write_flash -z \
  0x0 *.ino.bootloader.bin 0x8000 *.ino.partitions.bin 0x10000 *.ino.bin
```

---

## 2. 使用流程

1. 上电，串口会打印 `AP: S3-Flipper  PASS: flipper1234`；
2. 手机连热点 `S3-Flipper`（密码 `flipper1234`）；
3. 浏览器打开 <http://192.168.4.1>；
4. 底部五个页签：概览 / Wi-Fi / 蓝牙 / 门户 / 终端。

改热点名和密码：改 `src/config.h` 里的 `AP_SSID` / `AP_PASS`（密码至少 8 位）。

---

## 3. 功能清单

### Wi-Fi

| 功能 | 说明 |
|---|---|
| 周边热点扫描 | 异步扫描，列出 SSID / BSSID / RSSI / 信道 / 是否加密 |
| Deauth 解除认证 | 广播或定向（填目标客户端 MAC），可限帧数，可跨信道 |
| Beacon 洪泛 | 一行一个 SSID，自动生成伪 BSSID 循环发送，刷爆周边设备列表 |
| 握手嗅探 | 锁定信道抓 802.11 帧，检测 EAPOL（0x888E）并落盘成 pcap |
| pcap 导出 | 网页里直接下载，Wireshark 打开即可（LINKTYPE 127 = radiotap） |

抓包流程建议：先扫描 → 找到目标 AP 的信道 → 对该 AP 点「抓包」→ 再回 Deauth 页对同一 BSSID 发几帧
→ 目标设备重连时就会产生 4 次握手 → 停止抓包 → 下载 pcap → 本地用 aircrack-ng / hashcat 跑字典。

### BLE（Bluedroid 原生 GAP）

| 功能 | 说明 |
|---|---|
| 设备扫描 | 主动扫描，解析广播里的名称，列表实时刷新 |
| 追踪器识别 | 命中 Apple Continuity `4C 00 12` 的设备打 `tracker` 标（AirTag 一类） |
| 广播洪水 | Apple / **Windows** / **小米** / Samsung / Google Fast Pair / 全部轮播 |
| **强连发档** | 每包换 BLE 随机 MAC + 轮换模板，`apple-hard` / `win-hard` / `mi-hard` |
| **学包** | 扫描列表每行一个「学」按钮：把真实设备的原始广播存成模板并立刻连发 |
| 自定义广播 | 任意设备名（比如 `AirPods Pro`）持续广播 |

#### Apple 强连发是怎么做到「一条接一条」的

iOS 弹窗的原始判定是 `(广播地址, 广播内容)`：同一个地址发同样字节，系统去重后就不再弹。
所以三件事一起做：

1. **每包换 MAC**：`esp_ble_gap_set_rand_addr()` 生成静态随机地址（最高两位置 `11`），
   `adv_params.own_addr_type = BLE_ADDR_TYPE_RANDOM`。每换一次，iOS 就当成一台全新设备。
2. **换型号**：12 个模板轮换（AirPods / Pro / Max / Gen3 / Beats Solo / Studio / X / Flex /
   Powerbeats / Buds / AppleTV 配对 / 通用弹窗），不同的 model 三字节 = 不同的产品名，弹窗内容也跟着变。
3. **尾部随机化**：耳机类模板最后 15 字节本来就是随机域，真机每次都不一样；
   固定 `0x12` 会被去重，所以每包用 `esp_random()` 重填。

发送链路是全事件驱动的状态机：

```
stop advertising ──(ADV_STOP_COMPLETE)──> set_rand_addr + config_adv_data_raw
      ──(ADV_DATA_RAW_SET_COMPLETE)──> start advertising
      ──(ADV_START_COMPLETE)──> 空闲，等下一次节拍
```

发送间隔 = `delay` + 0~50% 抖动（默认 20ms 起、下限 15ms），广播间隔压到协议下限 20ms。
实测节奏约 25~35 包/秒，界面上直接显示 `包/秒`。低于 15ms 没有意义——
控制器一个广播事件都发不完，手机反而收不到。

> 已知衰减：iOS 17.2+ 对高频邻近广播做了系统级限流（每类设备几秒一次），
> 强连发的提升是「更密、更多型号、更容易在限流窗口内抢到一次」，不是无限弹。
> 想要更高命中，把间隔放到 40~60ms 反而常常更稳。

#### Windows 强制弹窗（Swift Pair）

Windows 的"新设备"通知来自 Swift Pair 广播：

```
02 01 06                      Flags
0c 09 "Surface Pen"           完整本地名（通知里显示的文字）
0c ff 06 00 03 <addr 6B> 00 00  厂商数据：Microsoft(0x0006) + Beacon 0x03 + 设备地址
```

- 名称 AD 决定通知标题，厂商数据里的 **6 字节地址**决定 Windows 是否当成新设备；
- 三个模板（`Surface Pen` / `Surface Buds` / `Arc Mouse`）的地址分别写在偏移 21 / 22 / 19，
  代码每包用 `esp_random()` 重填这 6 字节 —— 这就是"强制重弹"的核心；
- `win-hard` 档额外每包换一次 BLE 随机地址，双管齐下。

#### 小米强制弹窗（MiBeacon 0xFE95）

小米手机（MIUI / HyperOS）的"发现附近设备"来自 MiBeacon 服务数据：

```
02 01 06                          Flags
0f 16 95 fe                       Service Data 16-bit, UUID 0xFE95
50 20                            帧控制（带 MAC、未加密）
<pid lo> <pid hi>                产品 ID
<counter>                        帧计数器
<mac 6B>                         设备 MAC
64                               capability
```

- 产品 ID 决定"这是一台什么设备"，预置三组参考值：Buds / Band / Speaker；
- 每包重填 MAC、自增帧计数器，MIUI 才不会把它当重复帧吞掉；
- 型号对不上时（小米 SKU 太多了），用下面的「学包」最省事。

#### 学包：用真实广播当模板

蓝牙页扫描到设备后，点那一行的 **学**：

1. 固件把该设备最近一次的**原始广播字节**整段复制成模板；
2. 用 `*-hard` 同样的节奏连发（每包换 BLE 地址，包内一个字节都不改）；
3. 想复现任何品牌设备的弹窗，只要手边有一台真机，扫一次、点一下就行。

> 这也是最靠谱的路径：厂商弹窗判定用的 product id / model 字段经常改版，
> 与其猜字节，不如直接录。

#### 常用接口

```
/api/ble/spam/start?set=apple-hard&delay=20    Apple 强连发
/api/ble/spam/start?set=win-hard&delay=25      Windows 强制弹窗
/api/ble/spam/start?set=mi-hard&delay=25       小米强制弹窗
/api/ble/spam/learn?i=3&delay=25               把扫描列表第 4 台设备的广播拿来连发
/api/ble/spam/stop
```

### 门户（Evil Twin）

- 把热点改名成目标 Wi-Fi 名（开放网络），目标设备连上后所有 HTTP 请求被 DNS 劫持到认证页；
- 页面把 Wi-Fi 密码 / 手机号提交到 `/login`，记录写入 LittleFS 的 `/creds.txt`，网页实时显示；
- 想换页面样式：改 `data/portal/index.html`（`%SSID%` 会被替换成当前热点名），`pio run -t uploadfs` 生效；
- 自己的控制台靠 Cookie 保住；万一被顶掉，访问 `http://192.168.4.1/?k=flipper1234` 直接夺回。

---

## 4. 代码结构

```
src/
├── main.cpp        HTTP 路由、门户分流、文件下载、启动流程
├── wifi_tools.cpp  扫描 / Deauth / Beacon / 混杂抓包 + pcap 封装
├── ble_tools.cpp   Bluedroid GAP：扫描解析、广播模板、发送状态机
├── portal.cpp      DNS 劫持、认证页、凭据存储
├── ui.h            单页 Web UI（HTML/CSS/JS 全部内嵌 PROGMEM）
├── logutil.cpp     环形日志 + JSON 转义
├── usb_tools.cpp   BadUSB：DuckyScript 子集 + USB HID 键盘
├── ir_tools.cpp    红外：38kHz 载波 + NEC 发送
└── config.h        热点、上限、日志长度等常量

tools/
├── build.ps1       一键：装 PlatformIO → 编译 → 打包 FS → 合并 → (可选)烧录
├── merge_bins.ps1  纯 PowerShell 合并器：0xFF 填充 + SHA256
└── flash.ps1       一键烧录（自动找 esptool，支持 -Erase / -DryRun）

.github/workflows/build.yml   云端编译，产出可直接下载的 bin
```

### 关键实现点

**Deauth 帧**：26 字节管理帧，`0xC0 0x00` + Duration + DA(6) + SA(6) + BSSID(6) + Seq + Reason，
用 `esp_wifi_80211_tx(WIFI_IF_AP, ...)` 直接注入。注入前必须 `esp_wifi_set_channel()` 切到目标信道。

**Beacon 帧**：`0x80 0x00` + 时间戳 + 100TU 间隔 + capability(ESS) + SSID IE + 速率 IE + DS 参数 IE，
每个 SSID 由哈希生成固定伪 BSSID（首字节 `0x02` 保证是本地管理地址）。

**混杂回调里不做 IO**：回调只把帧 memcpy 进 24 槽环形缓冲（每槽 240 字节），
主循环 `drainPcap()` 再写文件，SNAP 头 + 12 字节 radiotap（含信道）逐包封好，导出即是标准 pcap。

**BLE 广播状态机**：`stop advertising → config_adv_data_raw → (事件回调) start advertising`，
间隔可配（默认 40ms）。模板第一字节是 AD 长度，代码在 `begin()` 里自动修正，
想换型号直接把 payload 数组整段替换，只要 ≤31 字节。

---

## 5. 限制与调优

- **单射频**：S3 只有一个 2.4G 射频，AP 和 BLE / 抓包共用。切信道或高频广播时，
  手机页面会短暂卡顿甚至掉线，属正常现象；页面 1.5s 自动重连轮询。
- **AP 信道耦合**：Deauth / 抓包会把 AP 一起切到目标信道，手机也会跟着换频。
  想稳定操作就少用跨信道，或者把 `AP_CHANNEL` 设成目标信道。
- **混杂模式常开**：为了 Deauth 注入和嗅探，启动时就开了 promiscuous；吞吐会降，但 JSON 接口够用。
- **抓包上限**：`PCAP_MAX_BYTES`（默认 2MB）到顶自动停止，防止写满 LittleFS。
- **内存**：Bluedroid + AP + 网页同时跑，空闲堆大约 100KB 上下；如果开 OTA 或加大缓冲要注意。
- **PMF / WPA3**：目标开了 802.11w（管理帧保护）时，解除认证帧会被直接丢弃，这是协议层的事；
  对 WPA2 / 开放网络以及大部分 IoT 设备依然有效。
- **BLE 弹窗**：iOS 17.2+ 和 Android 15 对连续的海量广播做了抑制（限流），单个 payload 连发效果会衰减，
  用「全部轮播」并换间隔更容易命中。
- **Windows Swift Pair**：系统设置里 `蓝牙和其它设备 → 显示使用 Swift Pair 的通知` 必须是开的，
  专注助手/勿扰会直接把通知吞掉；另外通知只在**广播包里的设备地址**变化时重弹，所以别关掉地址随机化。
- **小米弹窗**：MIUI/HyperOS 的"发现附近设备"由产品 ID 决定，小米 SKU 太多，预置的 3 组 ID 不一定命中你的机型；
  命中不了就用扫描 + 学包，把真机的 MiBeacon 原包录下来再连发。

---

## 6. 继续扩展的方向

1. **BLE HID / BadUSB**：用 `esp_bt_hid_device_*`（IDF 的 BLE HID Device API）注册键盘报告，
   解析 DuckyScript 逐条发送，就能做蓝牙版 BadUSB；和现在的 GAP 扫描互斥，需要做成模式切换。
2. **SD 卡**：把 `LittleFS` 换成 `SD`，抓包文件不再受 flash 限制。
3. **PMKID 采集 / 自动上传**：抓到的 pcap 直接 POST 到自建 hashcat 队列服务。
4. **Wardriving**：GPS 模块 + 定时扫描，把结果写 CSV。
5. **蓝牙遥控器**：给手机界面加 WebSocket，多台设备联动。

---

## 7. 自检清单（第一次跑不通时按顺序看）

1. 串口有没有打印 `AP: S3-Flipper`？没有 → 供电 / 波特率 / 分区表；
2. 手机连上热点后能不能打开 `192.168.4.1`？不能 → 看 `clients` 数是否 ≥1；
3. 扫描列表空 → 多半是 promiscuous 与扫描抢占，重试一次；
4. Deauth 无效果 → 确认 BSSID 和信道对得上（信道错了帧发不出去）；
5. 抓包文件 0 字节 → LittleFS 没挂载成功，按第 1 节检查分区表；
6. BLE 扫描无结果 → 确认没在跑广播洪水（两者互斥，代码会自动停前者）；
7. Windows 不弹 → 先看系统 Swift Pair 开关和勿扰；再不弹就换 `win-hard`、把间隔降到 20ms；
8. 小米不弹 → 型号 ID 没对上，用扫描 + 学包录真机广播；
9. 弹一两条就停 → 说明系统在限流，把间隔调回 40~60ms，或改用「全部轮播」换型号。

---

## 8. 安卓 App：不依赖开发板

`android-ble-spam/` 是一个**纯手机端**的广播器，用系统 `BluetoothLeAdvertiser` 直接发同样的广播包，
不需要 ESP32、不需要任何外设。零第三方依赖（不用 AndroidX / Compose），APK 约 20KB。

### 拿 APK（不用装 Android Studio）

推仓库后进 **Actions → build-apk**，跑完在 Artifacts 里下载 `BLE-Popup-apk`，
手机允许「安装未知来源应用」后直接装。

本机想编也行：Android Studio 打开 `android-ble-spam/` 直接 Run，
或者命令行 `gradle -p android-ble-spam assembleDebug`。

### 用法

1. 打开 App，授权「附近的设备」（Android 12+ 需要 `BLUETOOTH_ADVERTISE`）
2. 先开手机蓝牙
3. 六个按钮选一个：
   - `⚡ 耳机(可连接)` — ADV_IND，弹带「连接」的配对框
   - `🎧 耳机(纯广播)` — NONCONN_IND
   - `📺 电视/动作` — Apple NearbyAction
   - `🪟 Windows` / `🤖 Fast Pair` / `📱 Samsung`
4. 页面下方实时显示「已发 N 包 · X 包/秒」，再点一次同一个按钮即停止

### 和 ESP32 版的差别（重要）

| | ESP32 版 | 手机版 |
|---|---|---|
| 换 MAC | 每包换随机地址 | **做不到**，用的是手机自己的地址（除非 root） |
| 广播内容 | 全套 | 同一套字节，一致 |
| 便携性 | 要带板子 | 只要手机 |

因为换不了 MAC，iOS 会把「同一地址 + 同一内容」去重得更狠，**手机版的命中率天然低于板子版**。
补偿办法：多按几种模式轮着来（内容变化同样能绕开部分去重），并把手机放在离目标 1~2 米的位置。

### 已知限制

- 部分机型（尤其某些国产 ROM）在系统层面对 BLE 广播做了限流，表现为「包/秒」忽高忽低；
- 息屏会被系统掐掉广播，App 已加 `KEEP_SCREEN_ON`，测试时保持前台；
- 广播是「发出去就不管」，收不收得到取决于对方手机的扫描窗口，不做回执。

---

## 9. 外设扩展：BadUSB 与红外（1.4.0）

网页多了第 6 个页签「外设」。

### BadUSB（USB 键盘注入）

把板子当 USB 键盘，跑 DuckyScript 子集。脚本存在 LittleFS 的 `/badusb/*.duck`，网页上可以直接写、存、跑。

支持的指令：

| 指令 | 说明 |
|---|---|
| `STRING 文本` | 逐字打出来 |
| `STRINGLN 文本` | 打出来并回车 |
| `DELAY 毫秒` | 等待 |
| `ENTER` `TAB` `ESC` `SPACE` `BACKSPACE` `DELETE` `HOME` `END` `PAGEUP` `PAGEDOWN` `UP` `DOWN` `LEFT` `RIGHT` `F1`~`F12` | 单个按键 |
| `GUI r` `CTRL c` `ALT F4` `SHIFT TAB` | 修饰键组合（GUI/WIN/SUPER 等价） |
| `REM ...` / `// ...` | 注释 |

API：`/api/badusb/list`、`/api/badusb/save`（POST name+body）、`/api/badusb/run?name=`、`/api/badusb/stop`。

> **前提**：必须插板子的**原生 USB 口**（ESP32-S3 的 USB-OTG）。走 CH343 那个串口口不行——
> 你手上这块板子检测到的是 `VID 0x1a86 / PID 0x55d3`（CH343），说明那个口只接了串口芯片，
> 得找板子上另一个丝印 `USB` / `OTG` 的 Type-C 口。

> 注入节奏默认每行 15ms，太快主机会丢键；`DELAY 800` 开头的等待是为了等目标机器识别完 HID。

### 红外发射（38kHz / NEC）

```
GPIO4 ──[100Ω]──►|── GND
                红外 LED
```

网页里给了几个示例码（三星/LG 电源、通用音量、静音、播放暂停），也可以自己填 addr / cmd。

API：`/api/ir/presets`、`/api/ir/preset?n=0`、`/api/ir/nec?addr=0x07&cmd=0x02&rep=2`。

NEC 码规律：`addr | ~addr | cmd | ~cmd`，低位先发。地址/命令填错就是不响应，网上查你设备的 NEC 码替换即可；
空调这类长码协议（格力/美的）不是标准 NEC，得先用接收头录原始波形再发——当前版本没做接收。

### 这些功能为什么做不了（不用试了）

| Flipper 功能 | 原因 |
|---|---|
| Sub-1GHz（433/315MHz） | ESP32-S3 没有 sub-GHz 射频，必须外挂 CC1101 |
| RFID 125kHz（EM4100 门禁卡） | 需要模拟前端 + 线圈 |
| NFC（Mifare） | 需要 PN532/RC522 模块，板子上没有 |
| iButton（1-Wire 钥匙） | 需要实体读头触点 |
| IR 接收/学习 | 需要 38kHz 接收头（VS1838B 之类） |