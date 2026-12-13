/*
 * ============================================================================
 *  OnlineClock_Web.ino   ——   ESP32-S3 在线时钟 + 网页上传图片（128×64 P2.5）
 * ============================================================================
 *  在 OnlineClock_128x64 的基础上增加：
 *    1. 手机 / 电脑浏览器打开 http://<屏上显示的IP>/ 就能传图。
 *       图片在浏览器里直接裁成 128×64 并转成 RGB565，只往 ESP32 传 16KB 原始数据，
 *       板子端不需要解码 JPG/PNG（省 RAM、省 Flash、不装解码库）。
 *    2. 最多存 4 张（/bg_0 ~ /bg_3.rgb565），网页上能看缩略图、能删、能"随机换一张"。
 *    3. 开机默认随机挑一张显示；一张都没有时，程序自己生成随机渐变 / 彩虹 / 星云 / 菱格，
 *       所以第一次上电不会黑屏，也不会显示 NO IMAGE。
 *    4. 开机（或长按按键）后射频保持 WEB_HOLD_MIN 分钟，这段时间网页能访问；
 *       到点自动关射频，回到低干扰模式（治"不定时闪一下"）。
 *
 *  Arduino IDE 设置（必须一致，否则黑屏/花屏/存不进图）
 *    开发板       : ESP32S3 Dev Module
 *    Flash Size   : 16MB (128Mb)
 *    PSRAM        : OPI PSRAM              ← 选错会直接起不来
 *    Partition    : 16M Flash (3MB APP/9.9MB FATFS)   ← 必须带 FATFS，否则图片没地方存
 *    Upload Speed : 921600
 *    USB CDC On Boot : Disabled             ← 否则串口只剩 ROM 那几行
 *
 *  引脚（已实测可点亮）
 *    R1=4 G1=5 B1=6 R2=7 G2=15 B2=16 A=17 B=18 C=8 D=9 E=10 CLK=11 LAT=12 OE=13
 *    按键 GPIO14 → GND（内部上拉）
 *
 *  按键
 *    短按：数字钟 → 指针钟 → 星空 → 图片背景（每次进入图片表盘会随机换一张）
 *    长按 1 秒：开射频 / 延长网页可访问时间 / 屏上显示 IP 5 秒
 *
 *  已知必须遵守的三条（踩过的坑）
 *    · min_refresh_rate 不能填 0（库要用它算像素时钟，0 会算出异常时钟 → 黑屏/乱闪）
 *    · 双缓冲下每帧必须把整幅画面画进后备缓冲，不能"只画一次静态部分"
 *    · 亮度别低于 24：1/32 扫只有极短的点亮时间，低亮度=低占空比，肉眼会看到抖动
 * ============================================================================
 */

#include <WiFi.h>
#include <WebServer.h>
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
#define FACE_IMAGE   3   // 图片背景（网页上传 / 内置随机）+ 中央时间
#define FACE_COUNT   4

// ---------------------------- 用户参数 --------------------------------------
#define WIFI_SSID   "cxwl"         // 2.4G 网络名（纯英文，避开中文名编码问题）
#define WIFI_PASS   "18691926662"

// ---- 网页可访问窗口（管"能不能打开上传页"）----
// 开机后射频保持这么多分钟；到点且已校时 → 关射频省干扰。
// 想随时都能打开网页，把它改成 0（射频常开，闪烁概率随之上升）
#define WEB_HOLD_MIN      10
// 关射频后，每这么多小时自动开一次射频重新校时（顺便开网页 20 秒）
#define RF_RESYNC_HOURS   6
#define RF_OFF_AFTER_SYNC 1
#define WEB_ENABLED       1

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

// ---------------------------- 图片仓库 --------------------------------------
#define BG_SLOT_COUNT 5
#define BG_BYTES ((size_t)PANEL_RES_X * PANEL_RES_Y * 2)   // 16384

