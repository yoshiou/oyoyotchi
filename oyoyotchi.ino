/*
  Oyoyotchi the Groove Box  (RP2040)
  ----------------------------------------------------------
  グルーヴボックス(4トラックシーケンサ / ライブパッド / プリセット音色 / FX / 歌声 / マスコット)
  環境: Arduino IDE + Earle Philhower版 arduino-pico
  ライブラリ: Adafruit SSD1306 / Adafruit GFX (I2S, EEPROMはコア同梱)
  フォルダ内の .ino / .h はすべて同じスケッチのタブとして扱われます。

  タイトル画面へ戻る: GROOVE BOX から L(GP6)+R(GP4) を0.8秒同時押し
*/
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <I2S.h>
#include <EEPROM.h>
#include "types.h"

#define I2C_HZ   400000UL   // 仕様書は100kHz推奨だが画面更新が遅すぎるため400kHz。プチ音が出るなら 200000UL に
#define SR       32000
#define NV       16
#define FRAME_MS 33
#define NG       3       // 項目数(0=タイトル 1=GROOVE BOX 2=隠し機能)
#define TITLE_IDX 0      // タイトル画面の項目番号
#define GB_IDX   1       // GROOVE BOX の項目番号
#define SHOOTER_IDX 2    // 隠し機能(タイトル画面で B)の項目番号

Adafruit_SSD1306 d1(128, 64, &Wire1, -1, I2C_HZ, I2C_HZ);   // Display1(左) I2C1
Adafruit_SSD1306 d2(128, 64, &Wire,  -1, I2C_HZ, I2C_HZ);   // Display2(右) I2C0
Adafruit_SSD1306* const DSP[2] = { &d1, &d2 };
TwoWire* const WR[2] = { &Wire1, &Wire };

I2S i2s(OUTPUT);
Song S;
// core0 <-> core1 共有
volatile uint8_t outStep = 15; uint8_t outStepBoot = 11; uint32_t volUntil = 0;   // 出力ボリューム 0..16(15=等倍。起動時は setup() で 11=-6dB。v29)/ 画面に VOL を出す期限(millis)
volatile bool gPlay = false, fxBypass = true, gAud = false, audBand = false;   // gAud=パターン試聴ループ中(EDIT/ARR) audBand=試聴で他トラックも鳴らす
volatile uint8_t audTrk = 0, audPat = 0, audBar = 0;                                 // 試聴するトラック(0-3)・パターン番号・コード/移調を借りる小節
extern volatile bool spOn;                                                          // SONGページで試聴中(b1_audio.ino)
volatile uint8_t gPos = 0, gPhase = 0, seqCmd = 0, gMute = 0, gSolo = 0, gMetro = 0, fxHold = 0;
volatile uint8_t fxRemote = 0; uint8_t remPadHeld = 0; uint32_t remLast = 0;       // 遠隔操作(be_remote.ino): 遠隔のライブFX(パッドのビット) / 遠隔で押しているパッド / 最後の Q/T/P の時刻
volatile uint16_t ev[8];
volatile uint8_t eqT[64], eqD[64], eqH = 0, eqL = 0;
volatile uint16_t eqA[64], eqB[64], eqC[64];
// ---- ARPEGGIATOR (core0が設定 / core1が発音) ----
volatile uint8_t arpOn = 0, arpMode = 0, arpRate = 4, arpOct = 1, arpGate = 2, arpLatch = 0;   // ON / モード(UP,DOWN,UP-DN,ORDER,RANDOM) / 速さ(1/4..1/32T) / オクターブ数 / ゲート / ラッチ
volatile uint8_t arpQn[8], arpQp[8], arpQh = 0, arpQt = 0;                              // REC用: グリッドに乗って鳴ったアルペジオの音 (core1 -> core0)
// ---- WAV書き出し(レンダー): core1が生成した音をリングバッファ経由でcore0がUSBへ送る ----
#define RBUF 16384                     // リングバッファ(サンプル数。2の累乗)
#define RCH  4096                      // USBへ送る1チャンクのサンプル数
int16_t rbuf[RBUF];
volatile uint8_t  rMode = 0;           // 0=通常 1=開始要求 2=レンダー中(core1が生成) 3=生成完了(送信待ち)
volatile uint32_t rHead = 0, rTail = 0, rDone = 0;   // 書込数 / 読出数 / 生成サンプル数 (単調増加)
volatile uint16_t rLoops = 1;          // 曲を何周レンダーするか
volatile uint32_t rTailN = 0;          // 曲の後ろに足す余韻(サンプル数)
void renderPoll(); void renderAbort(const char* why); void renderUi(); void drawRender();

