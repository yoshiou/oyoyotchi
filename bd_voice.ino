// ====================================================================
//  VOICE ページ: 歌声の設定(ON/OFF・プリセット・声のパラメータ) と 歌詞エディタ(五十音表から選んで入力)
//   声のパラメータ: GENDER(声の高低感) BRIGHT(明るさ) BREATH(息) VIBRATO/VIB RATE(ビブラート) GLIDE(音のつなぎ) ATTACK/RELEASE(立ち上がり/余韻)
//                   CONSNT(子音の強さ) ROUGH(ざらつき) OCTAVE(歌う高さの移動) VOLUME
//   歌詞エディタ: U/D/L/R=かなを選ぶ A=入力(試し聴き) B=1つ消す X=ー Y=、(休み) ZL/ZR=入力位置 SELECT=戻る。START=再生は常に効く
// ====================================================================
#define MC(c, v) ((c) * 5 + (v))
#define NKROW 27
const char* const KRL[NKROW] = { "A", "KA", "SA", "TA", "NA", "HA", "MA", "YA", "RA", "WA", "GA", "ZA", "DA", "BA", "PA", "KY", "GY", "SH", "JA", "CH", "NY", "HY", "BY", "PY", "MY", "RY", "--" };
const KCell KROWS[NKROW][5] = {
  { { "あ", MC(0, 0) }, { "い", MC(0, 1) }, { "う", MC(0, 2) }, { "え", MC(0, 3) }, { "お", MC(0, 4) } },
  { { "か", MC(1, 0) }, { "き", MC(1, 1) }, { "く", MC(1, 2) }, { "け", MC(1, 3) }, { "こ", MC(1, 4) } },
  { { "さ", MC(3, 0) }, { "し", MC(17, 1) }, { "す", MC(3, 2) }, { "せ", MC(3, 3) }, { "そ", MC(3, 4) } },
  { { "た", MC(5, 0) }, { "ち", MC(19, 1) }, { "つ", MC(26, 2) }, { "て", MC(5, 3) }, { "と", MC(5, 4) } },
  { { "な", MC(7, 0) }, { "に", MC(7, 1) }, { "ぬ", MC(7, 2) }, { "ね", MC(7, 3) }, { "の", MC(7, 4) } },
  { { "は", MC(8, 0) }, { "ひ", MC(8, 1) }, { "ふ", MC(27, 2) }, { "へ", MC(8, 3) }, { "ほ", MC(8, 4) } },
  { { "ま", MC(11, 0) }, { "み", MC(11, 1) }, { "む", MC(11, 2) }, { "め", MC(11, 3) }, { "も", MC(11, 4) } },
  { { "や", MC(12, 0) }, { "", 255 }, { "ゆ", MC(12, 2) }, { "", 255 }, { "よ", MC(12, 4) } },
  { { "ら", MC(13, 0) }, { "り", MC(13, 1) }, { "る", MC(13, 2) }, { "れ", MC(13, 3) }, { "ろ", MC(13, 4) } },
  { { "わ", MC(14, 0) }, { "を", MC(0, 4) }, { "ん", SYL_NASAL }, { "", 255 }, { "", 255 } },
  { { "が", MC(2, 0) }, { "ぎ", MC(2, 1) }, { "ぐ", MC(2, 2) }, { "げ", MC(2, 3) }, { "ご", MC(2, 4) } },
  { { "ざ", MC(4, 0) }, { "じ", MC(18, 1) }, { "ず", MC(4, 2) }, { "ぜ", MC(4, 3) }, { "ぞ", MC(4, 4) } },
  { { "だ", MC(6, 0) }, { "ぢ", MC(18, 1) }, { "づ", MC(4, 2) }, { "で", MC(6, 3) }, { "ど", MC(6, 4) } },
  { { "ば", MC(9, 0) }, { "び", MC(9, 1) }, { "ぶ", MC(9, 2) }, { "べ", MC(9, 3) }, { "ぼ", MC(9, 4) } },
  { { "ぱ", MC(10, 0) }, { "ぴ", MC(10, 1) }, { "ぷ", MC(10, 2) }, { "ぺ", MC(10, 3) }, { "ぽ", MC(10, 4) } },
  { { "きゃ", MC(15, 0) }, { "", 255 }, { "きゅ", MC(15, 2) }, { "", 255 }, { "きょ", MC(15, 4) } },
  { { "ぎゃ", MC(16, 0) }, { "", 255 }, { "ぎゅ", MC(16, 2) }, { "", 255 }, { "ぎょ", MC(16, 4) } },
  { { "しゃ", MC(17, 0) }, { "", 255 }, { "しゅ", MC(17, 2) }, { "", 255 }, { "しょ", MC(17, 4) } },
  { { "じゃ", MC(18, 0) }, { "", 255 }, { "じゅ", MC(18, 2) }, { "", 255 }, { "じょ", MC(18, 4) } },
  { { "ちゃ", MC(19, 0) }, { "", 255 }, { "ちゅ", MC(19, 2) }, { "", 255 }, { "ちょ", MC(19, 4) } },
  { { "にゃ", MC(20, 0) }, { "", 255 }, { "にゅ", MC(20, 2) }, { "", 255 }, { "にょ", MC(20, 4) } },
  { { "ひゃ", MC(21, 0) }, { "", 255 }, { "ひゅ", MC(21, 2) }, { "", 255 }, { "ひょ", MC(21, 4) } },
  { { "びゃ", MC(22, 0) }, { "", 255 }, { "びゅ", MC(22, 2) }, { "", 255 }, { "びょ", MC(22, 4) } },
  { { "ぴゃ", MC(23, 0) }, { "", 255 }, { "ぴゅ", MC(23, 2) }, { "", 255 }, { "ぴょ", MC(23, 4) } },
  { { "みゃ", MC(24, 0) }, { "", 255 }, { "みゅ", MC(24, 2) }, { "", 255 }, { "みょ", MC(24, 4) } },
  { { "りゃ", MC(25, 0) }, { "", 255 }, { "りゅ", MC(25, 2) }, { "", 255 }, { "りょ", MC(25, 4) } },
  { { "ー", SYL_HOLD }, { "、", SYL_REST }, { "っ", SYL_STOP }, { "・", SYL_JOIN }, { "", 255 } },
};
uint8_t kIdx[256]; bool kIdxOk = false;
void kanaInit() { if (kIdxOk) return; memset(kIdx, 0, sizeof kIdx); for (int r = 0; r < NKROW; r++) for (int c = 0; c < 5; c++) { uint8_t cd = KROWS[r][c].code; if (cd != 255 && !kIdx[cd]) kIdx[cd] = r * 5 + c + 1; } kIdxOk = true; }
const char* moraStr(uint8_t code) { kanaInit(); if (code == SYL_END) return ""; uint8_t k = kIdx[code]; if (!k) return "？"; return KROWS[(k - 1) / 5][(k - 1) % 5].k; }
int moraW(uint8_t code) { if (code == SYL_JOIN) return 6; const char* s = moraStr(code); int n = 0; for (; *s; s += 3) n++; return n ? n * 12 : 12; }   // 表示幅(px): ひらがな1字=12px