// 槽位 0 是旧工程留下的单张 /bg.rgb565（只读，能被随机选中）；
// 槽位 1~4 是网页上传用的。
static const char *BG_PATHS[BG_SLOT_COUNT] = {
  "/bg.rgb565", "/bg_0.rgb565", "/bg_1.rgb565", "/bg_2.rgb565", "/bg_3.rgb565"
};

// ---------------------------- 显示对象 --------------------------------------
MatrixPanel_I2S_DMA *display = nullptr;
WebServer server(80);
bool webStarted = false;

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

uint16_t *bgImage       = nullptr;    // 当前显示的 128×64 图（文件或内置生成）
bool      bgImageLoaded = false;
bool      bgBuiltin     = true;       // true=当前是程序生成的，不是文件
int       bgCurrent     = -1;         // 当前图对应的槽位，-1=内置
bool      bgAvail[BG_SLOT_COUNT] = {false};
bool      bgFsChecked   = false;

unsigned long lastFrameMs     = 0;
unsigned long lastWifiCheckMs = 0;

// 射频开关状态
unsigned long lastIpPollMs   = 0;
bool          radioOff       = false;
unsigned long webHoldUntilMs = 0;
unsigned long lastResyncMs   = 0;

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

static inline uint8_t clamp8(int v) { return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }

