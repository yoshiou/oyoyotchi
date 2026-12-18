// ====================================================================
//  タイトル画面  "Oyoyotchi the Groove Box"
//   起動 → 何も表示しない状態で BGM(デモ曲かユーザーソング)が始まる
//        → 小動物が右画面の右端の外から、BGMに乗ってはねながら入ってくる
//        → 全員が定位置(黄色の帯の HOMEX)に着いた瞬間に「キラーン」の効果音と一緒にロゴを出す
//        → 帯の小動物は GROOVE BOX と同じ踊り(drawBand)。A / START で GROOVE BOX へ。
//   入場の途中で A / START を押すと、すぐに全員を定位置にして、「キラーン」とロゴを出す(全員がそろったときと同じ演出)。もう一度押すと始まる。
//   左画面 = ロゴ(1行目 Oyoyotchi 大 / 2行目 the Groove Box 小。どちらも中央)、右画面 = バージョン・BGM・PRESS START
//   隠し機能(ドキュメントには書かない): タイトル画面で B → WIDE SHOOTER。L1+R1 長押しでタイトルへ戻る。
// ====================================================================
#define TL_VERSION   "0.1.0"
#define TL_USER_PCT  50          // ユーザーソングが保存されているとき、BGMにそちらを選ぶ確率(%)。残りはデモ曲
#define TL_ENTER_X   272         // 入場の出発点(右画面の右端 256 の外。キャラの幅 24 がまるごと外に出る位置)
#define TL_PX_BEAT   56          // 入場の速さ(1拍あたりのピクセル)
#define TL_BAND_H    16          // 黄色の帯の高さ(この上には文字を置かない)
static const char TL_L1[] = "Oyoyotchi";          // ロゴ 1行目(大きい文字。読みは「およよっち」)
static const char TL_L2[] = "the Groove Box";     // ロゴ 2行目(サブタイトル。小さい文字)

uint8_t tlPhase = 0;                  // 0=BGMの開始待ち(何も出さない) 1=入場中 2=ロゴ表示後
uint32_t tlT0 = 0, tlGo = 0, tlRev = 0, tlBm = 500, tlArrAll = 0;
uint32_t tlStartMs[10], tlDurMs[10];  // キャラごとの出発の遅れ / 歩く時間(ms)
int16_t tlSong = 0; uint8_t tlSfx = 0;

