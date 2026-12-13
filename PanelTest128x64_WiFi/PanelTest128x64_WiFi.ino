/*
 * 128×64 HUB75E 双缓冲 + 重绘 + WiFi 干扰测试（v2）
 * 用于判定：闪烁是"WiFi 射频/网页请求与 DMA 抢带宽"还是工程绘制本身
 *
 * 烧录参数：ESP32S3 Dev Module / 16MB / OPI PSRAM
 */

#include <WiFi.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

#define PANEL_RES_X 128
#define PANEL_RES_Y 64
#define PANEL_CHAIN 1

// ======== 只改这三行做对照 ========
#define USE_DOUBLE_BUFFER true
#define REDRAW_EVERY_MS   250     // 模拟启动页/数字钟的整帧重绘节奏
#define TEST_WIFI         1       // 1=开热点（和工程一样有射频流量） 0=关射频
// ==================================

#define I2S_SPEED HUB75_I2S_CFG::HZ_10M   // WiFi 开着还闪，可改 HZ_16M 再试
#define MIN_REFRESH 60
#define LATCH_BLANKING 4
#define CLKPHASE false
#define BRIGHTNESS 32

#define R1_PIN 4
#define G1_PIN 5
#define B1_PIN 6
#define R2_PIN 7
#define G2_PIN 15
#define B2_PIN 16
#define A_PIN 17
#define B_PIN 18
#define C_PIN 8
#define D_PIN 9
#define E_PIN 10
#define CLK_PIN 11
#define LAT_PIN 12
#define OE_PIN 13

MatrixPanel_I2S_DMA *display = nullptr;
unsigned long lastDraw = 0;

uint16_t C(uint8_t r, uint8_t g, uint8_t b) { return display->color565(r, g, b); }

void drawStatic() {
  display->setFont(NULL);
  display->fillScreen(0);
  display->drawRect(0, 0, PANEL_RES_X, PANEL_RES_Y, C(255, 255, 255));
  display->fillRect(6, 10, 26, 34, C(255, 0, 0));
  display->fillRect(38, 10, 26, 34, C(0, 255, 0));
  display->fillRect(70, 10, 26, 34, C(0, 0, 255));
  display->fillRect(102, 10, 20, 34, C(255, 255, 255));
  display->fillRect(6, 48, 12, 8, C(255, 255, 255));
  display->setTextColor(C(255, 255, 255));
  display->setTextSize(1);
  display->setCursor(34, 50);
  display->print("128x64 STATIC");
  // 模拟工程里的额外文字绘制量
  display->setCursor(6, 2);
  display->print("WYL LAB  ESP32-S3  128x64");
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n[TEST2] double buff + redraw + wifi");

  if (TEST_WIFI) {
    WiFi.mode(WIFI_AP);
    WiFi.setSleep(false);
    bool ok = WiFi.softAP("led", "12345678");
    Serial.printf("[WIFI] AP %s, IP=%s\n", ok ? "OK" : "FAIL", WiFi.softAPIP().toString().c_str());
  } else {
    WiFi.mode(WIFI_OFF);
    Serial.println("[WIFI] OFF");
  }

  HUB75_I2S_CFG mxconfig(PANEL_RES_X, PANEL_RES_Y, PANEL_CHAIN);
  mxconfig.gpio.r1 = R1_PIN; mxconfig.gpio.g1 = G1_PIN; mxconfig.gpio.b1 = B1_PIN;
  mxconfig.gpio.r2 = R2_PIN; mxconfig.gpio.g2 = G2_PIN; mxconfig.gpio.b2 = B2_PIN;
  mxconfig.gpio.a = A_PIN; mxconfig.gpio.b = B_PIN; mxconfig.gpio.c = C_PIN;
  mxconfig.gpio.d = D_PIN; mxconfig.gpio.e = E_PIN;
  mxconfig.gpio.lat = LAT_PIN; mxconfig.gpio.oe = OE_PIN; mxconfig.gpio.clk = CLK_PIN;

  mxconfig.clkphase = CLKPHASE;
  mxconfig.i2sspeed = I2S_SPEED;
  mxconfig.min_refresh_rate = MIN_REFRESH;
  mxconfig.double_buff = USE_DOUBLE_BUFFER;
  mxconfig.latch_blanking = LATCH_BLANKING;

  display = new MatrixPanel_I2S_DMA(mxconfig);
  if (!display->begin()) {
    Serial.println("[ERROR] begin failed");
    while (true) delay(1000);
  }
  display->setBrightness8(BRIGHTNESS);
  display->clearScreen();

  drawStatic();
#if USE_DOUBLE_BUFFER
  display->flipDMABuffer();
#endif
  lastDraw = millis();
  Serial.println("[OK] drawn");
}

void loop() {
#if REDRAW_EVERY_MS > 0
  if (millis() - lastDraw >= REDRAW_EVERY_MS) {
    lastDraw = millis();
    drawStatic();
#if USE_DOUBLE_BUFFER
    display->flipDMABuffer();
#endif
  }
#endif
  delay(2);
}