static void hsv2rgb(float h, float s, float v, uint8_t &r, uint8_t &g, uint8_t &b) {
  float c  = v * s;
  float hp = fmodf(fmodf(h, 360.0f) + 360.0f, 360.0f) / 60.0f;
  float x  = c * (1.0f - fabsf(fmodf(hp, 2.0f) - 1.0f));
  float m  = v - c;
  float rr = 0, gg = 0, bb = 0;
  switch ((int)hp) {
    case 0: rr = c; gg = x; break;
    case 1: rr = x; gg = c; break;
    case 2: gg = c; bb = x; break;
    case 3: gg = x; bb = c; break;
    case 4: rr = x; bb = c; break;
    default: rr = c; bb = x; break;
  }
  r = clamp8((int)((rr + m) * 255.0f));
  g = clamp8((int)((gg + m) * 255.0f));
  b = clamp8((int)((bb + m) * 255.0f));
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
  int barX = 6, barW = 116, barY = 60;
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

// ---------------------------- 内置随机背景 -----------------------------------
// 一张都没有上传时用：每次上电都是新的随机配色，不会黑屏，也不会撞成一样的两张。
void makeBuiltinBg(uint8_t style) {
  if (!bgImage && !(bgImage = (uint16_t *)malloc(BG_BYTES))) {
    Serial.println("[BG] malloc failed");
    bgImageLoaded = false;
    return;
  }
  uint32_t seed = esp_random() | 1u;
  auto rnd = [&seed]() -> uint32_t {
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return seed;
  };

  uint8_t h0 = (uint8_t)(rnd() % 360);

  // 星云用的两个光斑中心
  float c1x = 22.0f + (float)(h0 % 55), c1y = 16.0f + (float)(h0 % 22);
  float c2x = 104.0f - (float)(h0 % 42), c2y = 50.0f - (float)(h0 % 16);

  for (int y = 0; y < PANEL_RES_Y; y++) {
    for (int x = 0; x < PANEL_RES_X; x++) {
      uint8_t r = 0, g = 0, b = 0;
      switch (style) {
        case 0: {   // 斜向渐变 + 细噪点
          float tp = (x + y * 2) / (float)(PANEL_RES_X - 1 + (PANEL_RES_Y - 1) * 2);
          hsv2rgb(h0 + tp * 70.0f, 0.55f, 0.18f + tp * 0.62f, r, g, b);
          int n = (int)(rnd() % 11) - 5;
          r = clamp8(r + n); g = clamp8(g + n); b = clamp8(b + n);
          break;
        }
        case 1: {   // 彩虹波纹
          float a = sinf(x * 0.10f + y * 0.16f + h0 * 0.02f);
          float tp = (x / (float)PANEL_RES_X) * 0.7f + 0.15f + a * 0.10f;
          hsv2rgb(h0 + tp * 300.0f, 0.85f, 0.28f + 0.34f * (0.5f + 0.5f * a), r, g, b);
          break;
        }
        case 2: {   // 星云
          float dx1 = x - c1x, dy1 = y - c1y;
          float g1  = expf(-(dx1 * dx1 + dy1 * dy1) / 520.0f);
          float dx2 = x - c2x, dy2 = y - c2y;
          float g2  = expf(-(dx2 * dx2 + dy2 * dy2) / 300.0f);
          float glow = g1 * 0.95f + g2 * 0.75f;
          hsv2rgb(h0 + 40.0f * g1 + 120.0f * g2, 0.55f, 0.06f + glow * 0.90f, r, g, b);
          break;
        }
        default: {  // 菱格渐变
          const int cell = 16;
          int cxi = x / cell, cyi = y / cell;
          float tp = ((x % cell) + (y % cell)) / (float)(2 * cell - 2);
          hsv2rgb(h0 + (((cxi + cyi) & 1) ? 45.0f : 0.0f) + tp * 25.0f,
                  0.60f, 0.10f + tp * 0.55f, r, g, b);
          break;
        }
      }
      bgImage[y * PANEL_RES_X + x] = display->color565(r, g, b);
    }
  }
  bgBuiltin     = true;
  bgCurrent     = -1;
  bgImageLoaded = true;
  Serial.printf("[BG] builtin style %u\n", (unsigned)style);
}

// ---------------------------- 图片仓库操作 -----------------------------------
void scanBgSlots() {
  if (!bgFsChecked) {
    bgFsChecked = true;
    if (!LittleFS.begin(false)) Serial.println("[BG] LittleFS mount failed");
  }
  for (int i = 0; i < BG_SLOT_COUNT; i++) {
    File f = LittleFS.open(BG_PATHS[i], "r");
    bool ok = (bool)f && (f.size() == BG_BYTES);
    if (f) f.close();
    if (bgAvail[i] != ok) Serial.printf("[BG] slot %d %s\n", i, ok ? "ok" : "empty");
    bgAvail[i] = ok;
  }
}

int countBgAvail() {
  int n = 0;
  for (int i = 0; i < BG_SLOT_COUNT; i++) if (bgAvail[i]) n++;
  return n;
}

bool loadBgFile(int idx) {
  if (idx < 0 || idx >= BG_SLOT_COUNT || !bgAvail[idx]) return false;
  if (!bgImage && !(bgImage = (uint16_t *)malloc(BG_BYTES))) return false;
  File f = LittleFS.open(BG_PATHS[idx], "r");
  if (!f) return false;
  size_t rd = f.read((uint8_t *)bgImage, BG_BYTES);
  f.close();
  if (rd != BG_BYTES) return false;
  bgBuiltin     = false;
  bgCurrent     = idx;
  bgImageLoaded = true;
  Serial.printf("[BG] show slot %d %s\n", idx, BG_PATHS[idx]);
  return true;
}

// 随机挑一张：有上传图就随机挑图，一张都没有就生成内置随机背景
void pickRandomBg() {
  int list[BG_SLOT_COUNT], n = 0;
  for (int i = 0; i < BG_SLOT_COUNT; i++) if (bgAvail[i]) list[n++] = i;
  if (n == 0) {
    makeBuiltinBg((uint8_t)(esp_random() & 3));
    return;
  }
  if (!loadBgFile(list[esp_random() % (uint32_t)n])) {
    makeBuiltinBg((uint8_t)(esp_random() & 3));
  }
}

// 中央时间（带黑边，压在任何背景上都看得清）
void drawCenterTime(const struct tm &t) {
  char hhmm[8];
  snprintf(hhmm, sizeof(hhmm), "%02d:%02d", t.tm_hour, t.tm_min);
  int w = (int)strlen(hhmm) * 12;
  int x = (PANEL_RES_X - w) / 2;
  int y = 26;

  display->setTextSize(2);
  display->setTextWrap(false);

  display->setTextColor(0);
  display->setCursor(x + 1, y + 1);
  display->print(hhmm);
  display->setCursor(x - 1, y + 1);
  display->print(hhmm);
  display->setCursor(x + 1, y - 1);
  display->print(hhmm);

  display->setTextColor(rgb(255, 255, 255));
  display->setCursor(x, y);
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
  drawCenterTime(t);
  display->fillRect(PANEL_RES_X - 7, 0, 4, 4, statusColor());
}

// ---------------------------- 表盘：图片背景 ---------------------------------
void drawImageBackground(const struct tm &t) {
  if (!bgImageLoaded) pickRandomBg();

  if (bgImageLoaded) {
    // 一次铺满整幅，保证双缓冲前后帧内容一致，不会"一块有图一块黑"
    for (int y = 0; y < PANEL_RES_Y; y++)
      for (int x = 0; x < PANEL_RES_X; x++)
        display->drawPixel(x, y, bgImage[y * PANEL_RES_X + x]);
  } else {
    for (int y = 0; y < PANEL_RES_Y; y++)
      for (int x = 0; x < PANEL_RES_X; x++)
        display->drawPixel(x, y, rgb(0, y * 2, 30 + y / 2));
  }
  drawCenterTime(t);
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
    case FACE_DIGITAL: drawDigitalClock(t);    break;
    case FACE_ANALOG:  drawAnalogClock(t);     break;
    case FACE_STARS:   drawStarfield(t);       break;
    case FACE_IMAGE:   drawImageBackground(t); break;
    default:           drawDigitalClock(t);    break;
  }
  commitFrame();
}

