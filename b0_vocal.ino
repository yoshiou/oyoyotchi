// ====================================================================
//  VOCAL: 歌声シンセ (core1)。LEADトラックの音符を、歌詞の「かな」に合わせて歌う
//   声帯の波形 -> 母音ごとのフォルマント(4個の共鳴フィルタ) で母音を作り、子音は雑音/鼻音/わたり音で近似する。
//   「ロボット声/ボコーダー風」の歌声。子音は拍の約50ms前から始めて、母音が拍に乗るようにする(先行子音)。
//   歌詞は LEAD の音符(タイを除く)1つにつき1音ずつ順番に使う。曲のループ先頭で歌詞も先頭に戻る。
// ====================================================================
int16_t sinT[256]; uint32_t incTab[128];                                          // 正弦表(256点) / 音程->位相増分 (b1のsetup1で初期化。歌声エンジンも使うのでここで定義)
#define SYL_HOLD 250                                                                // ー : 直前の母音を延ばして歌う
#define SYL_STOP 251                                                                // っ : 休み
#define SYL_REST 252                                                                // 、 : 休み
#define SYL_NASAL 253                                                               // ん
#define SYL_JOIN 254                                                                // ‿ : 前後の2文字を1つの音符にまとめる(連結記号。最大3文字/音符 = VGMAX)
#define VGMAX 3
#define SYL_END 255                                                                 // 歌詞の終わり
#define NCONS 28
#define VPRE_MS 50                                                                  // 先行子音の長さ(ms)
#define VF_BURST 1                                                                  // 破裂音: 雑音が数msで減衰
#define VF_NASAL 2                                                                  // 鼻音(ま行/な行/ん): 低いF1の響き
#define VF_GLIDE 4                                                                  // わたり音: 指定のF1/F2から母音へ滑らかに移る
#define VF_DIP 8                                                                    // はじき音(ら行): 声が一瞬弱まる
#define VF_AFF 16                                                                   // 破擦音: 初めの数msは閉鎖(無音)
#define VF_ASP 32                                                                   // 息の音(は行): 雑音を母音の共鳴に通す
// 子音: {長さms, 子音中の声量, 雑音の種類, 雑音の強さ, フラグ, 開始F1(Hz/10), 場所のF2(Hz/10), 場所のF3(Hz/10), 母音の頭の息の長さms}
//  場所のF2/F3 = 子音のときの口の形(舌/唇の位置)。母音に入るとき、ここから母音の目標へ約30msかけて動く(これで ば/だ/が, な/ま の違いが聞こえる)。
//   唇(b p m f w): F2が低い ~900Hz / 歯茎(d t n s z r ts): ~1800Hz / 奥舌(g k): ~2000Hz でF3に近づく(velar pinch) / 口蓋化(拗音・し・ち・じ): ~2100-2200Hz
//  破裂音は「閉鎖(無音) -> 母音の直前に短い破裂 -> (無声のみ)母音の頭に息(aspiration)」の順。息は母音の共鳴を通るので、ここで場所がわかる。
const VCons VCT[NCONS] = {
  { 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0 },                                                   // 0 (なし)
  { 28, 0, 2, 230, VF_BURST, 0, 210, 235, 28, 0, 0 },                                      // 1 k
  { 26, 110, 2, 110, VF_BURST, 0, 210, 235, 0, 90, 40 },                                     // 2 g
  { 55, 0, 4, 85, 0, 0, 180, 0, 0, 0, 0 },                                                 // 3 s
  { 45, 110, 4, 50, 0, 0, 180, 0, 0, 90, 40 },                                               // 4 z
  { 24, 0, 3, 170, VF_BURST, 0, 180, 0, 22, 0, 0 },                                        // 5 t
  { 22, 110, 3, 110, VF_BURST, 0, 180, 0, 0, 90, 40 },                                       // 6 d
  { 40, 200, 0, 0, VF_NASAL, 25, 190, 290, 0, 100, 40 },                                      // 7 n
  { 50, 0, 6, 70, VF_ASP, 0, 0, 0, 0, 0, 0 },                                              // 8 h
  { 22, 110, 1, 120, VF_BURST, 0, 80, 220, 0, 90, 40 },                                      // 9 b
  { 24, 0, 1, 210, VF_BURST, 0, 80, 220, 18, 0, 0 },                                       // 10 p
  { 40, 200, 0, 0, VF_NASAL, 25, 80, 200, 0, 100, 40 },                                       // 11 m
  { 40, 255, 0, 0, VF_GLIDE, 28, 220, 0, 0, 170, 70 },                                        // 12 y
  { 16, 60, 0, 0, VF_DIP | VF_GLIDE, 35, 170, 0, 0, 150, 60 },                             // 13 r
  { 40, 255, 0, 0, VF_GLIDE, 30, 70, 0, 0, 130, 70 },                                         // 14 w
  { 32, 0, 9, 230, VF_BURST | VF_GLIDE, 28, 220, 0, 30, 0, 0 },                            // 15 ky
  { 28, 110, 9, 110, VF_BURST | VF_GLIDE, 28, 220, 0, 0, 130, 60 },                           // 16 gy
  { 55, 0, 5, 90, 0, 0, 210, 0, 0, 0, 0 },                                                 // 17 sh
  { 45, 110, 5, 55, 0, 0, 210, 0, 0, 100, 50 },                                               // 18 j
  { 50, 0, 5, 90, VF_AFF, 0, 210, 0, 0, 0, 0 },                                            // 19 ch
  { 40, 200, 0, 0, VF_NASAL | VF_GLIDE, 25, 220, 290, 0, 150, 60 },                           // 20 ny
  { 50, 0, 6, 160, VF_ASP | VF_GLIDE, 28, 220, 0, 0, 0, 0 },                               // 21 hy
  { 28, 110, 9, 110, VF_BURST | VF_GLIDE, 28, 220, 0, 0, 130, 60 },                           // 22 by
  { 30, 0, 9, 210, VF_BURST | VF_GLIDE, 28, 220, 0, 20, 0, 0 },                            // 23 py
  { 40, 200, 0, 0, VF_NASAL | VF_GLIDE, 25, 220, 260, 0, 150, 60 },                           // 24 my
  { 26, 130, 0, 0, VF_DIP | VF_GLIDE, 30, 220, 0, 0, 150, 60 },                               // 25 ry
  { 50, 0, 8, 85, VF_AFF, 0, 180, 0, 0, 0, 0 },                                            // 26 ts
  { 50, 0, 7, 60, 0, 0, 90, 0, 0, 0, 0 },                                                  // 27 f
};
// 母音のフォルマント(Hz, 男声の基準): あ い う え お ・ ん(鼻音のうなり)
const int16_t VWF[6][4] = { { 800, 1200, 2600, 3400 }, { 300, 2300, 3000, 3600 }, { 350, 1350, 2400, 3400 }, { 500, 1900, 2600, 3500 }, { 500, 900, 2500, 3400 }, { 250, 1300, 2600, 3500 } };
const int16_t VBW[4] = { 70, 90, 140, 220 };                                         // フォルマントの帯域幅(Hz)
const uint16_t VVG[6] = { 130, 212, 262, 270, 207, 128 };                            // 母音ごとの音量補正(Q7。G3付近で実測してRMSを揃えた)
const int16_t NZF[10] = { 0, 900, 0, 4300, 6800, 3300, 0, 1800, 5500, 3200 };        // 雑音の中心周波数(2=母音F2に追従, 6=息)
const int16_t NZB[10] = { 0, 900, 700, 2200, 3000, 1800, 0, 3500, 2500, 1200 };      // 雑音の帯域幅
const int16_t GLOT[512] = {
13,24,37,52,69,86,103,121,138,155,172,189,206,223,240,257,
274,291,308,324,341,357,374,390,406,422,438,454,470,486,501,517,
532,547,563,577,592,607,622,636,650,664,678,692,706,719,732,745,
758,771,784,796,808,820,832,844,855,866,877,888,899,909,919,929,
939,949,958,967,976,984,993,1001,1009,1017,1024,1031,1038,1045,1051,1058,
1064,1069,1075,1080,1085,1090,1094,1098,1102,1106,1109,1112,1115,1118,1120,1122,
1124,1126,1127,1128,1129,1129,1130,1130,1129,1129,1128,1127,1125,1124,1122,1120,
1117,1115,1112,1109,1105,1101,1097,1093,1089,1084,1079,1074,1068,1062,1056,1050,
1044,1037,1030,1023,1015,1007,999,991,983,974,965,956,947,937,927,917,
907,897,886,875,864,853,841,830,818,806,794,781,769,756,743,730,
716,703,689,675,661,647,633,619,604,589,574,559,544,529,514,498,
483,467,451,435,419,403,387,370,354,337,321,304,287,271,254,237,
220,203,186,169,152,134,117,100,83,65,45,21,-8,-45,-90,-142,
-199,-259,-320,-382,-443,-504,-564,-625,-685,-745,-804,-863,-922,-981,-1039,-1096,
-1154,-1210,-1266,-1322,-1377,-1432,-1486,-1539,-1592,-1644,-1695,-1745,-1795,-1844,-1893,-1940,
-1987,-2033,-2078,-2122,-2165,-2208,-2249,-2290,-2329,-2368,-2406,-2442,-2478,-2512,-2546,-2578,
-2610,-2640,-2669,-2697,-2724,-2750,-2774,-2798,-2820,-2841,-2861,-2880,-2898,-2914,-2929,-2943,
-2955,-2967,-2977,-2986,-2994,-3000,-2885,-2647,-2288,-1808,-1206,-724,-362,-121,-1,-1,
-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,0,2,6
};
// ---- 声のプリセット: {ON, GENDER, BRIGHT, BREATH, VIB DEPTH, VIB RATE, GLIDE, ATTACK, RELEASE, CONSONANT, ROUGH, OCTAVE, VOLUME, プリセット番号} ----
#define NVPRE 8
const char* const VPN[NVPRE] = { "POP GIRL", "SWEET", "BOY", "MAN", "DEEP", "ROBOT", "WHISPER", "CHOIR" };
const uint8_t VPS[NVPRE][14] = {
  { 0, 12, 11, 2, 5, 8, 3, 2, 5, 10, 0, 2, 11, 0 },   // POP GIRL: 明るい女声
  { 0, 14, 8, 5, 4, 7, 5, 5, 7, 8, 0, 2, 11, 1 },     // SWEET: やわらかい高めの声
  { 0, 11, 10, 2, 4, 8, 3, 2, 5, 10, 1, 2, 11, 2 },   // BOY: 少年
  { 0, 4, 9, 1, 6, 7, 4, 3, 6, 10, 1, 2, 11, 3 },     // MAN: 男声
  { 0, 0, 7, 2, 5, 6, 5, 4, 8, 9, 2, 2, 12, 4 },      // DEEP: 低く太い声
  { 0, 8, 14, 0, 0, 8, 0, 0, 3, 7, 0, 2, 11, 5 },     // ROBOT: ビブラートなしの機械的な声
  { 0, 10, 12, 15, 1, 8, 2, 4, 6, 10, 0, 2, 12, 6 },  // WHISPER: ささやき
  { 0, 9, 6, 3, 8, 6, 6, 10, 10, 6, 0, 2, 11, 7 },    // CHOIR: ゆっくり立ち上がるコーラス風
};
void vocApplyPreset(Song& s, uint8_t id) {                                          // プリセットの値を設定(ONとリザーブは変えない)
  if (id >= NVPRE) id = 0; for (int i = 1; i < 14; i++) s.voc[i] = VPS[id][i];
}
void vocDefaults(Song& s) { s.voc[0] = 0; vocApplyPreset(s, 0); s.voc[14] = s.voc[15] = 0; s.lyrN = 0; memset(s.lyr, SYL_END, sizeof s.lyr); }
void fixVoc(Song& s) {                                                              // 読み込んだ曲の声の設定/歌詞を安全な範囲に収める(旧データは全部0 → 初期値)
  bool allZero = true; for (int i = 0; i < 16; i++) if (s.voc[i]) allZero = false;
  if (allZero) { vocDefaults(s); return; }
  s.voc[0] = s.voc[0] ? 1 : 0; for (int i = 1; i <= 12; i++) { uint8_t mx = (i == 11) ? 4 : 15; if (i == 1) mx = 16; if (s.voc[i] > mx) s.voc[i] = mx; } if (s.voc[13] >= NVPRE) s.voc[13] = 0;
  if (s.voc[14] > 3) s.voc[14] = 0;                                                  // 歌い方(0-3)。範囲外/旧データは歌詞どおり
  if (s.lyrN > LYRMAX) s.lyrN = LYRMAX;
  for (int i = 0; i < LYRMAX; i++) { uint8_t c = s.lyr[i]; if (i >= s.lyrN) { s.lyr[i] = SYL_END; continue; } if (!(c < NCONS * 5 || (c >= SYL_HOLD && c <= SYL_JOIN))) s.lyr[i] = SYL_REST; }
}
// ---- 状態 ----
int vPreNote = 60; uint8_t vSt = 0;                                                                    // 0=待機 1=子音 2=母音 3=消音(リリース)
int16_t vSeg = 0, vPreWait = 0, vAuto = 0, vNzTick = 0, vAspNext = 0, vAspMs = 0, vKnext = 0; uint8_t vCons = 0, vVow = 0, vPreCode = SYL_END; bool vPreOn = false, vNasalNote = false;
int32_t vF[4], vFt[4], vK = 40, vAv = 0, vAvT = 0, vAh = 0, vAhT = 0, vNz = 0, vNzT = 0, vNzDecay = 0, vGlide = 0, vGain = 0, vBr = 128, vEmph = 0, vEmphT = 0, vGp = 0, vVibQ = 0, vVibDelay = 0, vJit = 0, vAvRate = 64;
uint32_t vPh = 0, vInc = 0, vIncT = 0, vIncEff = 0, vLfo = 0, vRng = 2463534242u; int vFric = 0; uint8_t vT32 = 0; bool vActive = false;
int32_t vA[4], vB[4], vC[4], vS1[4], vS2[4], vLs = 0, vFA = 0, vFB = 0, vFC = 0, vFx1 = 0, vFx2 = 0, vFy1 = 0, vFy2 = 0;
uint8_t lyrPos = 0, lyrHi0 = 0;                                                      // 次に歌う歌詞の位置 / 直前に歌ったまとまりの先頭(core0が表示に使う)
uint8_t vPq[VGMAX - 1], vPn = 0;                                                     // vocTake が取り出した「同じ音符で続けて歌う2文字目以降」(vocGroup が受け取る)
uint8_t vGq[VGMAX - 1], vGn = 0, vGi = 0; uint32_t vGt[VGMAX - 1], vGel = 0;         // 音符の中で続けて歌う文字(コード/始める時刻[ms])と、音符の頭からの経過ms

