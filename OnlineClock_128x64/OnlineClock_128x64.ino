/*
 * ============================================================================
 *  OnlineClock_128x64.ino   ——   ESP32-S3 在线时钟（128×64  P2.5 HUB75E）
 * ============================================================================
 *  目标硬件
 *    开发板 : 泰斯凯/智赞 ESP32-S3-N16R8（16MB Flash + 8MB OPI PSRAM）
 *    屏     : P2.5-12864-2121-32S-V3.4A，128×64 点，1/32 扫
 *             行驱 ICN2012 + 列驱 ICN2037（双锁存，无需 FM6126A 初始化）
 *
 *  Arduino IDE 设置（必须一致，否则黑屏/花屏）
 *    开发板       : ESP32S3 Dev Module
 *    Flash Size   : 16MB (128Mb)
 *    PSRAM        : OPI PSRAM          ← 选错会直接起不来
 *    Partition    : 16M Flash (3MB APP/9.9MB FATFS) 或 Huge APP 均可
 *    Upload Speed : 921600
 *    USB CDC On Boot : Disabled（否则串口只剩ROM那几行）
 *
 *  工作方式
 *    1. 开机直连 2.4G 路由器（STA），不开热点、不跑 DNS 门户、不跑 WebServer
 *    2. 连上后 SNTP 校时，之后靠 ESP32 内部 RTC 走时；掉线也不影响走时
 *    3. 每秒重画一整帧（双缓冲，前后缓冲内容始终一致）
 *    4. 校时成功后等 20 秒关掉射频，之后每 6 小时开一次重新校时（可关）
 *    5. 实体按键 GPIO14：短按循环 4 个表盘；长按 1 秒看 IP 页
 *
 *  已知必须遵守的三条（踩过的坑）
 *    · min_refresh_rate 不能填 0（库要用它算像素时钟，0 会算出异常时钟 → 黑屏/乱闪）
 *    · 双缓冲下每帧必须把整幅画面画进后备缓冲，不能"只画一次静态部分"
 *    · 亮度别低于 24：1/32 扫只有极短的点亮时间，低亮度=低占空比，肉眼会看到抖动
 * ============================================================================
 */

#include <WiFi.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <esp_system.h>
#include <LittleFS.h>

// 表盘序号（短按按键循环切换）
#define FACE_DIGITAL 0   // 七段数字钟
#define FACE_ANALOG  1   // 指针钟
#define FACE_STARS   2   // 星空彩点背景 + 中央时间
#define FACE_IMAGE   3   // LittleFS 图片背景 + 中央时间
#define FACE_COUNT   4

// ---------------------------- 用户参数 --------------------------------------
#define WIFI_SSID   "YOUR_WIFI_SSID"      // 2.4G 网络名，纯英文
#define WIFI_PASS   "YOUR_WIFI_PASSWORD"

// ---- 抗闪总开关（先只动这一个）----
// 1 = 校时成功后关掉 WiFi 射频，只留 RTC 走时；每隔 RF_RESYNC_HOURS 小时开一次重新校时
//     射频是"不定时闪一下"最常见的来源：每次收发都是一次几十毫安的电流尖峰 + DMA 抢总线
// 0 = 常连（旧行为）
#define RF_OFF_AFTER_SYNC 1
#define RF_RESYNC_HOURS   6
#define RF_UP_HOLD_MS     20000UL        // 射频起来后留 20 秒，够看完 IP 页 / 校时
#define RF_SYNC_TIMEOUT_MS 90000UL       // 90 秒还没校上就重连
// 8.5dBm 省电但穿透差；如果一直卡在 JOIN WIFI 连不上，把这里改成 0 用满功率
#define USE_LOW_TX_POWER  1

#define TZ_STRING   "CST-8"        // 北京时间（UTC+8）
#define PI_F        3.14159265f
#define BRIGHTNESS  32             // 24~48 之间最稳；越低越容易看出抖动
#define GHOST_SEG   0              // 1=点亮所有暗段（有"整块表"感，实拍偏重影）；0=只画亮段