// ---------------------------- 按键 -------------------------------------------
// 短按 = 换表盘；长按 1 秒 = 开射频 + 延长网页时间 + 显示 IP 5 秒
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
    // 长按：把射频叫起来，网页窗口重新计时
    if (radioOff) {
      radioUp();
      configTzTime(TZ_STRING, "ntp.aliyun.com", "ntp1.aliyun.com", "pool.ntp.org");
    }
#if WEB_HOLD_MIN > 0
    webHoldUntilMs = millis() + (unsigned long)WEB_HOLD_MIN * 60000UL;
#endif
    refreshIp();
    ipShowUntilMs = millis() + IP_SHOW_MS;   // 就算还没连上也先把页面调出来
    Serial.printf("[KEY] web window until +%umin, ip=%s\n",
                  WEB_HOLD_MIN, ipStr.length() ? ipStr.c_str() : "-");
  } else {
    displayMode = (displayMode + 1) % FACE_COUNT;
    if (displayMode == FACE_IMAGE) {
      scanBgSlots();
      pickRandomBg();              // 每次进图片表盘都换一张
    }
    lastDrawnSecond = -1;          // 强制重画
    Serial.printf("[KEY] mode -> %d\n", displayMode);
  }
}

// ---------------------------- WiFi ------------------------------------------
void radioDown() {
#if WEB_ENABLED
  server.stop();
  webStarted = false;
#endif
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
  radioOff = false;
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
  if (radioOff) {
    // 低干扰模式：只等重新校时的那一刻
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

  if (!timeSynced) {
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
  }

#if WEB_HOLD_MIN > 0 && RF_OFF_AFTER_SYNC
  // 网页窗口到点就关射频（IP 先缓存下来，关掉后屏上照样能显示）
  if (webHoldUntilMs != 0 && (long)(millis() - webHoldUntilMs) >= 0) {
    refreshIp();
    radioDown();
    webHoldUntilMs = 0;
    lastResyncMs   = millis();
  }
#endif
}

// ---------------------------- 网页 ------------------------------------------
static const char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html><html lang="zh"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>LED 时钟 · 图片背景</title>
<style>
*{box-sizing:border-box}
body{margin:0;padding:16px;background:#0b0f14;color:#e6f1f8;
font:15px/1.55 -apple-system,"PingFang SC","Microsoft YaHei",sans-serif}
h1{font-size:17px;margin:0 0 14px;font-weight:600}
.card{background:#141b24;border-radius:14px;padding:14px;margin-bottom:12px}
.hint{color:#8fa6b8;font-size:13px;margin-bottom:10px}
canvas{image-rendering:pixelated;display:block;background:#000;border-radius:6px}
#pv{width:100%;max-width:256px;height:auto;margin:10px 0}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
button{appearance:none;border:0;border-radius:10px;padding:11px 15px;font-size:15px;
background:#22d3ee;color:#04222a;font-weight:600}
button.ghost{background:#1e2a36;color:#e6f1f8;font-weight:400}
button:disabled{opacity:.45}
input[type=file]{width:100%;margin:6px 0 2px;color:#cfe3ef}
.thumbs{display:flex;gap:14px;flex-wrap:wrap}
.thumb{position:relative}
.thumb canvas{width:128px;height:64px}
.thumb .x{position:absolute;top:-7px;right:-7px;width:22px;height:22px;border-radius:50%;
background:#e11d48;color:#fff;font-size:14px;line-height:22px;text-align:center;cursor:pointer;user-select:none}
#msg{font-size:13px;color:#22d3ee;min-height:18px;margin-top:8px}
</style></head><body>
<h1>LED 时钟 · 图片背景</h1>
<div class="card">
  <div class="hint">选一张图 → 自动裁成 128×64 → 上传。屏上短按按键切到「图片」表盘就能看到。</div>
  <input id="f" type="file" accept="image/*">
  <canvas id="pv" width="128" height="64"></canvas>
  <div class="row">
    <button id="up" disabled>上传到屏</button>
    <button id="rnd" class="ghost">随机换一张</button>
  </div>
  <div id="msg"></div>
</div>
<div class="card">
  <div class="hint">屏里存的图片（最多 4 张，点右上角红叉删除）</div>
  <div class="thumbs" id="th"></div>
</div>
<script>
var $=function(i){return document.getElementById(i)};
var pv=$('pv'), ctx=pv.getContext('2d'), blob=null;
$('f').onchange=function(e){
  var file=e.target.files[0]; if(!file) return;
  var img=new Image();
  img.onload=function(){
    ctx.fillStyle='#000'; ctx.fillRect(0,0,128,64);
    var s=Math.max(128/img.width,64/img.height);
    var w=img.width*s, h=img.height*s;
    ctx.drawImage(img,(128-w)/2,(64-h)/2,w,h);
    blob=to565(ctx.getImageData(0,0,128,64));
    $('up').disabled=false;
    $('msg').textContent='预览已生成，点上传';
    URL.revokeObjectURL(img.src);
  };
  img.onerror=function(){ $('msg').textContent='这张图读不了，换一张' };
  img.src=URL.createObjectURL(file);
};
function to565(d){
  var out=new Uint8Array(128*64*2), p=d.data, i, j, v;
  for(i=0,j=0;i<128*64;i++,j+=4){
    v=((p[j]>>3)<<11)|((p[j+1]>>2)<<5)|(p[j+2]>>3);
    out[i*2]=v&255; out[i*2+1]=v>>8;
  }
  return new Blob([out],{type:'application/octet-stream'});
}
$('up').onclick=function(){
  if(!blob) return;
  $('up').disabled=true; $('msg').textContent='上传中…（约 16KB）';
  var fd=new FormData();
  fd.append('file',blob,'bg.bin');
  fetch('/upload',{method:'POST',body:fd}).then(function(r){
    return r.text().then(function(t){
      $('msg').textContent = r.ok ? '上传成功，屏上已经切换 ✓' : ('失败：'+t);
      $('up').disabled=false; load();
    });
  }).catch(function(e){ $('msg').textContent='失败：'+e; $('up').disabled=false });
};
$('rnd').onclick=function(){
  fetch('/next').then(function(){ $('msg').textContent='已随机换一张'; load() });
};
function load(){
  fetch('/list').then(function(r){return r.json()}).then(function(list){
    var th=$('th'); th.innerHTML='';
    if(!list.length){
      th.innerHTML='<div class="hint">还没传过图，屏正在用内置随机背景</div>';
      return;
    }
    list.forEach(function(it){
      var wrap=document.createElement('div'); wrap.className='thumb';
      var c=document.createElement('canvas'); c.width=128; c.height=64;
      var x=document.createElement('div'); x.className='x'; x.textContent='×';
      x.onclick=function(){ del(it.i) };
      wrap.appendChild(c); wrap.appendChild(x); th.appendChild(wrap);
      fetch('/raw?i='+it.i).then(function(r){return r.arrayBuffer()}).then(function(b){
        var buf=new Uint8Array(b), cc=c.getContext('2d'), id=cc.createImageData(128,64);
        for(var i=0;i<128*64;i++){
          var v=buf[i*2]|(buf[i*2+1]<<8);
          id.data[i*4]=(v>>11)<<3; id.data[i*4+1]=((v>>5)&63)<<2;
          id.data[i*4+2]=(v&31)<<3; id.data[i*4+3]=255;
        }
        cc.putImageData(id,0,0);
      });
    });
  });
}
function del(i){
  if(!confirm('删掉这张？')) return;
  fetch('/del?i='+i).then(function(){ $('msg').textContent='已删除'; load() });
}
load();
</script></body></html>
)HTML";

// 上传中间状态
static File   upFile;
static size_t upSize = 0;
static int    upSlot = -1;
static String upError = "";

int slotForUpload() {
  for (int i = 1; i < BG_SLOT_COUNT; i++) if (!bgAvail[i]) return i;
  return 1;                       // 4 张满了就覆盖第 1 张（/bg_0.rgb565）
}

void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleList() {
  String j = "[";
  bool first = true;
  for (int i = 0; i < BG_SLOT_COUNT; i++) {
    if (!bgAvail[i]) continue;
    if (!first) j += ",";
    first = false;
    j += "{\"i\":" + String(i) + ",\"n\":\"" + String(BG_PATHS[i]) + "\"}";
  }
  j += "]";
  server.send(200, "application/json", j);
}

void handleRaw() {
  int i = server.hasArg("i") ? server.arg("i").toInt() : -1;
  if (i < 0 || i >= BG_SLOT_COUNT || !bgAvail[i]) {
    server.send(404, "text/plain", "no image");
    return;
  }
  File f = LittleFS.open(BG_PATHS[i], "r");
  if (!f) {
    server.send(404, "text/plain", "open failed");
    return;
  }
  server.streamFile(f, "application/octet-stream");
  f.close();
}

void handleNext() {
  scanBgSlots();
  pickRandomBg();
  displayMode = FACE_IMAGE;
  lastDrawnSecond = -1;
  server.send(200, "text/plain", "OK");
}

void handleDelete() {
  int i = server.hasArg("i") ? server.arg("i").toInt() : -1;
  if (i < 0 || i >= BG_SLOT_COUNT) {
    server.send(400, "text/plain", "bad index");
    return;
  }
  LittleFS.remove(BG_PATHS[i]);
  scanBgSlots();
  if (bgCurrent == i) pickRandomBg();   // 删的正好是当前这张，换一张
  lastDrawnSecond = -1;
  server.send(200, "text/plain", "OK");
}

// 文件部分写入：先写 /bg_tmp.bin，校验字节数后再改名进槽位，避免半张图把好图顶掉
void handleUploadData() {
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    upError = "";
    upSize  = 0;
    upSlot  = slotForUpload();
    upFile  = LittleFS.open("/bg_tmp.bin", "w");
    if (!upFile) upError = "open fs failed";
    return;
  }
  if (u.status == UPLOAD_FILE_WRITE) {
    if (upError.length() || !upFile) return;
    size_t w = upFile.write(u.buf, u.currentSize);
    if (w != u.currentSize) upError = "write failed";
    upSize += u.currentSize;
    if (upSize > BG_BYTES) upError = "too big";
    return;
  }
  if (u.status == UPLOAD_FILE_END) {
    if (upFile) upFile.close();
  }
}

void handleUploadDone() {
  if (upError.length()) {
    LittleFS.remove("/bg_tmp.bin");
    server.send(400, "text/plain", upError);
    return;
  }
  if (upSize != BG_BYTES) {
    LittleFS.remove("/bg_tmp.bin");
    server.send(400, "text/plain", "size " + String((unsigned)upSize) + " expect 16384");
    return;
  }
  if (upSlot < 1 || upSlot >= BG_SLOT_COUNT) {
    LittleFS.remove("/bg_tmp.bin");
    server.send(400, "text/plain", "no slot");
    return;
  }
  if (LittleFS.exists(BG_PATHS[upSlot])) LittleFS.remove(BG_PATHS[upSlot]);
  if (!LittleFS.rename("/bg_tmp.bin", BG_PATHS[upSlot])) {
    LittleFS.remove("/bg_tmp.bin");
    server.send(500, "text/plain", "rename failed");
    return;
  }
  scanBgSlots();
  loadBgFile(upSlot);
  displayMode = FACE_IMAGE;
  lastDrawnSecond = -1;
  Serial.printf("[WEB] upload -> %s\n", BG_PATHS[upSlot]);
  server.send(200, "text/plain", "OK");
}

void setupWeb() {
  server.on("/",       HTTP_GET,  handleRoot);
  server.on("/list",   HTTP_GET,  handleList);
  server.on("/raw",    HTTP_GET,  handleRaw);
  server.on("/next",   HTTP_GET,  handleNext);
  server.on("/del",    HTTP_GET,  handleDelete);
  server.on("/upload", HTTP_POST, handleUploadDone, handleUploadData);
  server.onNotFound([]() { server.send(404, "text/plain", "not found"); });
  Serial.println("[WEB] routes ready");
}

// ---------------------------- setup -----------------------------------------
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("=== OnlineClock_Web 128x64 (ESP32-S3-N16R8) ===");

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

  // 图片：先扫仓库，再随机挑一张（没有就生成内置随机背景）
  scanBgSlots();
  pickRandomBg();

  startWiFi();
  configTzTime(TZ_STRING, "ntp.aliyun.com", "ntp1.aliyun.com", "pool.ntp.org");
  refreshIp();

  setupWeb();

  lastWifiCheckMs = millis();
#if WEB_HOLD_MIN > 0
  webHoldUntilMs  = millis() + (unsigned long)WEB_HOLD_MIN * 60000UL;
#endif
}

// ---------------------------- loop ------------------------------------------
void loop() {
  handleButton();
  maintainWiFi();

#if WEB_ENABLED
  if (!radioOff && WiFi.status() == WL_CONNECTED) {
    if (!webStarted) {
      server.begin();
      webStarted = true;
      Serial.printf("[WEB] http://%s/\n", WiFi.localIP().toString().c_str());
    }
    server.handleClient();
  } else if (radioOff && webStarted) {
    server.stop();
    webStarted = false;
  }
#endif

  renderFrame(false);

  // 每秒一次串口状态：uptime / WiFi 状态 / RSSI / 堆 / 是否已校时
  static unsigned long lastDiag = 0;
  if (millis() - lastDiag >= 1000) {
    lastDiag = millis();
    Serial.printf("[T] %lus W=%d rssi=%d heap=%u synced=%d rf=%s bg=%s\n",
                  millis() / 1000UL, (int)WiFi.status(),
                  (WiFi.status() == WL_CONNECTED) ? (int)WiFi.RSSI() : 0,
                  (unsigned)ESP.getFreeHeap(), timeSynced ? 1 : 0,
                  radioOff ? "off" : "on",
                  bgBuiltin ? "builtin" : (bgCurrent >= 0 ? BG_PATHS[bgCurrent] : "-"));
  }

  // 主循环限速，避免空转空耗
  static unsigned long lastIdle = 0;
  if (millis() - lastIdle > 5) {
    lastIdle = millis();
    delay(5);
  }
}