int32_t vRand() { vRng ^= vRng << 13; vRng ^= vRng >> 17; vRng ^= vRng << 5; return (int32_t)(vRng >> 16) - 32768; }
static inline int32_t vCos14(uint32_t ph16) {                                       // cos(2π ph16/65536) を Q14 で。sinT(256点)を補間
  uint32_t p = (ph16 + 16384) & 0xFFFF, i = p >> 8, f = p & 255; int32_t a = sinT[i], b = sinT[(i + 1) & 255];
  return (((a * 256 + (b - a) * (int32_t)f) >> 8) * 33555) >> 16;
}
void vResCoef(int32_t hz, int32_t bw, int32_t* A, int32_t* B, int32_t* C) {         // 2極共鳴フィルタ(Klatt型, DC利得1)
  if (hz < 60) hz = 60; if (hz > 7600) hz = 7600; if (bw < 20) bw = 20;
  int32_t x14 = (bw * 1647) >> 10, r = 16384 - x14 + ((x14 * x14) >> 15); if (r < 0) r = 0;
  int32_t cs = vCos14((uint32_t)hz * 65536 / SR); *B = (2 * r * cs) >> 14; *C = -((r * r) >> 14); *A = 16384 - *B - *C;
}
void vocReset() {
  vSt = 0; vSeg = 0; vPreWait = 0; vAuto = 0; vAspNext = vAspMs = vKnext = 0; vEmph = vEmphT = vGp = 0; vPreOn = false; vPreCode = SYL_END; vAv = vAvT = vAh = vAhT = vNz = vNzT = 0; vActive = false; lyrPos = lyrHi0 = 0; vGn = vGi = vPn = 0; vRng = 2463534242u; vPh = 0; vLfo = 0; vLs = 0; vT32 = 0;
  for (int i = 0; i < 4; i++) { vF[i] = vFt[i] = VWF[0][i] * 16; vS1[i] = vS2[i] = 0; } vFx1 = vFx2 = vFy1 = vFy2 = 0; vInc = vIncT = vIncEff = 0; vCons = 0; vVow = 0;
}
static inline bool isMora(uint8_t c) { return c < NCONS * 5 || c == SYL_NASAL; }                // 連結できる文字(かな/ん)。ー っ 、 は不可
uint8_t lyrSkip(uint8_t p) {                                                         // 歌詞の位置p以降で、余った連結記号を飛ばした位置(歌詞どおりのときだけ)
  if (S.voc[14]) return p; while (p < S.lyrN && S.lyr[p] == SYL_JOIN) p++; return p; }