#define PANEL_RES_X 128
#define PANEL_RES_Y 64
#define PANEL_CHAIN 1

#define USE_DOUBLE_BUFFER true

#define FRAME_MS    1000           // 正常走时时，每秒重画一整帧
#define SPLASH_MS   400            // 未校时提示页刷新间隔（放慢，减少整帧翻转次数）

// ---------------------------- 引脚（已实测可点亮） ---------------------------
#define R1_PIN  4
#define G1_PIN  5
#define B1_PIN  6
#define R2_PIN  7
#define G2_PIN  15
#define B2_PIN  16
#define A_PIN   17
#define B_PIN   18
#define C_PIN   8
#define D_PIN   9
#define E_PIN   10
#define CLK_PIN 11
#define LAT_PIN 12
#define OE_PIN  13

#define SCREEN_BUTTON_PIN 14

// ---------------------------- 显示对象 --------------------------------------
MatrixPanel_I2S_DMA *display = nullptr;

// ---------------------------- 复位诊断 --------------------------------------
// RTC_DATA_ATTR 变量在复位/看门狗后不清零，只有真正断电才归零。
// 屏上开机页的 B<RST> 和串口 [BOOT] 行都靠它判断到底是重启还是画面问题。
RTC_DATA_ATTR uint32_t bootCount = 0;
uint8_t  lastResetCode = 0;

static const char *resetReasonText(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "PWRON";
    case ESP_RST_EXT:       return "EXT";
    case ESP_RST_SW:        return "SW";
    case ESP_RST_PANIC:     return "PANIC";
    case ESP_RST_INT_WDT:   return "IWDG";
    case ESP_RST_TASK_WDT:  return "TWDG";
    case ESP_RST_WDT:       return "WDT";
    case ESP_RST_BROWNOUT:  return "BROWN";
    case ESP_RST_DEEPSLEEP: return "DSLP";
    default:                return "OTHER";
  }
}

// ---------------------------- 运行状态 --------------------------------------
bool  timeSynced    = false;
uint8_t displayMode = 0;              // 0=数字钟 1=指针钟 2=星空 3=图片背景

// 图片背景缓冲（bg.rgb565：128×64，RGB565，共 16384 字节）
uint16_t *bgImage       = nullptr;
bool      bgImageLoaded = false;
bool      bgFsChecked   = false;

unsigned long lastFrameMs     = 0;
unsigned long lastWifiCheckMs = 0;
unsigned long lastNtpRetryMs  = 0;

// 射频开关状态
unsigned long lastIpPollMs  = 0;
bool          radioOff      = false;
unsigned long radioUpSince  = 0;
unsigned long lastResyncMs  = 0;

int      lastDrawnSecond = -1;
int      lastDrawnMinute = -1;

// 联网后拿到的 IP，开机显示 5 秒；之后长按按键可再调出来
String        ipStr         = "";
unsigned long ipShowUntilMs = 0;
#define IP_SHOW_MS 5000UL

// 按键
bool          buttonLastReading = HIGH;
bool          buttonStableState = HIGH;
unsigned long buttonChangedMs   = 0;
unsigned long buttonPressMs     = 0;

// ---------------------------- 颜色 ------------------------------------------
static inline uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return display->color565(r, g, b);
}

// 右上角状态点：绿=联网在线  橙=在走时但离线  蓝=低干扰模式（射频已主动关闭）
uint16_t statusColor() {
  if (radioOff) return rgb(60, 120, 255);
  return (WiFi.status() == WL_CONNECTED) ? rgb(0, 220, 90) : rgb(230, 150, 30);
}

