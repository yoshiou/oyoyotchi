// WIDE SHOOTER (1P)  効果音は snd() 経由で新シンセエンジンが鳴らす
//  GAME 1 : WIDE SHOOTER  (1P)
//  黄色領域(上16px)にHUD、青領域(y18〜63)に256x46のフィールド
// ====================================================================
const uint8_t SPR[][8] PROGMEM = {
  {0x40,0x60,0xF8,0xFE,0xFE,0xF8,0x60,0x40},  // 自機
  {0x3C,0x7E,0xDB,0xFF,0x7E,0x24,0x42,0x81},  // 敵A
  {0x7E,0xBD,0xFF,0xDB,0xFF,0x5A,0x81,0x42},  // 敵B(波)
  {0x18,0x3C,0x7E,0xDB,0xFF,0x7E,0x3C,0x18},  // 敵C(撃つ)
  {0x3C,0x42,0x99,0xA5,0xA5,0x99,0x42,0x3C}   // パワーアップ
};
void wBmp(int x, int y, uint8_t i) {
  d1.drawBitmap(x, y, SPR[i], 8, 8, 1);
  d2.drawBitmap(x - 128, y, SPR[i], 8, 8, 1);
}

En en[10]; Bl pb[24], eb[10]; Fx fx[8]; Star st[24];
int16_t sx, sy;
uint8_t sLives, sBombs, sWpn, sLvl, sFire, sBombFx;
uint16_t sInv, sSpawn, sOver;
uint32_t sScore, sHi = 0;

void addB(Bl* a, int n, int x, int y, int vx, int vy) {
  for (int i = 0; i < n; i++) if (!a[i].on) { a[i] = { true, (int16_t)x, (int16_t)y, (int8_t)vx, (int8_t)vy }; return; }
}
void addFx(int x, int y) { for (auto& f : fx) if (!f.t) { f.t = 1; f.x = x; f.y = y; return; } }