#include "tables.h"
#include "samples.h"   // WAV -> tools/wav2h.py で生成

// ===== 入力 =====
const uint8_t PIN16[16] = { 9,12,11,10,26,27,14,15,13,8,25,24,6,4,7,5 };   // bit0..15 = KU KD KL KR KA KB KX KY KS KSE KMI KPL KL1 KR1 KZL KZR
const uint16_t REPM = KU | KD | KL | KR | KMI | KPL;
extern const int gbIdx; const int gbIdx = GB_IDX;                  // テスト用: GROOVE BOX の項目番号(ホストテストは項目の並びが変わっても動くように、番号を直書きしない)
Layout layout = LAY_SINGLE;
uint16_t held16 = 0, pAcc = 0, rAcc = 0, held[2], pressed[2], prevH[2];
uint32_t rawS = 0, lastCh[16], nextRep[16], exitT = 0, gTick = 0;
bool wantMenu = false, waitRel = false;
int cur = -1, sel = 0;
float bat = 0;

void setLayout(Layout l) {
  layout = l; d1.setRotation(l == LAY_FACING ? 1 : 0); d2.setRotation(l == LAY_FACING ? 3 : 0);
  for (int i = 0; i < 2; i++) held[i] = prevH[i] = pressed[i] = 0;
}
static inline bool on(uint32_t r, uint8_t p) { return (r >> p) & 1; }

void pollInput() {
  uint32_t now = millis(); uint16_t dn = 0, up = 0; const uint16_t repM = REPM | ((cur != GB_IDX) ? (KZL | KZR) : 0);   // GROOVE BOX 以外の画面では ZL/ZR も長押しで連続(音量用)
  for (int i = 0; i < 16; i++) {
    uint8_t p = PIN16[i]; bool v = !digitalRead(p), s = on(rawS, p);
    if (v != s && now - lastCh[i] >= 8) {
      lastCh[i] = now;
      if (v) { rawS |= 1UL << p; dn |= 1 << i; nextRep[i] = now + 380; } else { rawS &= ~(1UL << p); up |= 1 << i; }
    } else if (v && s && ((repM >> i) & 1) && now >= nextRep[i]) { nextRep[i] = now + 85; rAcc |= 1 << i; }
  }
  held16 = (held16 | dn) & ~up; pAcc |= dn;
  if (cur != GB_IDX) {                                                              // GROOVE BOX 以外(タイトルなど): ZL=音量を下げる / ZR=上げる(どのレイアウトでも ZL/ZR は未割り当て。GROOVE BOXでは別の使い方なのでここは通らない)
    uint16_t ev = (dn | rAcc) & (KZL | KZR);
    if (ev && !waitRel) { if (ev & KZL) volStep(-1); if (ev & KZR) volStep(1); }
    pAcc = rAcc = 0;                                                                // GROOVE BOX 以外の画面は pressed[] を使うので、pAcc/rAcc は溜めない
  }
  uint32_t r = rawS; uint16_t h0 = 0, h1 = 0;
  #define M(h,pin,bit) if (on(r,pin)) h |= (bit)
  if (layout == LAY_SINGLE) { M(h0,9,KU); M(h0,12,KD); M(h0,11,KL); M(h0,10,KR); M(h0,26,KA); M(h0,27,KB); M(h0,14,KX); M(h0,15,KY); M(h0,13,KS); }
  else if (layout == LAY_FACING) {
    M(h0,10,KU); M(h0,11,KD); M(h0,9,KL); M(h0,12,KR); M(h0,25,KA); M(h0,8,KB);
    M(h1,15,KU); M(h1,26,KD); M(h1,27,KL); M(h1,14,KR); M(h1,24,KA); M(h1,13,KB);
  } else {
    M(h0,9,KU); M(h0,12,KD); M(h0,11,KL); M(h0,10,KR); M(h0,8,KA); M(h0,25,KB);
    M(h1,14,KU); M(h1,27,KD); M(h1,15,KL); M(h1,26,KR); M(h1,24,KA); M(h1,13,KB);
  }
  #undef M
  if (waitRel) { if (!rawS) waitRel = false; pAcc = rAcc = 0; dn = up = 0; pressed[0] = pressed[1] = 0; prevH[0] = h0; prevH[1] = h1; }
  else { pressed[0] |= h0 & ~prevH[0]; pressed[1] |= h1 & ~prevH[1]; prevH[0] = h0; prevH[1] = h1; }
  held[0] = h0; held[1] = h1;
  if (on(r, 6) && on(r, 4)) { if (!exitT) exitT = now; else if (now - exitT > 800) { exitT = 0; wantMenu = true; } } else exitT = 0;
  if (cur == GB_IDX) gbPoll(dn, up);
}