// ---------------------------- HUB75 初始化 ----------------------------------
void setupDisplay() {
  HUB75_I2S_CFG mxconfig(PANEL_RES_X, PANEL_RES_Y, PANEL_CHAIN);

  mxconfig.gpio.r1  = R1_PIN;
  mxconfig.gpio.g1  = G1_PIN;
  mxconfig.gpio.b1  = B1_PIN;
  mxconfig.gpio.r2  = R2_PIN;
  mxconfig.gpio.g2  = G2_PIN;
  mxconfig.gpio.b2  = B2_PIN;
  mxconfig.gpio.a   = A_PIN;
  mxconfig.gpio.b   = B_PIN;
  mxconfig.gpio.c   = C_PIN;
  mxconfig.gpio.d   = D_PIN;
  mxconfig.gpio.e   = E_PIN;
  mxconfig.gpio.lat = LAT_PIN;
  mxconfig.gpio.oe  = OE_PIN;
  mxconfig.gpio.clk = CLK_PIN;

  mxconfig.clkphase         = false;                 // 出现错位/鬼影再改 true
  mxconfig.i2sspeed         = HUB75_I2S_CFG::HZ_10M; // S3 + 128×64 的稳妥档
  mxconfig.min_refresh_rate = 60;                    // 绝对不能填 0
  mxconfig.double_buff      = USE_DOUBLE_BUFFER;
  mxconfig.latch_blanking   = 4;

  display = new MatrixPanel_I2S_DMA(mxconfig);
  if (!display->begin()) {
    Serial.println("[FATAL] HUB75 init failed");
    while (true) delay(500);
  }
  display->setBrightness8(BRIGHTNESS);

  // 两块缓冲都清黑，避免上电第一帧出现半屏残影
  display->clearScreen();
  if (USE_DOUBLE_BUFFER) display->flipDMABuffer();
  display->clearScreen();
  if (USE_DOUBLE_BUFFER) display->flipDMABuffer();
}

void commitFrame() {
  if (display && USE_DOUBLE_BUFFER) display->flipDMABuffer();
}

