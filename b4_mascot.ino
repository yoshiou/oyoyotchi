// ====================================================================
//  黄色領域(2画面つなげて256x16)に住むマスコットと仲間たち  ★感情パラメータ emo(0-1) 搭載
//   演奏イベント ev[] が emo を押し上げ、時間とともに減衰。曲の密度で落ち着く高さが変わる。
//   emoが高いほど: 動きが大きくなり、スピン/入れ替わり等の派手な振付や背景演出(花吹雪/流星群/噴火/花火)が出る。
//   キャラは一度 24x16 のキャンバスに描いてから、拡大縮小/反転/移動しつつ世界座標へ転写(画面またぎOK)。
//   ev: 0=キック 1=スネア系 2=ハット系 3=ベース 4=コード 5=リード 6=ライブ鍵盤 7=ライブドラム
// ====================================================================
struct Pa { float x, y, vx, vy; uint8_t type, life; };   // 0花びら 1流星 2溶岩 3火花 4音符
Pa pa[40]; GFXcanvas1 cv(24, 16);
uint16_t evSeen[8]; uint32_t evTime[8], lastBand = 0, patStart = 0, patDur = 2000, fxStart = 0;
float emo = 0; uint8_t pat = 0, fxMode = 0, volX = 0;
const float EVADD[8] = {0.012f, 0.015f, 0.006f, 0.010f, 0.020f, 0.020f, 0.040f, 0.030f};
const uint8_t NCH = 10;
int16_t chDx[10]; int8_t chDy[10]; uint8_t patLock = 255; bool bgOn = true;   // タイトル画面の演出用(通常は 0 / 255=振付は自動 / true)。chDx,chDy=各キャラの位置のずらし patLock=振付を固定 bgOn=背景演出(花吹雪など)
const int16_t HOMEX[10] = {12, 38, 64, 90, 116, 140, 166, 192, 218, 244};
const uint8_t CHT[10]   = { 4,  1,  0,  2,   5,   3,   4,   1,   2,   5};   // 0主人公 1うさぎ 2小鳥 3かえる 4花 5きのこ

float lvl(int i, uint32_t now, uint32_t dur) { uint32_t dt = now - evTime[i]; return dt >= dur ? 0.0f : 1.0f - (float)dt / dur; }
void addPa(float x, float y, float vx, float vy, uint8_t type, uint8_t life) {
  for (auto& p : pa) if (!p.life) { p.x = x; p.y = y; p.vx = vx; p.vy = vy; p.type = type; p.life = life; return; }
}