void shInit() {
  sx = 10; sy = 38; sLives = 3; sBombs = 2; sWpn = 1; sLvl = 1; sScore = 0;
  sInv = 60; sSpawn = 40; sOver = 0; sFire = 0; sBombFx = 0;
  memset(en, 0, sizeof en); memset(pb, 0, sizeof pb); memset(eb, 0, sizeof eb); memset(fx, 0, sizeof fx);
  for (auto& s : st) { s.x = random(256); s.y = random(18, 63); s.s = random(1, 4); }
}
void shHurt() {
  sLives--; sInv = 75; if (sWpn > 1) sWpn--;
  addFx(sx + 4, sy + 4); snd(300, 50, 300, 1);
  if (!sLives) { sOver = 1; if (sScore > sHi) sHi = sScore; snd(600, 80, 700, 0); }
}
void shUpdate() {
  gTick++;
  for (auto& s : st) { s.x -= s.s; if (s.x < 0) { s.x = 255; s.y = random(18, 63); } }
  for (auto& f : fx) if (f.t) { f.t++; if (f.t > 9) f.t = 0; }
  if (sBombFx) sBombFx--;
  if (sOver) { if (sOver < 60000) sOver++; if (sOver > 30 && (pressed[0] & (KA | KS))) shInit(); return; }

  if (held[0] & KU) sy -= 2;  if (held[0] & KD) sy += 2;
  if (held[0] & KL) sx -= 2;  if (held[0] & KR) sx += 2;
  sy = constrain(sy, 18, 55); sx = constrain(sx, 2, 200);

  if (sFire) sFire--;
  if ((held[0] & KA) && !sFire) {
    sFire = 6;
    if (sWpn == 1) addB(pb, 24, sx + 8, sy + 3, 6, 0);
    else { addB(pb, 24, sx + 8, sy + 1, 6, 0); addB(pb, 24, sx + 8, sy + 5, 6, 0); }
    if (sWpn >= 3) { addB(pb, 24, sx + 8, sy + 3, 5, -1); addB(pb, 24, sx + 8, sy + 3, 5, 1); }
    snd(2200, 900, 40);
  }
  if ((pressed[0] & KB) && sBombs) {
    sBombs--; sBombFx = 8; memset(eb, 0, sizeof eb);
    for (auto& e : en) if (e.on && e.t != 3) e.hp -= 8;
    snd(300, 40, 400, 1);
  }
  for (auto& b : pb) if (b.on) { b.x += b.vx; b.y += b.vy; if (b.x > 255 || b.y < 18 || b.y > 62) b.on = false; }
  for (auto& b : eb) if (b.on) {
    b.x += b.vx; b.y += b.vy; if (b.x < -4) b.on = false;
    else if (sInv == 0 && hit(b.x, b.y, 3, 3, sx + 2, sy + 2, 4, 4)) { b.on = false; shHurt(); }
  }
  if (sInv) sInv--;

  for (auto& e : en) if (e.on) {
    e.ph++;
    switch (e.t) {
      case 0: e.x -= (sLvl > 3 ? 2 : 1); break;
      case 1: e.x -= 1; e.y = e.by + (int)(sinf(e.ph * 0.12f) * 14); break;
      case 2: if (e.x > 170) e.x -= 1; e.y = e.by + (int)(sinf(e.ph * 0.07f) * 12);
              if (e.ph % 50 == 0) addB(eb, 10, e.x - 2, e.y + 3, -3, 0); break;
      case 3: e.x -= 1; break;
    }
    if (e.x < -8) { e.on = false; continue; }
    e.y = constrain(e.y, 18, 55);
    if (e.t == 3) {
      if (hit(e.x, e.y, 8, 8, sx, sy, 8, 8)) {
        e.on = false; sScore += 50; snd(600, 1400, 120);
        if (sWpn < 3) sWpn++; else sBombs++;
      }
      continue;
    }
    for (auto& b : pb) if (b.on && hit(b.x, b.y, 4, 2, e.x, e.y, 8, 8)) { b.on = false; e.hp--; snd(1200, 1200, 12); }
    if (e.hp <= 0) {
      sScore += (e.t == 0 ? 10 : e.t == 1 ? 20 : 50);
      addFx(e.x + 4, e.y + 4); snd(500, 80, 120, 1);
      if (e.t == 2) { e.t = 3; e.hp = 1; e.ph = 0; } else e.on = false;   // 砲台はパワーアップを落とす
    } else if (sInv == 0 && hit(sx + 1, sy + 1, 6, 6, e.x + 1, e.y + 1, 6, 6)) shHurt();
  }
  sLvl = 1 + sScore / 400;
  if (sSpawn) sSpawn--;
  else {
    for (auto& e : en) if (!e.on) {
      uint8_t r = random(100);
      uint8_t t = (sLvl >= 2 && r < 15) ? 2 : (r < 50 ? 1 : 0);
      e.on = true; e.t = t; e.ph = 0; e.x = 256; e.by = random(26, 48); e.y = e.by;
      e.hp = (t == 2) ? 6 : (t == 1 ? 2 : 1);
      break;
    }
    int base = 45 - sLvl * 4; if (base < 10) base = 10;
    sSpawn = base + random(0, 12);
  }
}
void shDraw() {
  static bool lastInv = false;
  cls();
  for (auto& s : st) wPix(s.x, s.y);
  for (auto& e : en) if (e.on) wBmp(e.x, e.y, e.t + 1);
  for (auto& b : pb) if (b.on) wRect(b.x, b.y, 4, 2);
  for (auto& b : eb) if (b.on) wRect(b.x, b.y, 3, 3);
  if (!sOver && (sInv == 0 || (gTick & 2))) { wBmp(sx, sy, 0); wPix(sx - 1 - (gTick & 1), sy + 3); }
  for (auto& f : fx) if (f.t) wCirc(f.x, f.y, f.t);
  bool iv = sBombFx & 1;
  if (iv != lastInv) { d1.invertDisplay(iv); d2.invertDisplay(iv); lastInv = iv; }
  char b[28];
  snprintf(b, 28, "SCORE %06lu", (unsigned long)sScore); pr(d1, 0, 0, 1, b);
  snprintf(b, 28, "LIFE %d BOMB %d W%d", sLives, sBombs, sWpn); pr(d1, 0, 8, 1, b);
  snprintf(b, 28, "HI %06lu  LV %d", (unsigned long)sHi, sLvl); pr(d2, 0, 0, 1, b);
  pr(d2, 0, 8, 1, "HOLD L+R: MENU");
  if (sOver) { prc(d1, 30, 2, "GAME OVER"); prc(d2, 30, 1, "PRESS A TO RETRY"); }
  flip();
}