uint8_t vocTake() {                                                                  // 音符が来たとき: 次の歌詞を1音符ぶん使う(連結記号でつながった2〜3文字は1音符ぶん)
  vPn = 0; lyrPos = lyrSkip(lyrPos); lyrHi0 = lyrPos; uint8_t c = vocLyr(lyrPos); if (lyrPos < 255) lyrPos++;
  if (!S.voc[14] && isMora(c))
    while (vPn < VGMAX - 1 && lyrPos + 1 < S.lyrN && S.lyr[lyrPos] == SYL_JOIN && isMora(S.lyr[lyrPos + 1])) { vPq[vPn++] = S.lyr[lyrPos + 1]; lyrPos += 2; }   // 連結記号+かな を最大2組
  return c; }
// 歌詞: 位置idxの音(コード)
uint8_t vocLyr(uint8_t idx) {
  switch (S.voc[14]) { case 1: return 13 * 5 + 0; case 2: return 0; case 3: return SYL_NASAL; }       // 歌い方(voc[14]): 1=LA(全部「ら」) 2=AH(全部「あ」・子音なし) 3=HUM(全部「ん」=鼻歌)  0=歌詞どおり
  if (S.lyrN == 0) return 13 * 5 + 0; return idx < S.lyrN ? S.lyr[idx] : SYL_END; }   // 歌詞が空なら「ら」で歌う