// ---- キャラ(キャンバス座標 cx=12, 足元 y=15) ----
void mascot(Adafruit_GFX& d, int cx, bool mouth, float arms, bool blink, bool happy) {
  int by = 15, bx = cx;
  d.fillTriangle(bx - 5, by - 9, bx - 4, by - 14, bx - 1, by - 11, 1); d.fillTriangle(bx + 5, by - 9, bx + 4, by - 14, bx + 1, by - 11, 1);
  d.fillCircle(bx, by - 6, 5, 1);
  if (happy) { d.drawFastHLine(bx - 4, by - 6, 3, 0); d.drawPixel(bx - 3, by - 7, 0); d.drawFastHLine(bx + 2, by - 6, 3, 0); d.drawPixel(bx + 3, by - 7, 0); }
  else if (blink) { d.drawFastHLine(bx - 3, by - 7, 2, 0); d.drawFastHLine(bx + 2, by - 7, 2, 0); }
  else { d.fillRect(bx - 3, by - 8, 1, 2, 0); d.fillRect(bx + 3, by - 8, 1, 2, 0); }
  if (mouth) d.fillRect(bx - 1, by - 5, 3, 2, 0); else d.drawFastHLine(bx - 1, by - 4, 3, 0);
  int ay = by - 5 - (int)(arms * 5.0f);
  d.drawLine(bx - 5, by - 5, bx - 9, ay, 1); d.drawLine(bx + 5, by - 5, bx + 9, ay, 1);
  d.fillRect(bx - 3, by, 2, 1, 1); d.fillRect(bx + 2, by, 2, 1, 1);
}
void bunny(Adafruit_GFX& d, int cx, bool earUp) {
  int by = 15, e = earUp ? 5 : 3;
  d.fillCircle(cx, by - 3, 3, 1); d.fillCircle(cx + 1, by - 7, 2, 1);
  d.fillRect(cx - 1, by - 8 - e, 1, e, 1); d.fillRect(cx + 2, by - 8 - e, 1, e, 1); d.drawPixel(cx + 2, by - 7, 0); d.fillCircle(cx - 3, by - 2, 1, 1);
}
void bird(Adafruit_GFX& d, int cx, bool beak, int wing) {
  int by = 15; d.fillCircle(cx, by - 6, 4, 1);
  if (beak) { d.fillTriangle(cx - 4, by - 7, cx - 8, by - 8, cx - 4, by - 6, 1); d.fillTriangle(cx - 4, by - 5, cx - 8, by - 4, cx - 4, by - 6, 1); }
  else d.fillTriangle(cx - 4, by - 7, cx - 8, by - 6, cx - 4, by - 5, 1);
  d.drawPixel(cx - 1, by - 8, 0); d.drawLine(cx - 1, by - 6, cx + 2, by - 4 + wing, 0);
  d.drawLine(cx + 4, by - 7, cx + 8, by - 9, 1); d.drawLine(cx + 4, by - 6, cx + 9, by - 6, 1);
  d.drawFastVLine(cx - 1, by - 2, 2, 1); d.drawFastVLine(cx + 1, by - 2, 2, 1);
}
void frog(Adafruit_GFX& d, int cx, bool croak) {
  int by = 15; d.fillRoundRect(cx - 6, by - 7, 13, 7, 3, 1); d.fillCircle(cx - 4, by - 8, 2, 1); d.fillCircle(cx + 4, by - 8, 2, 1);
  d.drawPixel(cx - 4, by - 8, 0); d.drawPixel(cx + 4, by - 8, 0);
  if (croak) d.fillRect(cx - 3, by - 4, 7, 2, 0); else d.drawFastHLine(cx - 3, by - 3, 7, 0);
}
void flower(Adafruit_GFX& d, int cx, int sway, bool bloom) {
  int hx = cx + sway, hy = 5, r = bloom ? 2 : 1;
  d.drawLine(cx, 15, hx, hy + 2, 1); d.drawLine(cx, 11, cx + 3, 9, 1);
  d.fillCircle(hx - 2, hy, r, 1); d.fillCircle(hx + 2, hy, r, 1); d.fillCircle(hx, hy - 2, r, 1); d.fillCircle(hx, hy + 2, r, 1); d.drawPixel(hx, hy, 0);
}
void mushroom(Adafruit_GFX& d, int cx, int sq) {
  int cy = 9 + sq; d.fillCircle(cx, cy, 5, 1); d.fillRect(cx - 6, cy + 1, 13, 7, 0); d.drawFastHLine(cx - 5, cy, 11, 1);
  d.fillRect(cx - 2, cy + 1, 5, 15 - cy, 1); d.drawPixel(cx - 2, cy - 3, 0); d.drawPixel(cx + 2, cy - 2, 0);
}
void blit(int cxw, int oy, int sc) {   // キャンバス -> 世界座標 (sc: 横倍率 -256..256 / 負で反転)
  for (int y = 0; y < 16; y++) { int wy = y + oy; if (wy < 0 || wy > 15) continue;
    for (int x = 0; x < 24; x++) if (cv.getPixel(x, y)) wPix(cxw + (((x - 12) * sc) >> 8), wy); }
}