// ---- 声のパラメータ ----
const char* const VRN[15] = { "VOICE", "PRESET", "LYRICS", "GENDER", "BRIGHT", "BREATH", "VIBRATO", "VIB RATE", "GLIDE", "ATTACK", "RELEASE", "CONSNT", "ROUGH", "OCTAVE", "VOLUME" };
const char* const VRD[15] = { "LEAD TRACK IS SUNG", "PICK A VOICE TYPE", "A:LYRICS  L/R:SING", "LOW  <->  HIGH VOICE", "SOFT  <->  SHARP", "CLEAR  <->  AIRY", "VIBRATO DEPTH", "VIBRATO SPEED", "SLIDE BETWEEN NOTES", "SOFT START", "TAIL LENGTH", "CONSONANT STRENGTH", "SMOOTH  <->  GRITTY", "SHIFT THE SUNG PITCH", "VOLUME" };
bool vocCustom() { for (int i = 1; i <= 12; i++) if (S.voc[i] != VPS[S.voc[13] % NVPRE][i]) return true; return false; }
uint8_t vocMax(int idx) { return idx == 1 ? 16 : (idx == 11 ? 4 : 15); }
const char* const SGN[4] = { "LYRICS", "LA", "AH", "HUM" };                                       // 歌い方: 歌詞どおり / 全部ら / 全部あ / 鼻歌(んー)
uint8_t audCode() { if (S.voc[14]) return vocLyr(0); return (S.lyrN && S.lyr[0] < NCONS * 5) ? S.lyr[0] : 0; }
void vocAud(uint8_t code, int ms) { pushEv(9, code, S.key + 64, ms / 10, 0); }                     // 歌声の試し聴き(曲が止まっていても鳴る)
void voiceUpdate(uint16_t P, int dlt) {
  if (P & KU) voiceSel = (voiceSel + 14) % 15; if (P & KD) voiceSel = (voiceSel + 1) % 15;
  int r = voiceSel;
  if (r == 0) { if (dlt || (P & KA)) { S.voc[0] = !S.voc[0]; if (!S.voc[0]) pushEv(10, 0, 0, 0, 0); say(S.voc[0] ? "VOICE ON" : "VOICE OFF"); } }
  else if (r == 1) { if (dlt) { vocApplyPreset(S, (S.voc[13] + NVPRE + dlt) % NVPRE); vocAud(audCode(), 700); } else if (P & KA) vocAud(audCode(), 700); }
  else if (r == 2) { if (dlt) { S.voc[14] = (S.voc[14] + 4 + dlt) % 4; say(SGN[S.voc[14]]); vocAud(audCode(), 700); }
    if (P & KA) { lyEdit = true; kanaInit(); lyCur = S.lyrN; lyFrom = 0; lyKR = 0; lyKC = 0; } }
  else { int idx = r - 2;
    if (dlt) { S.voc[idx] = iclamp(S.voc[idx] + dlt, 0, vocMax(idx)); vocAud(audCode(), 600); }
    else if (P & KA) vocAud(audCode(), 700);
    if (P & KX) { S.voc[idx] = VPS[S.voc[13] % NVPRE][idx]; say("RESET"); vocAud(audCode(), 600); } }
}
void drawVoice(uint32_t now) {
  char b[24]; int top = winTop(voiceSel, 15, 5);
  for (int r = 0; r < 5; r++) { int i = top + r;
    if (i == 0) snprintf(b, 24, "%-9s%s", VRN[0], S.voc[0] ? "ON" : "OFF");
    else if (i == 1) snprintf(b, 24, "%-9s%s%s", VRN[1], VPN[S.voc[13] % NVPRE], vocCustom() ? "*" : "");
    else if (i == 2) { if (S.voc[14]) snprintf(b, 24, "%-9s%s", "SING", SGN[S.voc[14] & 3]); else snprintf(b, 24, "%-9s%d/%d", VRN[2], S.lyrN, LYRMAX); }
    else snprintf(b, 24, "%-9s%d", VRN[i], S.voc[i - 2]);
    lrow(d1, r, b, i == voiceSel); }
  pr(d2, 0, 18, 1, VRD[voiceSel]);
  if (voiceSel >= 3) { int idx = voiceSel - 2, mx = vocMax(idx); d2.drawRect(0, 27, 100, 6, 1); d2.fillRect(1, 28, (int)(98L * S.voc[idx] / mx), 4, 1); snprintf(b, 24, "%d", S.voc[idx]); pr(d2, 104, 27, 1, b); }
  else if (voiceSel == 1) { snprintf(b, 24, "%d/%d%s", S.voc[13] % NVPRE + 1, NVPRE, vocCustom() ? " (EDITED)" : ""); pr(d2, 0, 27, 1, b); }
  else if (voiceSel == 2) { char t[24]; t[0] = 0; for (int i = 0; i < 4; i++) { char u[12]; snprintf(u, 12, i == S.voc[14] ? "[%s]" : "%s", SGN[i]); if (i) strcat(t, " "); strcat(t, u); } pr(d2, 0, 27, 1, t); }
  else pr(d2, 0, 27, 1, S.voc[0] ? "SINGING (LEAD)" : "LEAD = NORMAL SYNTH");
  { char t[40]; int n = 0; t[0] = 0; for (int i = 0; i < S.lyrN && n < 30; i++) { const char* s = moraStr(S.lyr[i]); int l = strlen(s); if (n + l >= 30) break; memcpy(t + n, s, l); n += l; } t[n] = 0; jp(d2, 0, 33, t, 1); }
  if (voiceSel == 2 && !S.lyrN && !S.voc[14]) pr(d2, 0, 36, 1, "(EMPTY: SINGS LA)");
  if (millis() < msgUntil) pr(d2, 0, 45, 1, msg); else pr(d2, 0, 45, 1, ((now / 2200) & 1) ? "L/R:CHG A:HEAR X:RST" : "PRESS START TO SING");
}
// ---- 歌詞エディタ ----
void drawJoin(Adafruit_SSD1306& d, int x, int y, uint8_t col) {                      // 連結記号 ‿ (幅6px)。フォントに無いので点で描く
  d.drawPixel(x, y + 7, col); d.drawPixel(x + 5, y + 7, col); d.drawFastHLine(x + 1, y + 9, 4, col); d.drawPixel(x, y + 8, col); d.drawPixel(x + 5, y + 8, col); }