// ---------------------------- 7 段数字 ---------------------------------------
// bit0=a 1=b 2=c 3=d 4=e 5=f 6=g
static const uint8_t SEG_MAP[10] = {
  0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

void drawDigit(int x, int y, int w, int h, int t, int value, uint16_t onColor, uint16_t offColor) {
  int midY   = y + h / 2;
  int barW   = w - 2 * t;      // 横段长度
  int vLenUp = h / 2 - t;      // 上竖段长度
  int vLenDn = h / 2 - t;      // 下竖段长度

  // 七段几何：a=上, g=中, d=下, f=左上, b=右上, e=左下, c=右下
  int ax = x + t,      ay = y;
  int gx = x + t,      gy = midY - t / 2;
  int dx = x + t,      dy = y + h - t;
  int fx = x,          fy = y + t;
  int bx = x + w - t,  by = y + t;
  int ex = x,          ey = midY;
  int cx = x + w - t,  cy = midY;

  uint8_t mask = (value >= 0 && value <= 9) ? SEG_MAP[value] : 0x00;

  // 先画暗段（鬼影），让面板看起来是"整块表"，而不是浮在空中的几笔
  if (offColor != 0) {
    display->fillRect(ax, ay, barW, t, offColor);
    display->fillRect(gx, gy, barW, t, offColor);
    display->fillRect(dx, dy, barW, t, offColor);
    display->fillRect(fx, fy, t, vLenUp, offColor);
    display->fillRect(bx, by, t, vLenUp, offColor);
    display->fillRect(ex, ey, t, vLenDn, offColor);
    display->fillRect(cx, cy, t, vLenDn, offColor);
  }

  if (mask & 0x01) display->fillRect(ax, ay, barW, t, onColor);   // a
  if (mask & 0x02) display->fillRect(bx, by, t, vLenUp, onColor); // b
  if (mask & 0x04) display->fillRect(cx, cy, t, vLenDn, onColor); // c
  if (mask & 0x08) display->fillRect(dx, dy, barW, t, onColor);   // d
  if (mask & 0x10) display->fillRect(ex, ey, t, vLenDn, onColor); // e
  if (mask & 0x20) display->fillRect(fx, fy, t, vLenUp, onColor); // f
  if (mask & 0x40) display->fillRect(gx, gy, barW, t, onColor);   // g
}

// ---------------------------- 画面：数字钟 -----------------------------------
void drawDigitalClock(const struct tm &t) {
  const int w = 21, h = 40, th = 5, gap = 4, colonW = 9;
  const int totalW = w * 4 + colonW + gap * 4;
  const int x0 = (PANEL_RES_X - totalW) / 2;
  const int y0 = 4;

#if GHOST_SEG
  uint16_t off = rgb(0, 10, 13);          // 暗段（很强的电光屏上仍明显，可再压到 0,5,7）
#else
  uint16_t off = 0;                        // 关闭暗段，画面最干净
#endif
  uint16_t c1  = rgb(0, 210, 230);        // 时十位
  uint16_t c2  = rgb(0, 190, 235);
  uint16_t c3  = rgb(0, 165, 240);
  uint16_t c4  = rgb(0, 140, 245);        // 分个位

  int x = x0;
  drawDigit(x, y0, w, h, th, t.tm_hour / 10, c1, off); x += w + gap;
  drawDigit(x, y0, w, h, th, t.tm_hour % 10, c2, off); x += w + gap;

  // 冒号：偶秒亮，做秒心跳
  uint16_t colonColor = (t.tm_sec % 2 == 0) ? rgb(0, 200, 255) : rgb(0, 40, 55);
  display->fillRect(x + 1, y0 + 11, 5, 5, colonColor);
  display->fillRect(x + 1, y0 + 24, 5, 5, colonColor);
  x += colonW + gap;

  drawDigit(x, y0, w, h, th, t.tm_min / 10, c3, off); x += w + gap;
  drawDigit(x, y0, w, h, th, t.tm_min % 10, c4, off);

  // ---- 底部信息行 ----
  char dateBuf[12];
  snprintf(dateBuf, sizeof(dateBuf), "%02d-%02d", t.tm_mon + 1, t.tm_mday);

  static const char *WD[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  const char *wd = (t.tm_wday >= 0 && t.tm_wday < 7) ? WD[t.tm_wday] : "---";

  char secBuf[4];
  snprintf(secBuf, sizeof(secBuf), "%02d", t.tm_sec);

  display->setTextSize(1);
  display->setTextColor(rgb(120, 150, 165));
  display->setCursor(6, 50);
  display->print(dateBuf);

  display->setTextColor(rgb(90, 120, 140));
  display->setCursor(50, 50);
  display->print(wd);

  display->setTextColor(rgb(140, 160, 170));
  display->setCursor(92, 50);
  display->print(secBuf);

  // 秒进度条（1 秒走一格，视觉上不抖）
  int barX = 6, barW = 116, barY = 60, barH = 2;
  display->drawFastHLine(barX, barY, barW, rgb(0, 30, 40));
  int fillW = (int)((long)barW * t.tm_sec) / 59;
  if (fillW > barW) fillW = barW;
  if (fillW > 0) display->drawFastHLine(barX, barY, fillW, rgb(0, 190, 255));

  // 状态点（右上角）：绿=在线，橙=离线，蓝=低干扰模式
  display->fillRect(PANEL_RES_X - 7, 0, 4, 4, statusColor());
}

// ---------------------------- 画面：指针钟 -----------------------------------
void drawAnalogClock(const struct tm &t) {
  int cx = PANEL_RES_X / 2, cy = PANEL_RES_Y / 2 - 1;
  int r  = 27;

  uint16_t ring = rgb(0, 70, 95);
  // 12 个刻度
  for (int i = 0; i < 12; i++) {
    float a  = i * 30.0f * PI_F / 180.0f;
    float sa = sinf(a), ca = cosf(a);
    int x1 = cx + (int)((r - 1) * sa);
    int y1 = cy - (int)((r - 1) * ca);
    int x2 = cx + (int)((r - 3) * sa);
    int y2 = cy - (int)((r - 3) * ca);
    display->drawLine(x1, y1, x2, y2, (i % 3 == 0) ? rgb(0, 160, 200) : ring);
  }

  float hAng = ((t.tm_hour % 12) * 30.0f + t.tm_min * 0.5f) * PI_F / 180.0f;
  float mAng = (t.tm_min * 6.0f + t.tm_sec * 0.1f) * PI_F / 180.0f;
  float sAng = (t.tm_sec * 6.0f) * PI_F / 180.0f;

  // 时、分针（画两条线加粗）
  uint16_t hc = rgb(0, 210, 230);
  uint16_t mc = rgb(0, 170, 245);
  int hx = cx + (int)(15 * sinf(hAng)),  hy = cy - (int)(15 * cosf(hAng));
  int mx = cx + (int)(21 * sinf(mAng)),  my = cy - (int)(21 * cosf(mAng));
  display->drawLine(cx, cy, hx, hy, hc);
  display->drawLine(cx + 1, cy, hx + 1, hy, hc);
  display->drawLine(cx, cy, mx, my, mc);
  display->drawLine(cx, cy + 1, mx, my + 1, mc);

  // 秒针
  int sxp = cx + (int)((r - 2) * sinf(sAng));
  int syp = cy - (int)((r - 2) * cosf(sAng));
  display->drawLine(cx, cy, sxp, syp, rgb(255, 90, 60));

  display->fillRect(cx - 1, cy - 1, 4, 4, rgb(200, 220, 230));

  display->fillRect(PANEL_RES_X - 7, 0, 4, 4, statusColor());
}

// ---------------------------- 图片背景（LittleFS） ----------------------------
// 文件路径：/bg.rgb565，规格 128×64，每像素 2 字节 RGB565，共 16384 字节。
// 没有这个文件时，图片表盘会用内置渐变兜底，不会黑屏。
void loadBackgroundImage() {
  if (bgFsChecked) return;
  bgFsChecked = true;
  if (!LittleFS.begin(false)) { Serial.println("[BG] LittleFS mount failed"); return; }
  File f = LittleFS.open("/bg.rgb565", "r");
  if (!f) { Serial.println("[BG] /bg.rgb565 not found"); return; }
  size_t need = PANEL_RES_X * PANEL_RES_Y * 2;
  if (f.size() != need) {
    Serial.printf("[BG] bad size %u (expect %u)\n", (unsigned)f.size(), (unsigned)need);
    f.close(); return;
  }
  bgImage = (uint16_t *)malloc(need);
  if (!bgImage) { Serial.println("[BG] malloc failed"); f.close(); return; }
  f.read((uint8_t *)bgImage, need);
  f.close();
  bgImageLoaded = true;
  Serial.println("[BG] bg.rgb565 loaded");
}

// 中央时间小字（星空/图片表盘共用）
void drawCenterTime(const struct tm &t, uint16_t col) {
  char hhmm[8];
  snprintf(hhmm, sizeof(hhmm), "%02d:%02d", t.tm_hour, t.tm_min);
  display->setTextSize(2);
  display->setTextColor(col);
  display->setTextWrap(false);
  int w = (int)strlen(hhmm) * 12;
  display->setCursor((PANEL_RES_X - w) / 2, 26);
  display->print(hhmm);
}

// ---------------------------- 表盘：星空彩点 ---------------------------------
void drawStarfield(const struct tm &t) {
  display->fillScreen(0);
  uint32_t seed = 0x12345678u + (uint32_t)t.tm_sec;
  for (int i = 0; i < 40; i++) {
    seed = seed * 1103515245u + 12345u;
    int x = (seed >> 16) % PANEL_RES_X;
    seed = seed * 1103515245u + 12345u;
    int y = (seed >> 16) % PANEL_RES_Y;
    seed = seed * 1103515245u + 12345u;
    int c = seed >> 24;
    uint16_t col;
    if (c < 80)       col = rgb(255, 255, 255);
    else if (c < 160) col = rgb(120, 180, 255);
    else if (c < 220) col = rgb(180, 140, 255);
    else              col = rgb(255, 220, 120);
    display->drawPixel(x, y, col);
    if (c > 200 && x < PANEL_RES_X - 1) display->drawPixel(x + 1, y, col);
  }
  drawCenterTime(t, rgb(230, 240, 255));
  display->fillRect(PANEL_RES_X - 7, 0, 4, 4, statusColor());
}

// ---------------------------- 表盘：图片背景 ---------------------------------
void drawImageBackground(const struct tm &t) {
  if (bgImageLoaded) {
    for (int y = 0; y < PANEL_RES_Y; y++)
      for (int x = 0; x < PANEL_RES_X; x++)
        display->drawPixel(x, y, bgImage[y * PANEL_RES_X + x]);
  } else {
    // 兜底：上下渐变深蓝
    for (int y = 0; y < PANEL_RES_Y; y++)
      for (int x = 0; x < PANEL_RES_X; x++)
        display->drawPixel(x, y, rgb(0, y * 2, 30 + y / 2));
    display->setTextSize(1);
    display->setTextColor(rgb(150, 180, 200));
    display->setCursor(14, 6);
    display->print("NO bg.rgb565");
  }
  drawCenterTime(t, rgb(255, 255, 255));
  display->fillRect(PANEL_RES_X - 7, 0, 4, 4, statusColor());
}

// ---------------------------- 画面：未校时提示 ---------------------------------
void drawSplash(unsigned long nowMs) {
  display->setTextColor(rgb(0, 200, 230));
  display->setTextSize(2);
  display->setCursor(10, 12);
  display->print("ONLINE");

  display->setTextColor(rgb(0, 150, 200));
  display->setCursor(10, 32);
  display->print("CLOCK");

  // 等待动画：三个点在跑
  int phase = (nowMs / 150) % 4;
  display->setTextSize(1);
  display->setTextColor(rgb(120, 160, 175));
  display->setCursor(10, 44);
  if (ipStr.length() > 0) {
    // 连上过一次就把 IP 缓存下来，之后关射频也照样能显示
    display->setTextColor(rgb(255, 235, 120));
    display->printf("IP %s", ipStr.c_str());
    if (radioOff) {
      display->setTextColor(rgb(60, 120, 255));
      display->print(" OFF");
    }
  } else {
    display->print(WiFi.status() == WL_CONNECTED ? "SYNC NTP" : "JOIN WIFI");
    for (int i = 0; i < phase; i++) {
      display->print(".");
    }
  }

  // 诊断行：B=本次上电后第几次启动，RST=上次复位原因，W=WiFi.status()
  display->setTextColor(rgb(90, 110, 125));
  display->setCursor(10, 54);
  display->printf("B%lu %s W%d", (unsigned long)bootCount,
                  resetReasonText((esp_reset_reason_t)lastResetCode),
                  (int)WiFi.status());
}

// ---------------------------- 主画面调度 -------------------------------------
void renderFrame(bool force) {
  unsigned long now = millis();
  struct tm t;
  bool hasTime = getLocalTime(&t, 0);

  if (!hasTime) {
    timeSynced = false;
    if (force || now - lastFrameMs >= SPLASH_MS) {
      lastFrameMs = now;
      display->fillScreen(0);
      drawSplash(now);
      commitFrame();
    }
    return;
  }

  timeSynced = true;

  // IP 展示窗口（开机前 5 秒 / 长按调出）：优先显示 IP 页
  bool showIp = (ipShowUntilMs != 0) && ((long)(ipShowUntilMs - millis()) > 0);
  if (showIp) {
    if (force || now - lastFrameMs >= 250) {
      lastFrameMs = now;
      display->fillScreen(0);
      drawSplash(now);
      commitFrame();
    }
    return;
  }

  // 正常走时：整秒才重画（1 秒一次，画的内容永远是完整一幅）
  if (!force && t.tm_sec == lastDrawnSecond && t.tm_min == lastDrawnMinute) return;

  lastFrameMs      = now;
  lastDrawnSecond  = t.tm_sec;
  lastDrawnMinute  = t.tm_min;

  display->fillScreen(0);
  switch (displayMode) {
    case FACE_DIGITAL: drawDigitalClock(t); break;
    case FACE_ANALOG:  drawAnalogClock(t);  break;
    case FACE_STARS:   drawStarfield(t);    break;
    case FACE_IMAGE:   drawImageBackground(t); break;
    default:            drawDigitalClock(t); break;
  }
  commitFrame();
}

// ---------------------------- 按键 -------------------------------------------
// 短按 = 换表盘；长按 1 秒 = 调出 IP 页 5 秒（查地址、给手机输网址用）
void handleButton() {
  bool reading = digitalRead(SCREEN_BUTTON_PIN);
  if (reading != buttonLastReading) {
    buttonLastReading = reading;
    buttonChangedMs = millis();
  }
  if (millis() - buttonChangedMs < 40 || reading == buttonStableState) return;

  bool released = (buttonStableState == LOW && reading == HIGH);
  unsigned long heldMs = released ? (millis() - buttonPressMs) : 0;

  buttonStableState = reading;

  if (reading == LOW) {
    buttonPressMs = millis();          // 按下开始计时
    return;
  }

  // 松手
  if (heldMs >= 1000) {
    refreshIp();
    if (ipStr.length() > 0) {
      ipShowUntilMs = millis() + IP_SHOW_MS;
      Serial.printf("[KEY] show IP %s\n", ipStr.c_str());
    } else {
      Serial.println("[KEY] no IP yet");
    }
  } else {
    displayMode = (displayMode + 1) % FACE_COUNT;
    lastDrawnSecond = -1;              // 强制重画
    Serial.printf("[KEY] mode -> %d\n", displayMode);
  }
}

// ---------------------------- WiFi ------------------------------------------
void radioDown() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  radioOff = true;
  Serial.printf("[RF] off  (uptime %lus, heap %u)\n",
                millis() / 1000UL, (unsigned)ESP.getFreeHeap());
}

void radioUp() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(true);
#if USE_LOW_TX_POWER
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
#endif
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  radioOff    = false;
  radioUpSince = millis();
  Serial.println("[RF] on");
}