// ---- 背景演出 ----
void bgFx(uint32_t now) {
  if (now - fxStart > (fxMode == 3 ? 4200u : 7000u + (uint32_t)random(3000))) {          // 演出の切替
    fxStart = now; uint8_t r = random(100);
    if (!gPlay || emo < 0.15f) fxMode = (r < 30) ? 1 : 0;
    else if (emo < 0.45f) fxMode = (r < 65) ? 1 : (r < 80 ? 2 : 0);
    else if (emo < 0.75f) fxMode = (r < 40) ? 2 : (r < 80 ? 1 : 3);
    else fxMode = (r < 45) ? 3 : (r < 80 ? 2 : 4);
    if (fxMode == 3) volX = 170 + random(0, 70);
  }
  if (fxMode == 1 && random(100) < 18 + emo * 50) addPa(random(0, 256), -1, 0.5f + random(10) * 0.08f, 0.35f + random(5) * 0.06f, 0, 255);
  if (fxMode == 2 && random(100) < 10 + emo * 25) addPa(random(40, 300), -1, -2.6f, 1.3f, 1, 255);
  if (fxMode == 3) {                                   // 噴火: 山の輪郭 + 溶岩
    int v = volX;
    d1.drawLine(v - 18, 15, v - 4, 7, 1); d1.drawLine(v + 18, 15, v + 4, 7, 1); d1.drawLine(v - 4, 7, v + 4, 7, 1);
    d2.drawLine(v - 146, 15, v - 132, 7, 1); d2.drawLine(v - 110, 15, v - 124, 7, 1); d2.drawLine(v - 132, 7, v - 124, 7, 1);
    for (int k = 0; k < 2; k++) addPa(volX, 7, (random(-12, 13)) * 0.1f, -2.6f - random(10) * 0.1f, 2, 200);
  }
  if (fxMode == 4 && random(100) < 9) { float fx0 = random(20, 236), fy0 = random(3, 9); for (int k = 0; k < 10; k++) { float a = k * 0.628f; addPa(fx0, fy0, cosf(a) * 1.3f, sinf(a) * 0.9f, 3, 16); } }
  for (auto& q : pa) if (q.life && q.type < 4) {
    q.x += q.vx; q.y += q.vy;
    if (q.type == 0) { q.x += sinf(q.y * 0.8f + q.x * 0.1f) * 0.3f; wRect((int)q.x, (int)q.y, 2, 1); }
    else if (q.type == 1) { wPix((int)q.x, (int)q.y); wPix((int)(q.x + 2), (int)(q.y - 1)); wPix((int)(q.x + 4), (int)(q.y - 2)); wPix((int)(q.x + 6), (int)(q.y - 3)); }
    else if (q.type == 2) { q.vy += 0.22f; wRect((int)q.x, (int)q.y, 2, 2); }
    else { q.vy += 0.05f; wPix((int)q.x, (int)q.y); if (q.life) q.life--; }
    if (q.y > 15 || q.y < -6 || q.x < -8 || q.x > 264 || (q.type == 3 && !q.life)) q.life = 0;
  }
}