int lyChain(int i, int dir) {                                                        // 位置iのかなから連結記号でつながった文字数(自分を含む。dir=-1:前へ, +1:後ろへ)。かなでなければ0
  if (i < 0 || i >= S.lyrN || !isMora(S.lyr[i])) return 0; int n = 1;
  while (true) { int j = i + 2 * dir, m = i + dir; if (j < 0 || j >= S.lyrN || S.lyr[m] != SYL_JOIN || !isMora(S.lyr[j])) break; n++; i = j; }
  return n; }
bool lyrJoinOk() {                                                                   // 入力位置に連結記号を置いてよいか(メッセージも出す)
  if (lyCur == 0 || !isMora(S.lyr[lyCur - 1])) { say("AFTER A KANA"); return false; }
  if (lyCur < S.lyrN && S.lyr[lyCur] == SYL_JOIN) { say("ALREADY JOINED"); return false; }
  int b = lyChain(lyCur - 1, -1), f = lyChain(lyCur, 1); if (b + f > VGMAX || (!f && b >= VGMAX)) { say("MAX 3 PER NOTE"); return false; }
  return true; }
void lyrInsert(uint8_t code) { if (S.lyrN >= LYRMAX) { say("LYRICS FULL"); return; } for (int i = S.lyrN; i > lyCur; i--) S.lyr[i] = S.lyr[i - 1]; S.lyr[lyCur] = code; S.lyrN++; lyCur++; }
void lyrDelete() {                                                                   // 入力位置の直前を1つ消す。連結記号の直後のかなを消すときは、その連結記号も一緒に消す
  if (lyCur == 0) return; int n = (lyCur >= 2 && isMora(S.lyr[lyCur - 1]) && S.lyr[lyCur - 2] == SYL_JOIN) ? 2 : 1;
  for (int i = lyCur - n; i + n < S.lyrN; i++) S.lyr[i] = S.lyr[i + n]; for (int i = S.lyrN - n; i < S.lyrN; i++) S.lyr[i] = SYL_END; S.lyrN -= n; lyCur -= n; }