int tlPickSong() {                    // BGMにする曲の番号(0..NDEMO-1 = デモ / NDEMO+1+n = ユーザー n)
  static Song t; int us[NSLOT], nu = 0;
  for (int i = 0; i < NSLOT; i++) if (readSlot(i, t)) us[nu++] = i;
  if (nu > 0 && random(100) < TL_USER_PCT) return NDEMO + 1 + us[random(nu)];
  return (int)random(NDEMO);
}
void tlPlan() {                       // BGMが鳴り始めたとき: 拍の長さから、全員の出発と到着の時刻を決める
  uint32_t bm = 60000UL / (S.bpm < 40 ? 40 : S.bpm); if (bm < 300) bm = 300; if (bm > 600) bm = 600; tlBm = bm; tlArrAll = 0;
  for (int i = 0; i < NCH; i++) {
    tlStartMs[i] = (uint32_t)(NCH - 1 - i) * (bm / 2);                    // 右端のキャラから半拍ずつ遅れて出てくる
    tlDurMs[i] = (uint32_t)(TL_ENTER_X - HOMEX[i]) * bm / TL_PX_BEAT;
    if (tlStartMs[i] + tlDurMs[i] > tlArrAll) tlArrAll = tlStartMs[i] + tlDurMs[i];
  }
}
void tlMascotReset() {                // 帯の演出用の設定を GROOVE BOX と同じ状態に戻す
  for (int i = 0; i < NCH; i++) { chDx[i] = 0; chDy[i] = 0; } patLock = 255; bgOn = true;
}
void tlInit() {
  for (auto& q : pa) q.life = 0; emo = 0; for (int i = 0; i < 8; i++) { evSeen[i] = ev[i]; evTime[i] = 0; }
  for (int i = 0; i < NCH; i++) { chDx[i] = TL_ENTER_X - HOMEX[i]; chDy[i] = 0; }   // 全員、画面の外(右)から
  patLock = 0; bgOn = false; patStart = 0; fxStart = 0; fxMode = 0;                  // 入場中は振付なし(その場でノリノリ)・背景演出なし
  tlPhase = 0; tlT0 = millis(); tlGo = tlRev = 0; tlSfx = 0;
  setLayout(LAY_SINGLE); fxBypass = false;
  rec = false; gMetro = 0; gClick = 0; loopA = 1; loopB = 0; loopSync(); arpQt = arpQh; allOff();
  tlSong = (int16_t)tlPickSong(); static Song t; if (!songBuild(tlSong, t)) { tlSong = 0; buildDemo(t, 0); }
  uint8_t mv = S.vol[5]; gPlay = false; seqCmd = 2; delay(2); S = t; S.vol[5] = mv; gMute = 0; gSolo = 0; resetCursor();
  startPos = 0; seqCmd = 1;                                                           // BGM開始(曲の頭から)
}
void tlReveal(uint32_t now) {   // ロゴを出す(「キラーン」の音・斜めの光・星つき。ボタンで入場をとばしたときも同じ)
  tlPhase = 2; tlRev = now; tlSfx = 0; tlMascotReset(); patStart = 0; fxStart = now; fxMode = 4;   // 花火つき
}
void tlSparkle() {                    // 「キラーン」: 速い上りの音(キラッ)のあと、高い音が長く伸びる(ーン)。1フレーム(33ms)ごとに1段
  switch (tlSfx) {
    case 0: snd(2093, 2093, 90); break;                       // C7
    case 1: snd(2637, 2637, 90); break;                       // E7
    case 2: snd(3136, 3136, 90); break;                       // G7
    case 3: snd(4186, 4186, 520); snd(5274, 5274, 380); break;   // C8 を長く + E8 をきらめかせる
    case 4: snd(9000, 6000, 70, 1); break;                    // 最後に少しだけ高い砂のような粒
  }
  tlSfx++;
}
void tlStartGroove() {                // GROOVE BOX へ(タイトルの曲は gbInit が止める)
  tlMascotReset(); waitRel = true; cur = GB_IDX; setLayout(games[cur].lay); gTick = 0; fxBypass = false; gMute = 0; fxHold = 0;
  games[cur].init(); snd(600, 1200, 100);
}
void tlStartShooter() {               // 隠し機能: B で WIDE SHOOTER へ(タイトルの BGM は止める)
  tlMascotReset(); gPlay = false; seqCmd = 2; pushEv(4, 0, 0, 0, 0); gSolo = 0; gMetro = 0; waitRel = true;
  cur = SHOOTER_IDX; setLayout(games[cur].lay); gTick = 0; fxBypass = true; gMute = 0; fxHold = 0; games[cur].init(); snd(600, 1200, 100);
}
void tlUpdate() {
  uint32_t now = millis();
  if (pressed[0] & KB) { tlStartShooter(); return; }                // 入場の途中でも、ロゴが出たあとでも
  if (pressed[0] & (KA | KS)) {
    if (tlPhase == 2) { tlStartGroove(); return; }
    if (tlPhase == 0) { tlGo = now; tlPlan(); }                // BGMの開始を待たずに押された
    tlReveal(now); return;                                     // 入場をとばして、すぐロゴ(キラーン・光・星つき)
  }
  if (tlPhase == 0) {
    if (gPlay || now - tlT0 > 800) { tlGo = now; tlPhase = 1; tlPlan(); }   // 曲が鳴り始めたら入場を始める(0.8秒たっても鳴らなければ、鳴らないまま始める)
    else return;
  }
  if (tlPhase == 1) {
    uint32_t el = now - tlGo;
    float ph = gPlay ? ((gPos & 3) * 256 + gPhase) / 1024.0f : (float)(el % tlBm) / tlBm;   // 拍の中の位置 0..1(曲の位置に合わせる。曲が鳴っていなければ時計で代用)
    float f2 = ph * 2; f2 -= (int)f2; int hop = (int)(3.0f * sinf(f2 * 3.1416f) + 0.5f);   // 半拍ごとにぴょん
    for (int i = 0; i < NCH; i++) {
      if (el < tlStartMs[i]) { chDx[i] = TL_ENTER_X - HOMEX[i]; chDy[i] = 0; continue; }
      uint32_t w = el - tlStartMs[i];
      if (w >= tlDurMs[i]) { chDx[i] = 0; chDy[i] = 0; continue; }                         // 到着: 定位置
      chDx[i] = (int16_t)((TL_ENTER_X - HOMEX[i]) * (tlDurMs[i] - w) / tlDurMs[i]); chDy[i] = (chDx[i] > 0) ? -hop : 0;   // 定位置に着いた(0)ら、地面に立つ
    }
    if (el >= tlArrAll) tlReveal(now);                                                // 全員そろった瞬間
  }
  if (tlPhase == 2 && tlSfx < 5) tlSparkle();
}
// ---- 描画 ----
static void tlXor(Adafruit_SSD1306& d, int x0, int x1, int y0, int y1) {   // 範囲の白黒を反転(キラッと光が走る演出)
  uint8_t* b = d.getBuffer();
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (x >= 0 && x < 128) b[x + (y >> 3) * 128] ^= (uint8_t)(1 << (y & 7));
}
static void tlStar(Adafruit_SSD1306& d, int x, int y, int r) {             // 4方向にとがった星
  if (r < 1) { d.drawPixel(x, y, 1); return; }
  d.drawFastHLine(x - r, y, 2 * r + 1, 1); d.drawFastVLine(x, y - r, 2 * r + 1, 1);
  if (r >= 3) { d.drawPixel(x - 1, y - 1, 1); d.drawPixel(x + 1, y - 1, 1); d.drawPixel(x - 1, y + 1, 1); d.drawPixel(x + 1, y + 1, 1); }
}
const int TL_Y1 = 26, TL_Y2 = 46;      // ロゴ 1行目(高さ16) / 2行目(高さ8) の上端。帯(0..15)の下の 48px の中で、全体(約28px)を中央に
static void tlLogo(Adafruit_SSD1306& d) {
  int n1 = sizeof(TL_L1) - 1, n2 = sizeof(TL_L2) - 1;
  int w1 = (n1 - 1) * 6 * 2 + 4 * 2 + 1, w2 = n2 * 6 - 1;                  // 文字の幅(インクの幅)。1行目: 先頭の 'O' は左端の列から、末尾の 'i' は5列のうち中の3列(右に1列空く)なので 4列ぶん / 太字(1px ずらして2度描く)ぶん +1。2行目: 最後の文字の右の空き1列を除く
  d.setTextSize(2); d.setTextColor(1); d.setCursor((128 - w1) / 2, TL_Y1); d.print(TL_L1); d.setCursor((128 - w1) / 2 + 1, TL_Y1); d.print(TL_L1);
  d.setTextSize(1); d.setTextColor(1); d.setCursor((128 - w2) / 2, TL_Y2); d.print(TL_L2);
}
static void tlPanel(Adafruit_SSD1306& d, uint32_t now) {
  char b[24];
  d.setTextSize(2); d.setTextColor(1); snprintf(b, 24, "Ver %s", TL_VERSION); d.setCursor((128 - (int)strlen(b) * 12 + 2) / 2, 20); d.print(b);
  if (tlSong < NDEMO) snprintf(b, 24, "BGM:%.16s", DEMO[tlSong].name); else snprintf(b, 24, "BGM:USER %d", tlSong - NDEMO);
  prc(d, 40, 1, b);
  snprintf(b, 24, "SAMPLES %d", (int)NSMP); prc(d, 49, 1, b);
  if (now - tlRev > 600 && ((now / 500) & 1) == 0) prc(d, 57, 1, "PRESS A / START");
}
void tlDraw() {
  uint32_t now = millis(); cls(); drawBand(now);
  if (tlPhase == 2) {
    tlLogo(d1); tlPanel(d2, now);
    uint32_t t = now - tlRev;
    if (t < 520) { int xs = -14 + (int)(t * 160 / 520); for (int y = TL_Y1 - 2; y <= TL_Y2 + 9; y++) tlXor(d1, xs + (TL_Y2 + 9 - y) / 3, xs + 6 + (TL_Y2 + 9 - y) / 3, y, y); }   // 斜めの光が左から右へ
    if (t < 760) {                                                                                                        // 星がきらめく
      int k = (int)(t * 6 / 760); int r = (k <= 3) ? k : 6 - k; if (r > 4) r = 4;
      tlStar(d1, 112, 24, r); tlStar(d1, 18, 52, r > 1 ? r - 1 : r); tlStar(d1, 116, 56, r > 2 ? r - 2 : 1);
    }
  }
  flip();
}