void drawBand(uint32_t now) {
  float dt = (now - lastBand) / 1000.0f; if (dt > 0.2f) dt = 0.2f; lastBand = now;
  for (int i = 0; i < 8; i++) { uint16_t e = ev[i]; if (e != evSeen[i]) { evSeen[i] = e; evTime[i] = now; emo += EVADD[i];
      if ((i == 5 || i == 6) && bgOn) addPa(HOMEX[3] - 8 + random(-3, 4), 12, 0, -0.9f, 4, 40); } }   // (bgOn=false のタイトルの入場中は、音符も出さない)
  emo -= emo * dt * 0.25f + dt * (gPlay ? 0.01f : 0.05f);
  float fl = gPlay ? 0.08f : 0.0f; if (emo < fl) emo = fl; if (emo > 1) emo = 1;

  if (now - patStart > patDur) {                       // 振付の選択 (emoが高いほど派手)
    patStart = now; patDur = 1800 + random(1400); uint8_t r = random(100);
    if (emo < 0.2f) pat = r < 55 ? 0 : 1;
    else if (emo < 0.45f) pat = r < 25 ? 0 : (r < 50 ? 1 : (r < 75 ? 2 : 3));
    else if (emo < 0.7f) pat = r < 15 ? 1 : (r < 35 ? 2 : (r < 55 ? 3 : (r < 80 ? 4 : 6)));
    else pat = r < 10 ? 3 : (r < 35 ? 4 : (r < 65 ? 5 : (r < 85 ? 6 : 2)));
  }
  if (patLock != 255) pat = patLock;
  float p = (float)(now - patStart) / patDur; if (p > 1) p = 1;
  float kick = fmaxf(lvl(0, now, 260), lvl(7, now, 200) * 0.7f), sn = lvl(1, now, 200), hat = lvl(2, now, 130), bas = lvl(3, now, 220);
  float chd = lvl(4, now, 450), led = fmaxf(lvl(5, now, 220), lvl(6, now, 220));
  float amp = 0.5f + emo, go = (p < 0.5f) ? p * 2 : 2 - 2 * p; go = go * go * (3 - 2 * go);

  if (bgOn) bgFx(now);
  for (int i = 0; i < NCH; i++) {
    float ox = 0, oy = 0; int sc = 256; uint8_t t = CHT[i];
    switch (pat) {
      case 1: { float s = sinf(p * 6.2832f); ox = (8 + 18 * emo) * s; sc = (cosf(p * 6.2832f) >= 0) ? 256 : -256; } break;          // みんなで左右に行進
      case 2: ox = (8 + 16 * emo) * sinf(p * 12.566f + i * 0.7f); sc = (cosf(p * 12.566f + i * 0.7f) >= 0) ? 256 : -256; break;     // ウェーブでスライド
      case 3: oy = -(2 + 5 * emo) * fmaxf(0, sinf(p * 18.85f - i * 0.6f)); break;                                                   // ジャンプのウェーブ
      case 4: { int j = i ^ 1; ox = (HOMEX[j] - HOMEX[i]) * go; oy = -5 * sinf(go * 3.1416f); sc = (HOMEX[j] > HOMEX[i]) ? 256 : -256; } break;   // ペアで入れ替わり
      case 5: { float c = cosf(p * 18.85f + i * 0.5f); sc = (int)(c * 256); oy = -(1 + 3 * emo) * fabsf(sinf(p * 18.85f + i * 0.5f)); } break;  // スピン
      case 6: { int j = (i + 1) % NCH; ox = (HOMEX[j] - HOMEX[i]) * go; oy = -4 * sinf(go * 3.1416f); sc = (HOMEX[j] >= HOMEX[i]) ? 256 : -256; } break; // 全員で席替え
    }
    bool beat = (now / 220 + i) & 1;
    cv.fillScreen(0);
    switch (t) {
      case 0: oy -= kick * 2.0f * amp; mascot(cv, 12, led > 0.05f || (emo > 0.85f && beat), fmaxf(sn, emo * 0.7f * (beat ? 1.0f : 0.4f)), (now % 3200) < 140, emo > 0.6f); break;
      case 1: oy -= sn * 3.0f * amp; bunny(cv, 12, sn > 0.1f || emo > 0.5f); break;
      case 2: bird(cv, 12, led > 0.05f, (int)(hat * 3)); break;
      case 3: oy -= kick * 2.0f; frog(cv, 12, bas > 0.1f); break;
      case 4: flower(cv, 12, (int)(2 * sinf(now * 0.004f + i)), chd > 0.3f || emo > 0.6f); break;
      default: mushroom(cv, 12, hat > 0.3f ? 1 : 0); break;
    }
    blit(HOMEX[i] + chDx[i] + (int)ox, (int)oy + chDy[i], sc);
  }
  for (auto& q : pa) if (q.life && q.type == 4) {      // 音符
    q.x += q.vx; q.y += q.vy; if (q.life) q.life--; if (q.y < -4) q.life = 0;
    wRect((int)q.x - 1, (int)q.y, 3, 2); wRect((int)q.x + 1, (int)q.y - 4, 1, 4); wPix((int)q.x + 2, (int)q.y - 4);
  }
}