// 母音(または鼻音)のフォルマント目標を設定
void vocSetVowelTarget(uint8_t v) {
  int32_t g = 256 * 78 / 100 + (int32_t)S.voc[1] * 256 * 4 / 100;                    // 性別: 0.78 .. 1.42
  for (int i = 0; i < 4; i++) vFt[i] = (VWF[v][i] * g >> 8) * 16;
}
void vocBeginCons(uint8_t code) {                                                    // 子音の区間を始める
  uint8_t cons = code / 5, vow = code % 5; if (cons >= NCONS) cons = 0; const VCons& c = VCT[cons];
  vCons = cons; vVow = vow;
  int32_t cf = 30 + (int32_t)S.voc[9] * 7; int32_t dur = (int32_t)c.dur * cf / 100; if (dur > VPRE_MS - 2) dur = VPRE_MS - 2;
  vSeg = dur; vSt = 1; vActive = true;
  int32_t g = 256 * 78 / 100 + (int32_t)S.voc[1] * 256 * 4 / 100;
  vAvT = (int32_t)c.av << 4; vAvRate = 1365;                                      // 子音に入るときは声量をすばやく切り替える(声量はQ12: 4096=最大)
  if (c.flags & VF_NASAL) { vFt[0] = (int32_t)c.g1 * 10 * 16; vFt[1] = (int32_t)c.g2 * 10 * 16; vFt[2] = (c.g3 ? (int32_t)c.g3 * 10 : 2500) * 16; vFt[3] = 3500 * 16; }
  else {
    vocSetVowelTarget(vow);
    if (c.flags & VF_GLIDE) { vFt[0] = (int32_t)c.g1 * 10 * 16; vFt[1] = (int32_t)c.g2 * 10 * 16; }
    else if (c.g2) { vFt[0] = ((c.av > 0 && c.av < 200) ? 250 : 300) * 16; vFt[1] = ((int32_t)c.g2 * 10 * g >> 8) * 16; if (c.g3) vFt[2] = ((int32_t)c.g3 * 10 * g >> 8) * 16; }   // 場所のF2/F3(声の大きさ=性別に合わせて伸縮)。閉鎖が15ms以上あるので、滑らかに動かしても間に合う(一気に動かすと共鳴の余韻が雑音になる)
    else if (c.av > 0 && c.av < 200) vFt[0] = 250 * 16;                               // 有声閉鎖: 低い声の響き
  }
  if (c.g3 && (c.flags & VF_GLIDE) && !(c.flags & VF_NASAL)) vFt[2] = ((int32_t)c.g3 * 10 * g >> 8) * 16;
  vAhT = (c.flags & VF_ASP) ? c.nzAmp : c.br; vNz = 0; vNzT = 0; vNzDecay = 0; vFric = 0; vNzTick = 0;
  if (c.nz && c.nz != 6) {
    int32_t fc = NZF[c.nz]; if (c.nz == 2) { fc = VWF[vow][1] * g >> 8; if (fc < 1100) fc = 1100; if (fc > 3000) fc = 3000; }
    int32_t A, B, C; vResCoef(fc, NZB[c.nz], &A, &B, &C); vFB = B; vFC = C; vFA = ((16384 - ((-C) >> 0)) >> 1);   // 帯域通過: 利得 (1-r^2)/2
    vFric = c.nz;
    if (c.flags & VF_AFF) { vNzT = 0; vNzTick = 14; }                                  // 破擦音: 閉鎖のあとに雑音
    else if (c.flags & VF_BURST) { vNzTick = dur > 6 ? dur - 5 : 1; vNzDecay = 180; } // 破裂音: 閉鎖(無音)のあと、母音の直前(約5ms前)に破裂(母音が始まるまで。約12msで1/10に減衰)
    else { vNz = vNzT = c.nzAmp; vNzTick = 0; }                                        // 摩擦音: 子音のあいだ雑音が続く
  }
  vEmphT = c.emph;                                                                    // 声のある子音の間の高域強調(母音に入ると戻す)
  vAspNext = (c.asp && !(c.flags & VF_AFF)) ? (int16_t)((int32_t)c.asp * cf / 100) : 0;   // 母音の頭の息の長さ(CONSNTで伸縮)
  vKnext = (c.g2 && !(c.flags & VF_ASP)) ? ((c.flags & VF_GLIDE) && !(c.flags & VF_NASAL) ? 12 : 22) : 0;   // 口の形が母音へ移る速さ: や・わ・拗音(わたり音)は遅く(約80ms)、鼻音・破裂音は速め(約30ms)                                    // 母音へ口の形が移る速さ(遅い=約30ms)
  vK = (c.flags & (VF_GLIDE | VF_NASAL)) ? 110 : ((c.flags & VF_BURST) ? 90 : 60);   // わたり音・鼻音も共鳴を一気にジャンプさせず速く滑らかに動かす(ジャンプすると、声が鳴っている最中にクリック=ポン/チンが出る)
}
void vocBeginVowel() {                                                               // 母音の区間を始める
  vSt = 2; vSeg = 0; vocSetVowelTarget(vNasalNote ? 5 : vVow);
  int32_t av = vNasalNote ? 170 : 256; vAvT = av << 4; vAhT = S.voc[3] * 6; vNzT = 0; vNzDecay = 0; vK = vKnext ? vKnext : 48; vKnext = 0; vEmphT = 0;
  if (vAspNext > 0) { vAspMs = vAspNext; vAhT = 110; } vAspNext = 0;                    // 無声破裂音: 母音の頭に息(声が立ち上がる前の雑音が口の形の動きで色づく)
  int32_t ar = (int32_t)S.voc[7] * 6 + 4; vAvRate = 4096 / ar; if (vAvRate < 8) vAvRate = 8;
  vNasalNote = false; vPreOn = false;
}
void vocOff() {                                                                      // ノートオフ: 声量を下げる
  vGn = vGi = 0; if (vSt == 0) return; vSt = 3; vAvT = 0; vAhT = 0; vNzT = 0; vPreOn = false; vPreWait = 0;
  int32_t rl = 10 + (int32_t)S.voc[8] * 10; vAvRate = 4096 / rl; if (vAvRate < 4) vAvRate = 4;
}
void vocPre(uint8_t code, int note) {                                                          // 拍の前に呼ばれる: 先行子音の準備
  if (code >= NCONS * 5 || code / 5 == 0) return;                                    // 子音なし/特殊コード: 先行なし
  int32_t cf = 30 + (int32_t)S.voc[9] * 7; int32_t dur = (int32_t)VCT[code / 5].dur * cf / 100; if (dur > VPRE_MS - 2) dur = VPRE_MS - 2;
  vPreCode = code; vPreNote = note; vPreOn = true; vPreWait = VPRE_MS - dur; if (vPreWait < 1) vPreWait = 1;
}
void vocNote(int note, uint8_t code) {                                               // 拍に来た: 音を鳴らし始める(母音が始まる)
  vGn = vGi = 0;                                                                      // 前の音符の続きは捨てる
  if (code == SYL_END || code == SYL_STOP || code == SYL_REST) { vocOff(); return; }
  int n = note + ((int)S.voc[11] - 2) * 12; if (n < 0) n = 0; if (n > 127) n = 127;
  bool wasSil = (vSt == 0 || vSt == 3);
  vIncT = incTab[n]; int32_t gl = (int32_t)S.voc[6] * 8;                              // グライドは 0..120ms
  vGlide = gl; if (wasSil || gl == 0) vInc = vIncT;
  vVibDelay = 0; vLfo = 0;
  vActive = true;
  if (code == SYL_HOLD) { vPreOn = false; vPreWait = 0; vNasalNote = false; vocBeginVowel(); return; }
  if (code == SYL_NASAL) { vPreOn = false; vPreWait = 0; vNasalNote = true; vCons = 0; vVow = 5; vocBeginVowel(); return; }
  uint8_t cons = code / 5, vow = code % 5;
  if (vPreOn && vPreCode == code) {                                                  // 先行子音あり: 母音へ移る
    vPreOn = false; vPreWait = 0; vVow = vow; vocBeginVowel(); return;
  }
  vPreOn = false; vPreWait = 0; vVow = vow; vCons = cons; vNasalNote = false;
  if (cons == 0) { vocBeginVowel(); } else { vocBeginCons(code); }                    // 先行できなかった: ここから子音(母音が少し遅れる)
}
void vocAudition(uint8_t code, int note, int ms) { vAuto = ms; vPreOn = false; vocNote(note, code); }
int32_t vConsMs(uint8_t code) {                                                      // 子音の長さ(ms)。vocPre/vocBeginCons と同じ式
  if (code >= NCONS * 5 || code / 5 == 0) return 0; int32_t cf = 30 + (int32_t)S.voc[9] * 7, d = (int32_t)VCT[code / 5].dur * cf / 100; return d > VPRE_MS - 2 ? VPRE_MS - 2 : d; }