int lyLayout(int from, uint8_t* xs, uint8_t* ln) {                                  // from から2行に並べる。各要素の位置を返す
  int pos = from, n = 0;
  for (int line = 0; line < 2; line++) { int x = 0; while (pos < S.lyrN && n < 24) { int w = moraW(S.lyr[pos]); if (x + w > 120) break; xs[n] = x; ln[n] = line; n++; x += w; pos++; } }
  return n;
}
void lyKeyFix(int dir) {                                                             // 空のマスは飛ばす
  for (int k = 0; k < 5; k++) { if (KROWS[lyKR][lyKC].code != 255) return; lyKC = (lyKC + 5 + dir) % 5; }
  for (int c = 0; c < 5; c++) if (KROWS[lyKR][c].code != 255) { lyKC = c; return; }
}
void lyrEditUpdate(uint16_t P) {
  if (P & KSE) { lyEdit = false; return; }
  int dr = (P & KD) ? 1 : ((P & KU) ? -1 : 0);
  if (dr) { lyKR = (lyKR + NKROW + dr) % NKROW; lyKeyFix(1); }
  if (P & (KL | KR)) { int d = (P & KR) ? 1 : -1; for (int k = 1; k < 5; k++) { int c = lyKC + d * k; if (c < 0 || c > 4) break; if (KROWS[lyKR][c].code != 255) { lyKC = c; break; } } }
  if (P & KA) { uint8_t cd = KROWS[lyKR][lyKC].code; if (cd == SYL_JOIN) { if (lyrJoinOk()) lyrInsert(cd); } else if (cd != 255) { lyrInsert(cd); if (isMora(cd)) vocAud(cd, 350); } }
  if (P & KB) lyrDelete();
  if (P & KX) lyrInsert(SYL_HOLD);
  if (P & KY) lyrInsert(SYL_REST);
  if ((P & KZL) && lyCur > 0) lyCur--; if ((P & KZR) && lyCur < S.lyrN) lyCur++;
}
void drawLyrEdit(uint32_t now) {
  char b[24]; int top = winTop(lyKR, NKROW, 3);
  for (int r = 0; r < 3; r++) { int i = top + r, y = 19 + r * 13; if (i >= NKROW) break;
    pr(d1, 0, y + 2, 1, KRL[i]);
    for (int c = 0; c < 5; c++) { const KCell& k = KROWS[i][c]; if (k.code == 255) continue; int x = 14 + c * 23, w = strlen(k.k) / 3 * 12;
      bool sel = (i == lyKR && c == lyKC); if (sel) d1.fillRect(x - 1, y - 1, w + 2, 13, 1);
      if (k.code == SYL_JOIN) drawJoin(d1, x + 3, y, sel ? 0 : 1); else jp(d1, x, y, k.k, sel ? 0 : 1); } }
  uint8_t xs[24], ln[24]; int n = lyLayout(lyFrom, xs, ln);
  for (int guard = 0; guard < 30; guard++) {                                          // 入力位置が見える所までスクロール
    if (lyCur < lyFrom) { lyFrom = lyCur > 3 ? lyCur - 3 : 0; n = lyLayout(lyFrom, xs, ln); continue; }
    if (lyCur > lyFrom + n) { int first = 0; while (first < n && ln[first] == 0) first++; lyFrom += first ? first : 1; n = lyLayout(lyFrom, xs, ln); continue; }
    break; }
  bool hon = gPlay && S.voc[0] && !S.voc[14] && lyrPos > 0;                           // 歌っている音符(連結したまとまり全体)を反転表示
  for (int i = 0; i < n; i++) { int idx = lyFrom + i, y = 18 + ln[i] * 13; const char* s = moraStr(S.lyr[idx]); bool jn = S.lyr[idx] == SYL_JOIN;
    if (hon && idx >= lyrHi0 && idx < lyrPos) { d2.fillRect(xs[i] - 1, y - 1, moraW(S.lyr[idx]) + 1, 13, 1); if (jn) drawJoin(d2, xs[i], y, 0); else jp(d2, xs[i], y, s, 0); } else if (jn) drawJoin(d2, xs[i], y, 1); else jp(d2, xs[i], y, s, 1); }
  { int ci = lyCur - lyFrom, cx = 0, cy = 18; if (ci >= 0 && ci < n) { cx = xs[ci]; cy = 18 + ln[ci] * 13; } else if (n > 0) { cx = xs[n - 1] + moraW(S.lyr[lyFrom + n - 1]); cy = 18 + ln[n - 1] * 13; if (cx > 124) { cx = 0; cy += 13; } }
    if ((now / 400) & 1) d2.drawFastVLine(cx > 0 ? cx - 1 : 0, cy, 12, 1); }
  if (millis() < msgUntil) pr(d2, 0, 45, 1, msg); else if (((now / 2400) % 3) == 1) jp(d2, 0, 44, "A:ADD B:DEL X:ー Y:、", 1); else if (((now / 2400) % 3) == 2) jp(d2, 0, 44, "・=2 KANA/1 NOTE", 1); else { snprintf(b, 24, "%d/%d ZL/ZR:MOVE", S.lyrN, LYRMAX); pr(d2, 0, 45, 1, b); }
}
