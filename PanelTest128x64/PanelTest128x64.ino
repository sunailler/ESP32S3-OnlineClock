/*
 * 128×64 P2.5 HUB75E 静态测试（用来判定"闪烁"到底是硬件还是工程）
 * 板型：ESP32S3 Dev Module / Flash 16MB / PSRAM OPI PSRAM
 * 库：ESP32-HUB75-MatrixPanel-I2S-DMA（和主工程同一个库）
 *
 * 用法：烧进去，屏上出现 4 条彩条 + 白框 + "128x64 STATIC" 后就停在那儿不再重绘。
 *  - 这一屏还在闪  → 硬件/供电/扫描时序问题（看下面 SWITCH 说明）
 *  - 这一屏完全稳  → 闪烁来自工程里的重复整帧重绘或双缓冲配置
 */

#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

#define PANEL_RES_X 128
#define PANEL_RES_Y 64
#define PANEL_CHAIN 1

// ======== 一次只改一个，烧完看结果 ========
#define USE_DOUBLE_BUFFER false    // 静态测试用单缓冲：一次画完不再 flip，排除缓冲交替
#define I2S_SPEED HUB75_I2S_CFG::HZ_10M   // 可试 HZ_8M / HZ_16M
#define MIN_REFRESH 60             // 可试 0 / 120
#define LATCH_BLANKING 4           // 可试 6 / 8
#define CLKPHASE false             // 可试 true
#define BRIGHTNESS 32              // 先试 32，再试 5（判断是否供电不足）
#define REDRAW_EVERY_MS 0          // 0=只画一次；改成 250 就是模拟启动页的 4Hz 整屏重绘
// ==========================================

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

uint16_t C(uint8_t r, uint8_t g, uint8_t b) {
  return display->color565(r, g, b);
}

void drawStatic() {
  display->setFont(NULL);
  display->fillScreen(0);

  // 白框
  display->drawRect(0, 0, PANEL_RES_X, PANEL_RES_Y, C(255, 255, 255));

  // 4 条彩条，各 26 列，正好铺满 128，方便看有没有错列/缺列
  display->fillRect(6, 10, 26, 34, C(255, 0, 0));
  display->fillRect(38, 10, 26, 34, C(0, 255, 0));
  display->fillRect(70, 10, 26, 34, C(0, 0, 255));
  display->fillRect(102, 10, 20, 34, C(255, 255, 255));

  // 纯白小块：亮度/供电最吃电流的地方，最容易暴露掉压
  display->fillRect(6, 48, 12, 8, C(255, 255, 255));

  display->setTextColor(C(255, 255, 255));
  display->setTextSize(1);
  display->setCursor(34, 50);
  display->print("128x64 STATIC");
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n[TEST] 128x64 static panel test");

  HUB75_I2S_CFG mxconfig(PANEL_RES_X, PANEL_RES_Y, PANEL_CHAIN);
  mxconfig.gpio.r1 = R1_PIN;
  mxconfig.gpio.g1 = G1_PIN;
  mxconfig.gpio.b1 = B1_PIN;
  mxconfig.gpio.r2 = R2_PIN;
  mxconfig.gpio.g2 = G2_PIN;
  mxconfig.gpio.b2 = B2_PIN;
  mxconfig.gpio.a  = A_PIN;
  mxconfig.gpio.b  = B_PIN;
  mxconfig.gpio.c  = C_PIN;
  mxconfig.gpio.d  = D_PIN;
  mxconfig.gpio.e  = E_PIN;
  mxconfig.gpio.lat = LAT_PIN;
  mxconfig.gpio.oe  = OE_PIN;
  mxconfig.gpio.clk = CLK_PIN;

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
  Serial.println("[OK] static frame drawn");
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