void startWiFi() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(true);          // 开 modem sleep：射频发射占比更低，对 DMA 干扰最小
#if USE_LOW_TX_POWER
  WiFi.setTxPower(WIFI_POWER_8_5dBm);  // 降发射功率：减少瞬间电流冲击；弱信号处连不上就关掉
#endif
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.printf("[WiFi] joining \"%s\"\n", WIFI_SSID);
}

// 连上就记一次 IP；换网/重新分配后自动更新
void refreshIp() {
  if (WiFi.status() != WL_CONNECTED) return;
  String now = WiFi.localIP().toString();
  if (now.length() == 0 || now == "0.0.0.0") return;
  if (now != ipStr) {
    ipStr = now;
    ipShowUntilMs = millis() + IP_SHOW_MS;
    Serial.printf("[WiFi] IP = %s\n", ipStr.c_str());
  }
}

void maintainWiFi() {
#if RF_OFF_AFTER_SYNC
  // 模式 A：射频平时关着，只在"还没校上"和"到点重新校时"时开
  if (radioOff) {
    if (millis() - lastResyncMs >= (unsigned long)RF_RESYNC_HOURS * 3600000UL) {
      lastResyncMs = millis();
      radioUp();
      configTzTime(TZ_STRING, "ntp.aliyun.com", "ntp1.aliyun.com", "pool.ntp.org");
    }
    return;
  }

  // 射频开着：每 2 秒把 IP 抓一次，连上就能立刻显示
  if (millis() - lastIpPollMs > 2000) {
    lastIpPollMs = millis();
    refreshIp();
  }

  if (timeSynced) {
    if (radioUpSince != 0 && millis() - radioUpSince > RF_UP_HOLD_MS) {
      refreshIp();          // 最后再刷一次 IP，关射频后靠缓存显示
      radioDown();
      radioUpSince = 0;
    }
    return;
  }

  // 还没拿到时间：分两种情况处理，别干等着
  if (millis() - lastWifiCheckMs > 20000) {
    lastWifiCheckMs = millis();
    if (WiFi.status() != WL_CONNECTED) {
      Serial.printf("[WiFi] retry, status=%d\n", (int)WiFi.status());
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASS);
    } else {
      Serial.println("[NTP] re-init (connected but no time)");
      configTzTime(TZ_STRING, "ntp.aliyun.com", "ntp1.aliyun.com", "pool.ntp.org");
    }
  }
  return;