// ===== 描画ヘルパー =====
void cls() { d1.clearDisplay(); d2.clearDisplay(); }
void txt(Adafruit_SSD1306& d, int x, int y, uint8_t sz, const char* s, uint16_t col) { d.setTextSize(sz); d.setTextColor(col); d.setCursor(x, y); d.print(s); }
void pr(Adafruit_SSD1306& d, int x, int y, uint8_t sz, const char* s) { txt(d, x, y, sz, s, 1); }
void prc(Adafruit_SSD1306& d, int y, uint8_t sz, const char* s) { int w = strlen(s) * 6 * sz; pr(d, (d.width() - w) / 2, y, sz, s); }
void wRect(int x, int y, int w, int h) { d1.fillRect(x, y, w, h, 1); d2.fillRect(x - 128, y, w, h, 1); }
void wBox(int x, int y, int w, int h)  { d1.drawRect(x, y, w, h, 1); d2.drawRect(x - 128, y, w, h, 1); }
void wPix(int x, int y)                { d1.drawPixel(x, y, 1);      d2.drawPixel(x - 128, y, 1); }
void wCirc(int x, int y, int r)        { d1.drawCircle(x, y, r, 1);  d2.drawCircle(x - 128, y, r, 1); }
static inline bool hit(int ax,int ay,int aw,int ah,int bx,int by,int bw,int bh) { return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah; }

// 差分転送: 変化のあったページ(8px行)だけをI2Cで送る → 高速 & パッド反応が良い
uint8_t shadow[2][1024];
void flushOne(int i) {
  Adafruit_SSD1306& d = *DSP[i]; TwoWire& w = *WR[i]; uint8_t* buf = d.getBuffer();
  for (int pg = 0; pg < 8; pg++) {
    uint8_t* a = buf + pg * 128; uint8_t* b = &shadow[i][pg * 128];
    if (!memcmp(a, b, 128)) continue;
    memcpy(b, a, 128);
    d.ssd1306_command(0x22); d.ssd1306_command(pg); d.ssd1306_command(pg);
    d.ssd1306_command(0x21); d.ssd1306_command(0); d.ssd1306_command(127);
    for (int x = 0; x < 128; x += 16) { w.beginTransmission(0x3C); w.write((uint8_t)0x40); w.write(a + x, 16); w.endTransmission(); }
    pollInput();
  }
}
bool battLow();
void lowBattIcon();
void volOverlay() {                                                                  // 音量を変えた直後の約1.2秒、1画面目の一番下に VOL と目盛りを重ねる(どの画面でも共通)
  int W = d1.width(), H = d1.height(); char b[12]; snprintf(b, 12, "VOL %d", (int)outStep);
  d1.fillRect(0, H - 10, W, 10, 0); d1.drawFastHLine(0, H - 10, W, 1); txt(d1, 2, H - 8, 1, b, 1);
  int x0 = 40, w = W - x0 - 3; d1.drawRect(x0, H - 8, w, 6, 1); d1.fillRect(x0 + 1, H - 7, (int)outStep * (w - 2) / 16, 4, 1);
}
void flip() { if (cur >= 0 && battLow()) lowBattIcon(); if (millis() < volUntil) volOverlay(); flushOne(0); flushOne(1); }

// ===== バッテリー =====
float batV() { return bat / 4095.0f * 3.3f * 2.0f; }
bool usbOn() { return batV() >= 4.40f; }          // ★測定点がUSB給電時に4.4V超へ上がる配線の場合のみ検出可能
int batPct() {
  static const float V[9] = {3.30f,3.50f,3.60f,3.70f,3.80f,3.90f,4.00f,4.10f,4.20f};
  static const uint8_t P[9] = {0,5,12,25,45,62,78,90,100};
  float v = batV(); if (v <= V[0]) return 0;
  for (int i = 1; i < 9; i++) if (v <= V[i]) return P[i-1] + (int)((v - V[i-1]) * (P[i] - P[i-1]) / (V[i] - V[i-1]));
  return 100;
}
void drawBatt(Adafruit_SSD1306& d, int x, int y) {   // 19x8px
  if (usbOn()) {                                       // USBプラグ
    d.drawFastHLine(x, y + 3, 4, 1); d.drawRect(x + 4, y, 9, 7, 1);
    d.drawFastHLine(x + 13, y + 2, 5, 1); d.drawFastHLine(x + 13, y + 4, 5, 1);
  } else {                                             // 5段階
    int lv = (batPct() + 10) / 20; d.drawRect(x, y, 17, 8, 1); d.fillRect(x + 17, y + 2, 2, 4, 1);
    for (int i = 0; i < lv; i++) d.fillRect(x + 2 + i * 3, y + 2, 2, 4, 1);
  }
}
bool battLow() {                       // 20%以下で表示 / 25%以上で消える(ヒステリシス) / USB給電中は出さない
  static bool low = false; int p = batPct();
  if (usbOn()) low = false; else if (p <= 20) low = true; else if (p >= 25) low = false;
  return low;
}
void lowBattIcon() {                   // 右画面の右上(物理向き固定)。10%未満は点滅
  if (batPct() < 10 && (millis() & 512)) return;
  uint8_t r = d2.getRotation(); d2.setRotation(0); d2.fillRect(105, 0, 23, 10, 0); drawBatt(d2, 107, 1); d2.setRotation(r);
}
void drawBattText(Adafruit_SSD1306& d, int x, int y) { char b[8]; if (usbOn()) strcpy(b, "USB"); else snprintf(b, 8, "%d%%", batPct()); pr(d, x, y, 1, b); }