void vocGroup(uint32_t smp) {                                                        // 音符の頭(vocNoteの直後)に呼ぶ: 2文字目以降を、音符の長さ(サンプル数)を文字数で等分した位置で始める予定を立てる
  vGn = vPn; vGi = 0; vGel = 0; vPn = 0; if (!vGn) return;
  uint32_t ms = smp / 32, n = (uint32_t)vGn + 1;
  for (int i = 0; i < vGn; i++) { vGq[i] = vPq[i]; uint32_t t = ms * (i + 1) / n, cd = (uint32_t)vConsMs(vGq[i]); vGt[i] = t > cd ? t - cd : 0; }   // 母音が t に来るよう、子音はその分だけ前に始める
}
void vocSub(uint8_t code) {                                                          // 音符の途中で次の文字へ移る(音程・ビブラートはそのまま。母音がなめらかに移る)
  vPreOn = false; vPreWait = 0;
  if (code == SYL_NASAL) { vNasalNote = true; vCons = 0; vVow = 5; vocBeginVowel(); return; }
  uint8_t cons = code / 5, vow = code % 5; vNasalNote = false; vVow = vow; vCons = cons;
  if (cons == 0) { vocBeginVowel(); vK = 30; } else vocBeginCons(code);              // 母音だけの文字(あ→い)は約10msの時定数で共鳴を移す
}
// ---- 制御(1msごと) ----
void vocCtl() {
  if (vPreWait > 0 && --vPreWait == 0 && vPreOn) { uint8_t c = vPreCode; int pn = vPreNote + ((int)S.voc[11] - 2) * 12; if (pn < 0) pn = 0; if (pn > 127) pn = 127; vIncT = vInc = incTab[pn]; vocBeginCons(c); vPreOn = true; }   // 先行子音を始める(前の声を切る)
  if (vGi < vGn) { vGel++; if (vGel >= vGt[vGi] && vSt != 1) vocSub(vGq[vGi++]); }     // 音符の中の次の文字(前の文字の子音が終わるまでは待つ)
  if (vSt == 1) {
    if (vSeg > 0) { if (--vSeg == 0) { if (vPreOn) vSeg = -25; else vocBeginVowel(); } }   // 先行子音が先に終わったら、拍(音符)が来るまで待つ(最大25ms)
    else if (vSeg < 0 && ++vSeg == 0) vocOff();                                         // 音符が来なかった(ミュート等): 声を止める
  }
  if (vAuto > 0 && --vAuto == 0) vocOff();
  if (vSt == 1 && VCT[vCons].av == 0 && !(VCT[vCons].flags & VF_ASP)) for (int i = 0; i < 4; i++) { vS1[i] = vS1[i] * 3 / 4; vS2[i] = vS2[i] * 3 / 4; }   // 無声の閉鎖/摩擦のあいだ: 前の母音の共鳴の余韻を早く消す(本物は口が閉じて余韻が出ない)
  vEmph += (vEmphT - vEmph) >> 3;                                                      // 約8msで追従
  if (vAspMs > 0 && --vAspMs == 0 && vSt == 2) vAhT = S.voc[3] * 6;                   // 息の終わり: ふだんの息の量へ
  if (vNzTick > 0 && --vNzTick == 0) { const VCons& c = VCT[vCons]; vNz = vNzT = c.nzAmp; }               // 破擦音: 閉鎖のあとに雑音
  // 声量・息・雑音
  if (vAv < vAvT) { vAv += vAvRate; if (vAv > vAvT) vAv = vAvT; } else if (vAv > vAvT) { vAv -= vAvRate; if (vAv < vAvT) vAv = vAvT; }
  vAh += (vAhT - vAh) >> 2; if (vNzDecay) { vNz = (vNz * vNzDecay) >> 8; } else vNz += (vNzT - vNz) >> 1;
  if (vSt == 3 && vAv <= 0 && vNz < 2) { vSt = 0; vAv = 0; vNz = 0; vAh = 0; vActive = false; }
  if (!vActive) return;
  // ピッチ(グライド・ビブラート・ゆらぎ)
  if (vGlide > 0 && vInc != vIncT) { int32_t d = (int32_t)(vIncT - vInc); int32_t st = d / (vGlide < 1 ? 1 : vGlide); if (st == 0) st = d > 0 ? 1 : -1; if ((d > 0 && st > d) || (d < 0 && st < d)) st = d; vInc += st; } else vInc = vIncT;
  if (vSt == 2) { vVibDelay++; } else vVibDelay = 0;
  int32_t depth = (int32_t)S.voc[4] * 10; int32_t ramp = vVibDelay < 120 ? 0 : (vVibDelay < 320 ? (vVibDelay - 120) * 256 / 200 : 256);   // 約120ms後から立ち上がる
  vLfo += (uint32_t)((3000 + (int32_t)S.voc[5] * 500) * 4295u);                       // 3..10.5Hz (1ms刻み: Hz*2^32/1000)
  int32_t m = (sinT[(vLfo >> 24) & 255] * ((depth * ramp) >> 8)) >> 15;               // Q12の周波数変化率
  int32_t jit = ((vRand() * (int32_t)S.voc[10]) >> 13);                               // ゆらぎ
  vIncEff = vInc + (uint32_t)(((int32_t)(vInc >> 12) * (m + jit)));
  // フォルマントの補間と係数計算
  for (int i = 0; i < 4; i++) { vF[i] += ((vFt[i] - vF[i]) * vK) >> 8; vResCoef(vF[i] >> 4, VBW[i], &vA[i], &vB[i], &vC[i]); }
  vBr = 40 + (int32_t)S.voc[2] * 14;
  int32_t vol = 24 + (int32_t)S.voc[12] * 15; uint32_t vv = (vVow < 6) ? VVG[vVow] : 128; vGain = (((vol * vv) >> 7) * gainOf(3)) >> 8;
}
// ---- 1サンプル ----
uint32_t vClipCnt = 0;                                                             // 段間リミッタが最後まで効いて頭打ちになった回数(テスト用。割れの検出)
static inline int32_t vLim(int32_t y) {                                            // フォルマント段間のソフトリミッタ: ±24000までは素通し(従来と同一)、超えた分は滑らかに圧縮して最大±32192で頭打ち。
  int32_t a = y < 0 ? -y : y; if (a <= 24000) return y;                            // (従来は±24000のハードクリップで、あ段×B4付近など共鳴がぶつかる音が「割れて」いた)
  int32_t d = a - 24000; if (d >= 16384) { a = 32192; vClipCnt++; } else a = 24000 + d - ((d * d) >> 15);
  return y < 0 ? -a : a;
}
int32_t vocLimit(int32_t y) { return vLim(y); }                                      // (テスト用の窓口)
int32_t vocSample() {
  if (!vActive) return 0;
  vPh += vIncEff;
  uint32_t u = vPh >> 23, f = (vPh >> 15) & 255; int32_t g0 = GLOT[u], g1 = GLOT[(u + 1) & 511], g = g0 + (((g1 - g0) * (int32_t)f) >> 8);
  vLs += ((g - vLs) * vBr) >> 8; g = vLs;
  { int32_t gd = g - vGp; vGp = g; g += (gd * vEmph) >> 4; }                            // 声のある子音の間だけ高域を強調(声の源の1次差分): F2/F3の位置(場所の手がかり)を聞こえやすくする
  int32_t e = (g * (vAv >> 4)) >> 8; int32_t nz = vRand();
  e += (nz * vAh) >> 11;
  for (int i = 0; i < 4; i++) {
    int32_t y = (vA[i] * e + vB[i] * vS1[i] + vC[i] * vS2[i]) >> 14; y = vLim(y);
    vS2[i] = vS1[i]; vS1[i] = y; e = y;
  }
  int32_t out = (e * (S.voc[14] == 3 ? vGain * 4 : vGain)) >> 8;                        // HUM(鼻歌)モードは鼻音で約14dB小さいので+12dB持ち上げて他の歌い方と同程度の音量にする
  if (vNz > 1 && vFric) {
    int32_t x = vRand() >> 1, y = (vFA * (x - vFx2) + vFB * vFy1 + vFC * vFy2) >> 14; vFx2 = vFx1; vFx1 = x; vFy2 = vFy1; vFy1 = y;
    out += (y * vNz) >> 8;
  }
  return out;
}