#else
  if (millis() - lastWifiCheckMs < 20000) return;
  lastWifiCheckMs = millis();

  if (WiFi.status() == WL_CONNECTED) {
    refreshIp();
    // 已连上但迟迟没拿到时间（例如路由器拦 UDP 123），每 60 秒重开一次 SNTP
    if (!timeSynced && millis() - lastNtpRetryMs > 60000) {
      lastNtpRetryMs = millis();
      configTzTime(TZ_STRING, "ntp.aliyun.com", "ntp1.aliyun.com", "pool.ntp.org");
      Serial.println("[NTP] re-init");
    }
    return;
  }

  // 掉线：每 20 秒重试一次，不阻塞画面
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.println("[WiFi] retry...");
#endif
}

// ---------------------------- setup -----------------------------------------
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("=== OnlineClock 128x64 (ESP32-S3-N16R8) ===");

  bootCount++;
  esp_reset_reason_t rr = esp_reset_reason();
  lastResetCode = (uint8_t)rr;
  Serial.printf("[BOOT] count=%lu  reset=%s(%d)\n",
                (unsigned long)bootCount, resetReasonText(rr), (int)rr);

  pinMode(SCREEN_BUTTON_PIN, INPUT_PULLUP);
  buttonLastReading = digitalRead(SCREEN_BUTTON_PIN);
  buttonStableState = buttonLastReading;

  setupDisplay();

  // 开机提示（先画一帧再联网，避免"黑屏等 WiFi"的错觉）
  display->fillScreen(0);
  drawSplash(0);
  commitFrame();

  loadBackgroundImage();

  startWiFi();
  configTzTime(TZ_STRING, "ntp.aliyun.com", "ntp1.aliyun.com", "pool.ntp.org");
  refreshIp();

  lastWifiCheckMs = millis();
  lastNtpRetryMs  = millis();
  radioUpSince    = millis();
  lastResyncMs    = 0;      // 0 表示"当前射频是开着的"，不参与唤醒计时
}

// ---------------------------- loop ------------------------------------------
void loop() {
  handleButton();
  maintainWiFi();
  renderFrame(false);

  // 每秒一次串口状态：uptime / WiFi 状态 / RSSI / 堆 / 是否已校时
  static unsigned long lastDiag = 0;
  if (millis() - lastDiag >= 1000) {
    lastDiag = millis();
    Serial.printf("[T] %lus W=%d rssi=%d heap=%u synced=%d rf=%s\n",
                  millis() / 1000UL, (int)WiFi.status(),
                  (WiFi.status() == WL_CONNECTED) ? (int)WiFi.RSSI() : 0,
                  (unsigned)ESP.getFreeHeap(), timeSynced ? 1 : 0,
                  radioOff ? "off" : "on");
  }

  // 主循环限速，避免空转空耗
  static unsigned long lastIdle = 0;
  if (millis() - lastIdle > 5) {
    lastIdle = millis();
    delay(5);
  }
}