// ===== 画面の切り替え表 =====
void tlInit(); void tlUpdate(); void tlDraw(); void shInit(); void shUpdate(); void shDraw();
const Game games[NG] = {
  { "Oyoyotchi",     "TITLE",            "",                                                          LAY_SINGLE, tlInit, tlUpdate, tlDraw },
  { "GROOVE BOX",    "MUSIC  1-2P",      "4-track sequencer,\nlive pads, FX and\n8 demo songs!",    LAY_SINGLE, gbInit, gbUpdate, gbDraw },
  { "WIDE SHOOTER",  "1P  SOLO",         "Shoot-em-up across\nBOTH screens!\nA:shot  B:bomb",       LAY_SINGLE, shInit, shUpdate, shDraw },   // 隠し機能(一覧には出ない)
};
extern const int shooterIdx; const int shooterIdx = SHOOTER_IDX;                          // テスト用

uint32_t lastT = 0;
void setup() {
  // ★ 先にI2C+ディスプレイを初期化 → その後でボタンのpinMode (GP14/15の衝突回避)
  Wire1.setSDA(2); Wire1.setSCL(3); Wire.setSDA(0); Wire.setSCL(1);
  Wire1.begin(); Wire.begin(); Wire.setClock(I2C_HZ); Wire1.setClock(I2C_HZ);
  d1.begin(SSD1306_SWITCHCAPVCC, 0x3C); d2.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  d1.clearDisplay(); d2.clearDisplay(); d1.display(); d2.display(); memset(shadow, 0, sizeof shadow);
  for (int i = 0; i < 16; i++) pinMode(PIN16[i], INPUT_PULLUP);
  analogReadResolution(12); bat = analogRead(A2);
  randomSeed(micros() ^ (analogRead(A2) << 8));
  EEPROM.begin(4096); eepromFix(); Serial.begin(115200);
  S.vol[5] = 6; outStep = outStepBoot; loadDemo(0); setLayout(LAY_SINGLE); lastT = millis();                 // 出力ボリュームは起動時 11(=-6dB。今までの初期値の半分の音量)
  cur = TITLE_IDX; fxBypass = false; games[cur].init();                                          // 起動 → タイトル画面(起動音はタイトルの演出に任せる)
}
void loop() {
  pollInput(); usbPoll(); renderPoll(); remPoll();
  uint32_t now = millis();
  static uint32_t bt = 0; if (now - bt > 40) { bt = now; bat += ((float)analogRead(A2) - bat) * 0.06f; }
  int steps = (now - lastT) / FRAME_MS; if (steps < 1) return;
  if (steps > 3) { steps = 3; lastT = now; } else lastT += steps * FRAME_MS;
  if (wantMenu) {
    wantMenu = false;
    renderAbort("CANCEL");
    if (cur == GB_IDX || cur == SHOOTER_IDX) { if (spOn) spStop(); d1.invertDisplay(false); d2.invertDisplay(false); gPlay = false; seqCmd = 2; fxHold = 0; gMute = 0; fxBypass = true;
                    pushEv(4, 0, 0, 0, 0); gSolo = 0; gMetro = 0; waitRel = true; cur = TITLE_IDX; setLayout(LAY_SINGLE); fxBypass = false; games[cur].init(); }   // GROOVE BOX / 隠し機能 → タイトル画面へ(タイトルの曲を新しく選び直す)
  }
  for (int s = 0; s < steps; s++) { games[cur].upd(); pressed[0] = pressed[1] = 0; }
  games[cur].drw();
}
