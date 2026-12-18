// ====================================================================
//  AUDIO ENGINE (core1) : 16声シンセ + ドラム + 効果音 + シーケンサ + FX
//  core0からは eq*(イベントキュー) と S(曲データ) 経由で操作する
// ====================================================================
uint32_t rng = 2463534242u, lfoPh = 0;
Voice vo[NV];
uint32_t stepCnt = 0, stepLenCur = 4000, baseStep = 4000; uint8_t nextPos = 0, arpRoot[3];
bool stepHit = false, arpForce = false; uint8_t stepHitP = 0;                       // シーケンサが今のサンプルでステップを鳴らしたか / アルペジオの位相合わせ用
uint16_t rLoopCnt = 0; uint32_t rSeqEnd = 0xFFFFFFFFu; bool rEnded = false;      // レンダー用(core1専用)
volatile bool loopOn = false; volatile uint16_t loopLo = 0, loopHi = 0;            // 再生中のループ範囲: ステップ位置 [loopLo, loopHi)(MIXの LOOP A/B。保存しない)
volatile uint8_t startPos = 0, ciLeft = 0, gClick = 0;                             // 次に再生を始める位置(使うと0に戻る) / カウントイン中の残りステップ(16→0。クリックだけで曲は鳴らさない) / メトロノームのON(MIXの CLICK)
bool nextJump = true; uint8_t nextLyr = 0;                                         // 次のステップが「飛び込み」(曲の頭・ループの頭・途中から)なら true と、そこで歌う歌詞の位置
Song Snext; volatile bool spOn = false, spPlaylist = false, spReady = false, spChanged = false; volatile uint8_t spPass = 0, spWant = 1; uint8_t spNextIdx = 0, spCur = 0, spVol = 6;   // SONGページの試聴/プレイリスト(core0が操作。曲の入れ替えだけcore1が曲の頭で行う)
const uint8_t GT[9] = {0, 24, 50, 80, 115, 150, 185, 220, 255};
const uint8_t VELG[4] = {0, 110, 200, 255};
const uint8_t SWP[4] = {0, 8, 16, 24};

static inline int32_t clip16(int32_t x) { return x > 32767 ? 32767 : (x < -32768 ? -32768 : x); }
uint32_t hz2inc(float hz) { return (uint32_t)(hz * 4294967296.0f / SR); }
uint32_t rateMs(uint32_t ms) { uint32_t n = ms * SR / 1000; if (n < 1) n = 1; uint32_t r = 452000UL / n; if (r > 65535) r = 65535; if (r < 1) r = 1; return r; }
uint8_t gainOf(uint8_t i) { uint8_t v = S.vol[i]; return GT[v > 8 ? 8 : v]; }

int scaleNote(int root, int sc, int deg) { int n = SCN[sc]; int oct = deg / n; int idx = deg % n; if (idx < 0) { idx += n; oct--; } return root + oct * 12 + SC[sc][idx]; }
int noteToDeg(int note, int root, int sc) { int rel = note - root; int oct = rel / 12; int pc = rel % 12; if (pc < 0) { pc += 12; oct--; } int n = SCN[sc], d = 0; for (int i = 0; i < n; i++) if (SC[sc][i] <= pc) d = i; return oct * n + d; }
void triad(int note, int* o) {
  int base = S.key + 60, sc = S.scale, d = noteToDeg(note, base, sc);
  o[0] = scaleNote(base, sc, d); o[1] = scaleNote(base, sc, d + 2); o[2] = scaleNote(base, sc, d + 4); o[3] = scaleNote(base, sc, d + SCN[sc]);
}

static inline int16_t wave(uint8_t w, uint32_t ph) {
  switch (w) {
    case W_SIN: return sinT[ph >> 24];
    case W_TRI: { int32_t x = (int32_t)(ph >> 16); x = (x < 32768) ? x : (65535 - x); return (int16_t)((x - 16384) * 2); }
    case W_SAW: return (int16_t)((int32_t)(ph >> 16) - 32768);
    case W_SQR: return (ph < 0x80000000u) ? 14000 : -14000;
    case W_PUL: return (ph < 0x40000000u) ? 14000 : -14000;
    case W_NOS: rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (int16_t)(rng >> 16);
    default: { int32_t a = sinT[ph >> 24], b = sinT[(ph << 1) >> 24], c = sinT[(ph * 3) >> 24]; return (int16_t)((a * 4 + b * 2 + c * 2) >> 3); }
  }
}

Voice* allocVoice() {
  Voice* best = &vo[0]; uint32_t be = 0xFFFFFFFFu;
  for (int i = 0; i < NV; i++) {
    if (!vo[i].on) return &vo[i];
    uint32_t e = vo[i].env + (vo[i].stage == ST_R ? 0 : 0x2000000u);
    if (e < be) { be = e; best = &vo[i]; }
  }
  return best;
}

void trigNote(uint8_t trk, uint8_t ii, int note, uint8_t vel, uint8_t gain) {
  if (note < 0) note = 0; if (note > 127) note = 127;
  const Inst& in = INST[ii]; Voice* v = allocVoice(); memset(v, 0, sizeof(Voice));
  v->on = true; v->w1 = in.w1; v->w2 = in.w2; v->mixB = in.mixB;
  v->inc = incTab[note]; v->inc2 = (uint32_t)((int32_t)v->inc + (int32_t)(v->inc >> 8) * in.det); v->ph2 = 0x40000000u;
  if (in.a) { v->stage = ST_A; v->env = 0; v->aInc = 0xFFFFFFu / ((uint32_t)in.a * SR / 1000 + 1); } else { v->stage = ST_D; v->env = 0xFFFFFFu; }
  v->sus = ((uint32_t)in.s) << 16; v->dRate = rateMs(in.d); v->rRate = rateMs(in.r);
  v->cut = in.cut; v->cutEnv = in.cutEnv; v->vib = note > 118 ? 0 : in.vib; v->trk = trk; v->note = note;   // 超高音域(MIDI入力で到達)はビブラート計算が32bitオーバーフローするので無効
  v->vol = ((uint32_t)in.vol * vel >> 8) * gain >> 8;
}
void trigDrum(uint8_t kit, uint8_t lane, uint8_t vel, uint8_t trk) {
  const Dr& d = KIT[kit % NKIT][lane & 7];
  if (d.grp) for (int i = 0; i < NV; i++) if (vo[i].on && vo[i].grp == d.grp) { vo[i].stage = ST_R; vo[i].rRate = 20000; }
  Voice* v = allocVoice(); memset(v, 0, sizeof(Voice));
  v->on = true; v->stage = ST_D; v->env = 0xFFFFFFu; v->w1 = d.w; v->w2 = W_NOS; v->mixB = d.nz;
  v->inc = hz2inc(d.f1); if (d.f0 != d.f1) { v->swOff = (int32_t)hz2inc(d.f0) - (int32_t)v->inc; v->swSh = d.sw; }
  v->dRate = rateMs(d.dec); v->cut = d.cut; v->hp = d.hp; v->grp = d.grp; v->trk = trk;
  v->vol = ((uint32_t)d.vol * VELG[vel & 3] >> 8) * gainOf(trk == 0 ? 0 : 4) >> 8;
}
void trigSample(uint8_t trk, uint16_t si, int note, uint8_t vel, uint8_t gain) {      // サンプル再生 (note=基準音程からの移調)
  if (si >= NSMP) return; if (note < 0) note = 0; if (note > 127) note = 127;
  Voice* v = allocVoice(); memset(v, 0, sizeof(Voice)); v->on = true; v->smp = si + 1;
  float ratio = (note == SMPROOT[si]) ? 1.0f : (float)incTab[note] / (float)incTab[SMPROOT[si]];
  v->inc = (uint32_t)(SMPRATE[si] * 4096.0f / SR * ratio); v->stage = ST_S; v->env = 0xFFFFFFu; v->sus = 0xFFFFFFu; v->rRate = rateMs(40);
  v->vol = ((uint32_t)210 * vel >> 8) * gain >> 8; v->trk = trk; v->note = note;
}
void trigTrk(uint8_t trk, int note, uint8_t vel) {                                  // trk 1..3 = BASS/CHORD/LEAD。サンプル割り当てがあればサンプル声、なければシンセ
  uint8_t sm = S.tsmp[trk - 1];
  if (sm) trigSample(trk, sm - 1, note, vel, gainOf(trk)); else trigNote(trk, S.inst[trk], note, vel, gainOf(trk));
}
void trigDrumLane(uint8_t lane, uint8_t v) {                                         // シーケンサのドラム1レーン。サンプル割り当てがあればそれを鳴らす
  uint8_t sm = S.dsmp[lane & 7];
  if (sm && sm <= NSMP) trigSample(0, sm - 1, SMPROOT[sm - 1], VELG[v & 3], gainOf(0)); else trigDrum(S.inst[0], lane, v, 0);
}
void trigSfx(uint16_t f0, uint16_t f1, uint16_t ms, uint8_t ty) {   // 効果音(タイトル画面・隠し機能・GROOVE BOX の確認音)
  Voice* v = allocVoice(); memset(v, 0, sizeof(Voice));
  v->on = true; v->stage = ST_D; v->env = 0xFFFFFFu; v->w1 = ty ? W_NOS : W_SQR; v->inc = hz2inc(f1 < 20 ? 20 : f1);
  v->swOff = (int32_t)hz2inc(f0 < 20 ? 20 : f0) - (int32_t)v->inc;
  uint32_t n = (uint32_t)ms * SR / 3000; uint8_t sh = 7; while ((1UL << sh) < n && sh < 14) sh++; v->swSh = sh;
  v->dRate = rateMs(ms); v->cut = ty ? 90 : 255; v->vol = ty ? 70 : 105; v->trk = 6;
}
void releaseTrack(uint8_t trk) { for (int i = 0; i < NV; i++) if (vo[i].on && vo[i].trk == trk && vo[i].stage != ST_R) vo[i].stage = ST_R; }
void bumpDrum(uint8_t l) { uint8_t i = (l == 0) ? 0 : ((l == 1 || l == 4 || l == 5) ? 1 : 2); ev[i] = ev[i] + 1; }

static inline uint8_t selIdx(uint8_t t, uint8_t bar) { return S.sel[t][bar & 15] & 7; }                          // 小節ごとのパターン番号
static inline int selTr(uint8_t t, uint8_t bar) { return ((int8_t)(S.sel[t][bar & 15] & 0xF8)) >> 3; }              // 小節ごとの移調(半音, -16..15)
static inline void selSetTr(uint8_t t, uint8_t bar, int tr) { tr = tr < -12 ? -12 : (tr > 12 ? 12 : tr); S.sel[t][bar & 15] = (S.sel[t][bar & 15] & 7) | (uint8_t)((tr & 31) << 3); }
static inline void selSetIdx(uint8_t t, uint8_t bar, uint8_t i) { S.sel[t][bar & 15] = (S.sel[t][bar & 15] & 0xF8) | (i & 7); }
static inline uint8_t drGet(uint8_t pi, uint8_t l, uint8_t st) { return (S.dr[pi & 3][l * 4 + (st >> 2)] >> ((st & 3) * 2)) & 3; }
static inline void drSet(uint8_t pi, uint8_t l, uint8_t st, uint8_t v) { uint8_t& b = S.dr[pi & 3][l * 4 + (st >> 2)]; uint8_t sh = (st & 3) * 2; b = (b & ~(3 << sh)) | ((v & 3) << sh); }
void chordTones(uint8_t cb, int base, int* o) { int q = (cb >> 4) & 7, rt = (cb & 15) + base; for (int k = 0; k < 4; k++) o[k] = rt + CQ[q][k]; }
int bassNote(uint8_t cb, uint8_t code) {
  int q = (cb >> 4) & 7, b = 36 + (cb & 15);
  switch (code) { case 1: return b; case 2: return b + CQ[q][1]; case 3: return b + CQ[q][2]; case 4: return b + 12; case 5: return b + CQ[q][3]; default: return b - 12; }
}
static inline uint8_t pIdx(uint8_t t, uint8_t bar) { return (gAud && t == audTrk) ? audPat : selIdx(t, bar); }   // 試聴中は、対象トラックだけ指定のパターンを使う
uint8_t muteNow() {                                                                // 鳴らさないトラックのbit(0=DRUM 1=BASS 2=CHORD 3=LEAD)。試聴中はミュート/ソロを無視して、SOLOなら対象トラックだけ鳴らす
  if (gAud) return audBand ? 0 : (uint8_t)((~(1 << (audTrk & 3))) & 15);
  uint8_t mute = gMute | ((fxHold >> 6) & 1) | (((fxHold >> 7) & 1) << 1); if (gSolo) mute |= (~gSolo) & 15; return mute;
}
uint32_t leadNoteSamples(uint8_t p) {                                                // p で始まるLEADの音符の長さ(サンプル): 次のタイでないステップの手前まで(スイングも反映)
  uint16_t len = gAud ? 16 : S.bars * 16; if (len < 16) len = 16; uint32_t sw = SWP[S.swing & 3], tot = 0; uint16_t q = p;
  for (uint16_t k = 0; k < len; k++) {
    tot += (q & 1) ? baseStep * (100 - sw) / 100 : baseStep * (100 + sw) / 100;
    q = (q + 1 >= len) ? 0 : q + 1; uint8_t bar = gAud ? (audBar & 15) : ((q >> 4) & 15);
    if (S.ld[pIdx(3, bar)][q & 15] != 128) break; }
  return tot;
}
void trigStep(uint8_t p) {
  uint8_t mute = muteNow();
  if ((gMetro || gClick) && !(p & 3)) trigSfx((p & 15) ? 1000 : 1700, (p & 15) ? 1000 : 1700, 22, 0);
  uint8_t bar = gAud ? (audBar & 15) : ((p >> 4) & 15), st = p & 15, cb = S.chord[bar]; int q = (cb >> 4) & 7, o[4];
  if (!(mute & 1)) { uint8_t pi = pIdx(0, bar) & 3; for (uint8_t l = 0; l < 8; l++) { uint8_t v = drGet(pi, l, st); if (v) { trigDrumLane(l, v); bumpDrum(l); } } }
  if (mute & 2) releaseTrack(1);                                                   // ベース(コードの根音/3度/5度に追従)
  else { uint8_t c = S.bs[pIdx(1, bar) & 3][st]; if (c != 128) { releaseTrack(1); if (c) { trigTrk(1, iclamp(bassNote(cb, c) + selTr(1, bar), 1, 127), 255); ev[3] = ev[3] + 1; } } }
  if (mute & 4) releaseTrack(2);                                                   // コード(品質に応じた和音/アルペジオ)
  else {
    uint8_t c = S.cr[pIdx(2, bar) & 3][st], md = S.tmode[1]; chordTones(cb, 48, o); { int tr = selTr(2, bar); if (tr) for (int k = 0; k < 4; k++) o[k] = iclamp(o[k] + tr, 1, 127); }
    if (md == 2) { releaseTrack(2); if (c) { trigTrk(2, o[st & 3], 255); ev[4] = ev[4] + 1; } }
    else if (c != 128) { releaseTrack(2); if (c) {
      if (md == 1) { trigTrk(2, o[0], 190); trigTrk(2, o[1], 190); trigTrk(2, (q >= 2 && q <= 4) ? o[3] : o[2], 190); }
      else trigTrk(2, o[0], 255);
      ev[4] = ev[4] + 1; } }
  }
  if (mute & 8) { releaseTrack(3); vocOff(); }                                     // リード
  else { uint8_t n = S.ld[pIdx(3, bar)][st]; if (n != 128) { releaseTrack(3);
    if (S.voc[0]) { if (n) { vocNote(iclamp(n + selTr(3, bar), 1, 127), vocTake()); if (vPn) vocGroup(leadNoteSamples(p)); ev[5] = ev[5] + 1; } else vocOff(); }       // 歌声ON: LEADは歌う(歌詞を1音ずつ使う)
    else if (n) { trigTrk(3, iclamp(n + selTr(3, bar), 1, 127), 255); ev[5] = ev[5] + 1; } } }
}
// ---- ARPEGGIATOR (core1): 押さえている音を、曲のテンポに同期して1音ずつ鳴らす ----
//  速さ = 16分音符(baseStep)の ARN/ARD 倍: 1/4, 1/4T, 1/8, 1/8T, 1/16, 1/16T, 1/32, 1/32T。 再生中は曲のグリッドに揃え(半小節ごとに位相合わせ)、停止中は最初の音で即発音。
struct ArpN { uint8_t n, v, src, held; };                                           // 音 / ベロシティ / 0=シンセ,n=サンプルn-1 / 指で押さえている(ラッチ時は離しても残る)
ArpN arpN[16]; uint8_t arpCnt = 0, arpSrt[16];                                      // 押した順の音 / ピッチ順の並び(arpNの添字)
uint32_t arpAcc = 0, arpTickN = 0, arpOffCnt = 0, arpRng = 2463534242u; bool arpOdd = false, arpSnd = false, arpWas = false; int arpCur = 0;
const uint8_t ARN[8] = { 4, 8, 2, 4, 1, 2, 1, 1 }, ARD[8] = { 1, 3, 1, 3, 1, 3, 2, 3 }, ARG[5] = { 20, 40, 60, 80, 100 };
void arpSort() {
  for (uint8_t i = 0; i < arpCnt; i++) arpSrt[i] = i;
  for (uint8_t i = 1; i < arpCnt; i++) { uint8_t x = arpSrt[i], j = i; while (j > 0 && arpN[arpSrt[j - 1]].n > arpN[x].n) { arpSrt[j] = arpSrt[j - 1]; j--; } arpSrt[j] = x; }
}
void arpRel() {                                                                     // 鳴らしている音を離す
  if (!arpSnd) return;
  for (int i = 0; i < NV; i++) if (vo[i].on && vo[i].trk == 4 && vo[i].note == arpCur && vo[i].stage != ST_R) vo[i].stage = ST_R;
  arpSnd = false;
}
void arpEvent(uint8_t t, uint8_t a, uint8_t b, uint8_t c) {                         // t=7: 鍵を押した(a=0シンセ/n=サンプル, b=音, c=強さ)  t=8: 離した(b=音, 255=全消去, 254=全部離した)
  if (t == 7) {
    if (!arpOn) return;
    bool any = false; for (uint8_t i = 0; i < arpCnt; i++) if (arpN[i].held) any = true;
    if (arpLatch && !any) arpCnt = 0;                                               // ラッチ: 全部離したあとの新しい和音は前の音を置き換える
    int f = -1; for (uint8_t i = 0; i < arpCnt; i++) if (arpN[i].n == b) f = i;
    if (f >= 0) { arpN[f].v = c; arpN[f].src = a; arpN[f].held = 1; }
    else if (arpCnt < 16) { arpN[arpCnt].n = b; arpN[arpCnt].v = c; arpN[arpCnt].src = a; arpN[arpCnt].held = 1; arpCnt++; if (arpCnt == 1) arpTickN = 0; }
  } else if (b == 255) arpCnt = 0;
  else if (b == 254) { if (arpLatch) { for (uint8_t i = 0; i < arpCnt; i++) arpN[i].held = 0; } else arpCnt = 0; }
  else { for (uint8_t i = 0; i < arpCnt; i++) if (arpN[i].n == b) { if (arpLatch) arpN[i].held = 0; else { for (uint8_t k = i; k + 1 < arpCnt; k++) arpN[k] = arpN[k + 1]; arpCnt--; } break; } }
  arpSort();
}
void arpFire() {                                                                    // 1音鳴らす
  if (!arpCnt) return;
  uint8_t r = arpRate & 7, n0 = arpCnt, oc = arpOct < 1 ? 1 : (arpOct > 4 ? 4 : arpOct); uint16_t L = n0 * oc, k;
  switch (arpMode) {
    case 1: k = L - 1 - arpTickN % L; break;                                         // DOWN
    case 2: if (L < 2) k = 0; else { uint16_t per = 2 * L - 2, q = arpTickN % per; k = q < L ? q : per - q; } break;   // UP-DOWN (端の音は重ねない)
    case 4: arpRng ^= arpRng << 13; arpRng ^= arpRng >> 17; arpRng ^= arpRng << 5; k = (arpRng >> 8) % L; break;       // RANDOM
    default: k = arpTickN % L; break;                                                // UP / ORDER
  }
  arpTickN++;
  const ArpN& a = arpN[(arpMode == 3) ? (k % n0) : arpSrt[k % n0]];                  // ORDER=押した順 / 他=ピッチ順
  int n = a.n + 12 * (k / n0); if (n > 127) n = a.n;
  arpRel();                                                                         // ゲート100%のときは前の音をここで切る(レガート)
  if (a.src) trigSample(4, a.src - 1, n, a.v, gainOf(4)); else trigNote(4, S.inst[5], n, a.v, gainOf(4));
  ev[6] = ev[6] + 1; arpCur = n; arpSnd = true;
  uint32_t per = baseStep * ARN[r] / ARD[r]; arpOffCnt = per * ARG[arpGate > 4 ? 4 : arpGate] / 100; if (!arpOffCnt) arpOffCnt = 1;
  if (gPlay) {                                                                      // REC用: ステップの境目(±8サンプル)に乗った音だけ core0 へ渡す
    int rp = -1;
    if (stepCnt <= 8) rp = gPos; else if (stepLenCur > stepCnt && stepLenCur - stepCnt <= 8) rp = nextPos;
    uint8_t nx = (arpQh + 1) & 7; if (rp >= 0 && nx != arpQt) { arpQn[arpQh] = n; arpQp[arpQh] = (uint8_t)rp; arpQh = nx; }
  }
}
void arpRun() {                                                                     // 毎サンプル呼ぶ
  if (arpSnd && arpOffCnt && --arpOffCnt == 0) arpRel();                              // ゲート時間が来たら離す
  if (!arpOn) { arpWas = false; arpAcc = 0; arpCnt = 0; return; }
  uint8_t r = arpRate & 7; uint32_t T = baseStep * ARN[r], Tc = T; uint8_t den = ARD[r];
  if (r == 4) { uint32_t sw = SWP[S.swing & 3]; Tc = arpOdd ? T * (100 - sw) / 100 : T * (100 + sw) / 100; }   // 1/16だけ曲のスウィングに合わせる
  if (!arpWas) {                                                                    // ONになった瞬間: 再生中なら曲のグリッドに位相を合わせる
    arpWas = true; arpOdd = false; arpAcc = 0;
    if (gPlay) { uint32_t tot = ((uint32_t)(gPos & 7) * baseStep + stepCnt) * den; arpOdd = (T ? (tot / T) & 1 : 0); arpAcc = T ? tot % T : 0; }
  }
  bool tick = false;
  if (gPlay) {
    if (stepHit && (stepHitP & 7) == 0) {                                           // 半小節ごとに位相合わせ: 直前(誤差16サンプル以内)に鳴らしていたら鳴らさない
      if (arpForce || arpAcc >= (uint32_t)den * 16) tick = true;
      arpForce = false; arpAcc = 0; arpOdd = false;
    } else { arpAcc += den; if (arpAcc >= Tc) { arpAcc -= Tc; tick = true; arpOdd = !arpOdd; } }
  } else {
    arpForce = false;
    if (!arpCnt) arpAcc = Tc > (uint32_t)den * 384 ? Tc - (uint32_t)den * 384 : 0;  // 待機中: 最初の音から約12ms後に開始(和音の音が揃うのを待つ)。以降は正確に周期どおり
    else { arpAcc += den; if (arpAcc >= Tc) { arpAcc -= Tc; tick = true; arpOdd = !arpOdd; } }
  }
  if (tick) arpFire();
}
static uint8_t lyrAdv(uint8_t lp) {                                                  // 歌詞を1音符ぶん進めたあとの位置(vocTake と同じ規則。副作用なし)
  lp = lyrSkip(lp); uint8_t c = vocLyr(lp); if (lp < 255) lp++;
  if (!S.voc[14] && isMora(c)) for (uint8_t n = 0; n < VGMAX - 1 && lp + 1 < S.lyrN && S.lyr[lp] == SYL_JOIN && isMora(S.lyr[lp + 1]); n++) lp += 2;
  return lp;
}
uint8_t lyrBefore(uint16_t pos) {                                                    // 曲の頭から数えて、位置 pos の手前までに歌い終わる歌詞の位置(途中の小節から始めるとき/ループの頭に戻るとき)
  if (!S.voc[0] || pos == 0) return 0; uint8_t lp = 0;
  for (uint16_t p = 0; p < pos && p < 256; p++) { uint8_t n = S.ld[pIdx(3, (p >> 4) & 15)][p & 15]; if (n > 0 && n < 128) lp = lyrAdv(lp); }
  return lp;
}
void vocLook() {                                                                     // 次のステップがLEADの音符の頭なら、その歌詞の子音を先に始める
  if (muteNow() & 8) return;
  uint8_t q = nextPos, bar = gAud ? (audBar & 15) : ((q >> 4) & 15), st = q & 15, n = S.ld[pIdx(3, bar)][st]; if (n == 0 || n >= 128) return;
  vocPre(vocLyr(lyrSkip(nextJump ? nextLyr : lyrPos)), iclamp(n + selTr(3, bar), 1, 127));
}
void seqTick() {
  if (seqCmd) {
    uint8_t c = seqCmd; seqCmd = 0;
    if (c == 3) { gPlay = false; gAud = true; gPhase = 0; for (int t = 1; t <= 3; t++) releaseTrack(t); vocOff(); nextPos = 0; stepCnt = stepLenCur; lyrPos = 0; vPreOn = false; nextJump = true; nextLyr = 0; ciLeft = 0; }   // パターン試聴ループ開始(曲が鳴っていたら止める)
    else if (c == 1 || c == 5) {                                                   // 曲の再生開始(5 = 1小節のカウントインのあと)。startPos から(0なら頭から)
      uint8_t sp = startPos; startPos = 0; gAud = false; gPlay = true; nextPos = sp; nextJump = true; nextLyr = lyrBefore(sp); stepCnt = stepLenCur; arpRoot[0] = arpRoot[1] = arpRoot[2] = 0; arpForce = true; lyrPos = nextLyr; vPreOn = false; spPass = 0; ciLeft = (c == 5) ? 16 : 0; }
    else { gAud = false; gPlay = false; gPhase = 0; ciLeft = 0; for (int t = 1; t <= 3; t++) releaseTrack(t); vocOff(); }
  }
  if (!gPlay && !gAud) return;
  if (S.voc[0]) { uint32_t pre = VPRE_MS * 32; if (pre + 8 > stepLenCur) pre = stepLenCur > 8 ? stepLenCur - 8 : 0; if (pre && stepCnt + pre == stepLenCur) vocLook(); }   // 歌声: 次の拍の約50ms前に子音を始める
  if (++stepCnt >= stepLenCur) {
    stepCnt = 0;
    if (ciLeft) { uint8_t k = 16 - ciLeft; if (!(k & 3)) trigSfx(k ? 1000 : 1700, k ? 1000 : 1700, 22, 0); gPos = nextPos; ciLeft--; stepLenCur = baseStep; return; }   // カウントイン: 1小節ぶんクリックだけ
    uint8_t p = nextPos;
    if (rMode == 2 && p == 0) {                                                    // レンダー: 指定周回数に達したら止める(以降は余韻のみ)
      if (rLoopCnt >= rLoops) { gPlay = false; gPhase = 0; for (int t = 1; t <= 3; t++) releaseTrack(t); vocOff(); rSeqEnd = rDone; rEnded = true; return; }
      rLoopCnt++;
    }
    if (spPlaylist && p == 0) {                                                    // プレイリスト: 曲の頭で、回数に達していて次の曲が用意できていれば、途切れなく入れ替える
      if (spPass >= spWant && spReady) { for (int t = 1; t <= 3; t++) releaseTrack(t); vocOff(); memcpy(&S, &Snext, sizeof S); S.vol[5] = spVol; spCur = spNextIdx; spReady = false; spChanged = true; spPass = 1; updFx(); }
      else if (spPass < 255) spPass++;
    }
    if (nextJump) lyrPos = nextLyr;                                                // 曲の頭 / ループの頭 / 途中から始めたとき、歌詞の位置をそこに合わせる
    gPos = p; trigStep(p); stepHit = true; stepHitP = p;
    uint16_t len = gAud ? 16 : S.bars * 16; if (len < 16) len = 16; uint16_t np = p + 1; bool jmp = false; if (np >= len) { np = 0; jmp = true; }
    if (loopOn && !gAud && !rMode && !spOn) { uint16_t hi = loopHi > len ? len : loopHi; if (np >= hi || np < loopLo) { np = loopLo; jmp = true; } }   // ループ範囲(MIXの LOOP A/B): 終わりまで来たら頭へ
    nextPos = (uint8_t)np; nextJump = jmp; nextLyr = jmp ? lyrBefore(np) : 0;
    uint32_t sw = SWP[S.swing & 3]; stepLenCur = (p & 1) ? baseStep * (100 - sw) / 100 : baseStep * (100 + sw) / 100;
  }
  if ((stepCnt & 63) == 0) gPhase = (uint8_t)((stepCnt * 256) / stepLenCur);
}

// ---- エフェクト ----
int16_t dlBuf[32768]; uint16_t dlW = 0; int32_t dlT = 8000, dlFb = 120;
int16_t cbuf[4][984]; const uint16_t CL[4] = {810, 862, 927, 984}; uint16_t ci[4]; int32_t clp[4];
int16_t abuf[2][403]; const uint16_t AL[2] = {403, 320}; uint16_t ai[2];
const uint16_t MKTAB[9] = {8, 14, 22, 34, 52, 80, 120, 180, 256};
const uint8_t DLYLV[5] = {0, 45, 90, 140, 200}, REVLV[5] = {0, 50, 95, 150, 220}, DLYMUL[4] = {1, 2, 3, 4};
const uint8_t CRDIV[4] = {1, 2, 4, 8}, CRSH[4] = {0, 4, 7, 9};
uint8_t distLv, crushLv, dlyLv, revLv, crushCnt; int32_t mkT = 256, mkCur = 256 << 8, mlp, crushHold, mg = 150; uint8_t fxCnt;

// ---- ステレオ・パン (v28) ----
// 全部センター かつ WIDE=0 のあいだは stOn=false で、今までのモノ経路(L=R)をそのまま通る(ビット一致)。
// パンを使うと stOn=true になり、ボイスをトラックごとのゲインで左右に振り分け、CRSH/DIST/FILT は左右別に通す。
const int16_t PANG[5][2] = { { 256, 0 }, { 256, 96 }, { 256, 256 }, { 96, 256 }, { 0, 256 } };   // パン -2..+2 の(左,右)ゲイン(256=等倍)。バランス式: センターは左右とも等倍、振ると反対側だけ下がる(L1/R1は約-8dB、L2/R2は0)
int16_t panGL[7] = { 256, 256, 256, 256, 256, 256, 256 }, panGR[7] = { 256, 256, 256, 256, 256, 256, 256 };   // 現在のゲイン(trk 0..6。trk5=パッドのドラム=PAD、trk6=効果音/クリック=常にセンター)
int16_t panTL[7] = { 256, 256, 256, 256, 256, 256, 256 }, panTR[7] = { 256, 256, 256, 256, 256, 256, 256 };   // 目標のゲイン(panStepが1msごとに現在値を近づける)
bool stOn = false, stForce = false; uint8_t wideLv = 0; volatile uint8_t rCh = 1;                                              // ステレオ経路を使うか / FXの広がり(0..2) / レンダーのチャンネル数(1か2)
int32_t crushHoldR, mlpR, mixL, mixR; int16_t abufR[2][403]; const uint16_t RAL[2] = { 373, 293 }; uint16_t aiR[2];   // 右チャンネルのFX状態 / ミックス結果 / 右のオールパス
bool songStereo(const Song& s) { if (s.wide) return true; for (int i = 0; i < 5; i++) if (s.pan[i]) return true; return false; }   // この曲はステレオ出力が要るか(WAV書き出しのチャンネル数の判定)
void panTargets() {
  for (int t = 0; t < 7; t++) { int p = 0; if (!fxBypass && t < 6) { p = S.pan[t == 5 ? 4 : t]; if (p < -2 || p > 2) p = 0; } panTL[t] = PANG[p + 2][0]; panTR[t] = PANG[p + 2][1]; }
  wideLv = (fxBypass || S.wide > 2) ? 0 : S.wide;
}
void panStep() {                                                                    // 1msごと: ゲインを目標へ近づける(時定数約16ms。最後は1ずつ詰めるので必ず一致する)→パンを動かしてもプツッと鳴らない
  bool any = wideLv != 0 || stForce;                                                 // stForce: テスト用(全部センターでもステレオ経路を通す)
  for (int t = 0; t < 7; t++) {
    int32_t d = panTL[t] - panGL[t]; if (d) { int32_t st = d / 16; if (!st) st = d > 0 ? 1 : -1; panGL[t] = (int16_t)(panGL[t] + st); }
    d = panTR[t] - panGR[t]; if (d) { int32_t st = d / 16; if (!st) st = d > 0 ? 1 : -1; panGR[t] = (int16_t)(panGR[t] + st); }
    if (panGL[t] != 256 || panGR[t] != 256 || panTL[t] != 256 || panTR[t] != 256) any = true;
  }
  outStepTick();
  if (any && !stOn) { crushHoldR = crushHold; mlpR = mlp; }                         // モノ→ステレオに切り替わる瞬間: 右のFX状態を左に合わせる(L=Rのまま続く)
  stOn = any;
}
// ---- 出力ボリューム (v29): FXの後ろ(スピーカー出力の直前)にかける。WAV書き出し(レンダーのリング)には効かない ----
const int16_t OVG[17] = { 0, 4, 8, 13, 18, 26, 34, 46, 61, 81, 102, 128, 152, 181, 215, 256, 341 };   // 段0〜16のゲイン(256=等倍): 無音 -36 -30 -26 -23 -20 -17.5 -15 -12.5 -10 -8 -6 -4.5 -3 -1.5 0 +2.5 dB。段15=今までの初期値(MSTR 6)と同じ音量、段16=今までの最大
int32_t outGT = 256, outGC = 256;                                                   // 出力ゲインの目標 / 現在値(1msごとに近づける=段を変えてもプツッと鳴らない)
void outStepTick() { int32_t t = OVG[outStep > 16 ? 16 : outStep]; outGT = t; int32_t d = t - outGC; if (d) { int32_t st = d / 16; if (!st) st = d > 0 ? 1 : -1; outGC += st; } }
static inline int16_t outScale(int16_t x) { return (int16_t)clip16(((int32_t)x * outGC) >> 8); }   // 等倍(256)なら入力そのまま(ビット一致)
void volStep(int d) { int v = (int)outStep + d; if (v < 0) v = 0; if (v > 16) v = 16; outStep = (uint8_t)v; volUntil = millis() + 1200; }   // 出力ボリュームを d 段動かし、画面に VOL を約1.2秒出す
void panSnap() { panTargets(); for (int t = 0; t < 7; t++) { panGL[t] = panTL[t]; panGR[t] = panTR[t]; } panStep(); }   // 滑らかに動かさず今すぐ目標にする(レンダー開始用)

void updFx() {
  panTargets();
  uint16_t bp = S.bpm; if (bp < 40) bp = 40; baseStep = SR * 15UL / bp;
  if (fxBypass) { distLv = crushLv = dlyLv = revLv = 0; mkT = 256; mg = 150; return; }
  uint8_t h = fxHold; distLv = S.fx[0] & 3; if (h & 8) distLv = (distLv + 2 > 3) ? 3 : distLv + 2;
  crushLv = S.fx[1] & 3; if ((h & 16) && crushLv < 2) crushLv = 2;
  uint8_t f = S.fx[2] > 8 ? 8 : S.fx[2]; if ((h & 2) && f > 2) f = 2; mkT = MKTAB[f];
  dlyLv = S.fx[3] > 4 ? 4 : S.fx[3]; if (h & 1) dlyLv = (dlyLv + 3 > 4) ? 4 : dlyLv + 3;
  dlFb = 120; if (h & 32) { if (dlyLv < 3) dlyLv = 3; dlFb = 215; }
  uint32_t dt = baseStep * DLYMUL[S.fx[4] & 3]; dlT = dt > 32000 ? 32000 : dt;
  revLv = S.fx[5] > 4 ? 4 : S.fx[5]; if (h & 4) revLv = 4;
  mg = 144;                                                                         // FXの前のゲインは固定(v29〜): 音量つまみ(outStep)で歪み方が変わらないように。聴く音量は出力段(outGC)で変える
}
int32_t reverb(int32_t in) {
  int32_t rin = in >> 2, sum = 0;
  for (int c = 0; c < 4; c++) {
    int32_t y = cbuf[c][ci[c]]; clp[c] += ((y - clp[c]) * 100) >> 8;
    cbuf[c][ci[c]] = (int16_t)clip16(rin + ((clp[c] * 205) >> 8)); if (++ci[c] >= CL[c]) ci[c] = 0; sum += y;
  }
  int32_t o = sum >> 2;
  for (int a = 0; a < 2; a++) { int32_t b = abuf[a][ai[a]]; abuf[a][ai[a]] = (int16_t)clip16(o + (b >> 1)); if (++ai[a] >= AL[a]) ai[a] = 0; o = b - o; }
  return o;
}
void reverb2(int32_t in, int32_t& oL, int32_t& oR) {                              // ステレオ・リバーブ: コム4本を2本ずつ左右に振り分け、オールパスは左右別(WIDE=2)
  int32_t rin = in >> 2, y[4];
  for (int c = 0; c < 4; c++) {
    y[c] = cbuf[c][ci[c]]; clp[c] += ((y[c] - clp[c]) * 100) >> 8;
    cbuf[c][ci[c]] = (int16_t)clip16(rin + ((clp[c] * 205) >> 8)); if (++ci[c] >= CL[c]) ci[c] = 0;
  }
  int32_t l = ((y[0] + y[2]) * 181) >> 9, r = ((y[1] + y[3]) * 181) >> 9;   // 2本の平均 x 0.707: 無相関なコムの平均は4本より約+3dB大きくなるので、モノのリバーブと同じ音量に揃える
  for (int a = 0; a < 2; a++) { int32_t b = abuf[a][ai[a]]; abuf[a][ai[a]] = (int16_t)clip16(l + (b >> 1)); if (++ai[a] >= AL[a]) ai[a] = 0; l = b - l; }
  for (int a = 0; a < 2; a++) { int32_t b = abufR[a][aiR[a]]; abufR[a][aiR[a]] = (int16_t)clip16(r + (b >> 1)); if (++aiR[a] >= RAL[a]) aiR[a] = 0; r = b - r; }
  oL = l; oR = r;
}
static inline __attribute__((always_inline)) void mixCore(const bool st) {          // 全ボイスを合算。st=false: 今までのモノ(mixL) / st=true: トラックごとのパンで左右別々に(mixL, mixR)
  lfoPh += 738200; int32_t lfo = sinT[lfoPh >> 24], accL = 0, accR = 0;
  for (int i = 0; i < NV; i++) {
    Voice& v = vo[i]; if (!v.on) continue;
    switch (v.stage) {
      case ST_A: v.env += v.aInc; if (v.env >= 0xFFFFFFu) { v.env = 0xFFFFFFu; v.stage = ST_D; } break;
      case ST_D: { uint32_t df = v.env - v.sus, dc = ((df >> 8) * v.dRate) >> 8; if (!dc) dc = 1;
                   if (dc >= df || df < 4096) { v.env = v.sus; v.stage = ST_S; } else v.env -= dc; } break;
      case ST_R: { uint32_t dc = ((v.env >> 8) * v.rRate) >> 8; if (!dc) dc = 1;
                   if (v.env > dc + 8192) v.env -= dc; else { v.on = false; continue; } } break;
    }
    if (v.stage == ST_S && v.sus < 8192) { v.on = false; continue; }
    if (v.smp) {                                                                   // サンプル声: 線形補間で再生
      uint32_t si = v.smp - 1, i = v.ph >> 12; if (i + 1 >= SMPLEN[si]) { v.on = false; continue; }
      const int16_t* dd = SMPDATA + SMPOFF[si]; int32_t s0 = dd[i], s1 = dd[i + 1], s = s0 + (((s1 - s0) * (int32_t)(v.ph & 4095)) >> 12);
      v.ph += v.inc; s = (s * (int32_t)(v.env >> 9)) >> 15; s = (s * (int32_t)v.vol) >> 8; if (st) { uint8_t g = v.trk > 6 ? 6 : v.trk; accL += (s * panGL[g]) >> 8; accR += (s * panGR[g]) >> 8; } else accL += s; continue;
    }
    uint32_t inc = v.inc;
    if (v.swOff) { v.swOff -= v.swOff >> v.swSh; if (v.swOff < 2 && v.swOff > -2) v.swOff = 0; inc = (uint32_t)((int32_t)inc + v.swOff); }
    if (v.vib) { int32_t dv = (((int32_t)(v.inc >> 10) * (lfo >> 4)) >> 6) * v.vib >> 8; inc = (uint32_t)((int32_t)inc + dv); }
    v.ph += inc; int32_t s = wave(v.w1, v.ph);
    if (v.mixB) { v.ph2 += v.inc2 + (inc - v.inc); s = (s * (255 - v.mixB) + wave(v.w2, v.ph2) * v.mixB) >> 8; }
    int32_t k = v.cut + ((v.cutEnv * (int32_t)(v.env >> 16)) >> 8); if (k > 255) k = 255;
    if (k < 250) { v.lp += ((s - v.lp) * k) >> 8; s = v.hp ? s - v.lp : v.lp; } else v.lp = s;
    s = (s * (int32_t)(v.env >> 9)) >> 15; s = (s * (int32_t)v.vol) >> 8; if (st) { uint8_t g = v.trk > 6 ? 6 : v.trk; accL += (s * panGL[g]) >> 8; accR += (s * panGR[g]) >> 8; } else accL += s;
  }
  mixL = accL; mixR = accR;
}
int32_t mixVoices() { mixCore(false); return mixL; }

void setup1() {
  for (int i = 0; i < 256; i++) sinT[i] = (int16_t)(sinf(i * 6.2831853f / 256.0f) * 32000.0f);
  for (int n = 0; n < 128; n++) incTab[n] = (uint32_t)(440.0f * powf(2.0f, (n - 69) / 12.0f) * 4294967296.0f / SR);
  i2s.setBCLK(17); i2s.setDATA(19); i2s.setBitsPerSample(16); i2s.begin(SR);
}
static inline int32_t distOne(int32_t x) { int32_t t = clip16(x << distLv), t2 = (t * t) >> 15, t3 = (t2 * t) >> 15; return ((3 * t - t3) >> 1) * (256 - distLv * 28) >> 8; }
void genSampleLR(int16_t& oL, int16_t& oR) {                                      // 1サンプル生成(イベント処理+シーケンサ+ミックス+FX)。左右を返す
  if (eqL != eqH) {
    uint8_t t = eqT[eqL]; uint16_t a = eqA[eqL], b = eqB[eqL], c = eqC[eqL];
    if (t == 1) { trigNote(4, a, b, c, gainOf(4)); ev[6] = ev[6] + 1; }
    else if (t == 2) {                                                                  // ドラムパッド/編集音: d=1のときはサンプル割り当てを反映
      uint8_t sm = eqD[eqL] ? S.dsmp[b & 7] : 0;
      if (sm && sm <= NSMP) trigSample(5, sm - 1, SMPROOT[sm - 1], VELG[c & 3], gainOf(4)); else trigDrum(a, b, c, 5);
      bumpDrum(b); ev[7] = ev[7] + 1; }
    else if (t == 7 || t == 8) arpEvent(t, (uint8_t)a, (uint8_t)b, (uint8_t)c);
    else if (t == 10) vocOff();
    else if (t == 9) vocAudition((uint8_t)a, (int)b, (int)c * 10);                      // 歌声の試聴(a=かなコード b=音 c=長さ/10ms)
    else if (t == 3) { for (int i = 0; i < NV; i++) if (vo[i].on && vo[i].trk == 4 && vo[i].note == b && vo[i].stage != ST_R) vo[i].stage = ST_R; }
    else if (t == 4) { for (int i = 0; i < NV; i++) vo[i].on = false; }
    else if (t == 5) trigSfx(a, b, c, eqD[eqL]);
    else if (t == 6) { if (eqD[eqL]) { trigSample(5, a, b, c, gainOf(4)); ev[7] = ev[7] + 1; } else { trigSample(4, a, b, c, gainOf(4)); ev[6] = ev[6] + 1; } }
    eqL = (eqL + 1) & 63;
  }
  stepHit = false; seqTick(); arpRun();
  if ((++fxCnt & 127) == 0) updFx();
  if (++vT32 >= 32) { vT32 = 0; vocCtl(); panStep(); }
  if (stOn) {                                                                          // ---- ステレオ経路(パンかWIDEを使っているとき) ----
    mixCore(true); int32_t vs = vocSample();                                           // 歌声はLEADのパンに従う
    int32_t xL = ((mixL + ((vs * panGL[3]) >> 8)) * mg) >> 8, xR = ((mixR + ((vs * panGR[3]) >> 8)) * mg) >> 8;
    if (crushLv) { if (++crushCnt >= CRDIV[crushLv]) { crushCnt = 0; crushHold = xL; crushHoldR = xR; } xL = (crushHold >> CRSH[crushLv]) << CRSH[crushLv]; xR = (crushHoldR >> CRSH[crushLv]) << CRSH[crushLv]; }
    if (distLv) { xL = distOne(xL); xR = distOne(xR); }
    mkCur += ((mkT << 8) - mkCur) >> 10; int32_t mk = mkCur >> 8;
    if (mk < 250) { mlp += ((xL - mlp) * mk) >> 8; xL = mlp; mlpR += ((xR - mlpR) * mk) >> 8; xR = mlpR; } else { mlp = xL; mlpR = xR; }
    int32_t m = (xL + xR) >> 1, dL = dlBuf[(uint16_t)(dlW - dlT) & 32767], dR = wideLv ? dlBuf[(uint16_t)(dlW - (dlT >> 1)) & 32767] : dL;   // DLYは左右の合算を1本のバッファに入れ、WIDE>=1なら右だけ半分の位置から取り出す(ピンポン)
    dlBuf[dlW] = (int16_t)clip16(m + ((dL * dlFb) >> 8)); dlW = (dlW + 1) & 32767; xL += (dL * DLYLV[dlyLv]) >> 8; xR += (dR * DLYLV[dlyLv]) >> 8;
    if (revLv) { int32_t rl, rr; if (wideLv >= 2) reverb2((xL + xR) >> 1, rl, rr); else rl = rr = reverb((xL + xR) >> 1); xL += (rl * REVLV[revLv]) >> 8; xR += (rr * REVLV[revLv]) >> 8; }
    oL = (int16_t)clip16(xL); oR = (int16_t)clip16(xR); return;
  }
  int32_t x = ((mixVoices() + vocSample()) * mg) >> 8;                                   // 歌声はミキサーの合計に加える(マスター音量とFXを通る)
  if (crushLv) { if (++crushCnt >= CRDIV[crushLv]) { crushCnt = 0; crushHold = x; } x = (crushHold >> CRSH[crushLv]) << CRSH[crushLv]; }
  if (distLv) { int32_t t = clip16(x << distLv), t2 = (t * t) >> 15, t3 = (t2 * t) >> 15; x = ((3 * t - t3) >> 1) * (256 - distLv * 28) >> 8; }
  mkCur += ((mkT << 8) - mkCur) >> 10; int32_t mk = mkCur >> 8;
  if (mk < 250) { mlp += ((x - mlp) * mk) >> 8; x = mlp; } else mlp = x;
  int32_t d = dlBuf[(uint16_t)(dlW - dlT) & 32767];
  dlBuf[dlW] = (int16_t)clip16(x + ((d * dlFb) >> 8)); dlW = (dlW + 1) & 32767; x += (d * DLYLV[dlyLv]) >> 8;
  if (revLv) x += (reverb(x) * REVLV[revLv]) >> 8;
  oL = oR = (int16_t)clip16(x);
}
int16_t genSample() { int16_t l, r; genSampleLR(l, r); return l; }                 // (テスト/互換用)左チャンネルだけ返す。センターのときはモノ出力そのもの
void renderBegin() {                                                                // レンダー開始: 音声状態を初期化して曲の頭から再生(毎回同じ結果になる)
  for (int i = 0; i < NV; i++) vo[i].on = false;
  memset(dlBuf, 0, sizeof dlBuf); memset(cbuf, 0, sizeof cbuf); memset(abuf, 0, sizeof abuf); memset(ci, 0, sizeof ci); memset(ai, 0, sizeof ai); memset(clp, 0, sizeof clp);
  dlW = 0; mlp = 0; crushHold = 0; crushCnt = 0; lfoPh = 0; rng = 2463534242u; fxCnt = 0; eqL = eqH;
  memset(abufR, 0, sizeof abufR); memset(aiR, 0, sizeof aiR); mlpR = 0; crushHoldR = 0;
  gPlay = false; gMetro = 0; fxHold = 0; updFx(); panSnap(); mkCur = mkT << 8; stepLenCur = baseStep;
  vocReset(); arpCnt = 0; arpSnd = false; arpWas = false; arpAcc = 0; arpOdd = false; arpOffCnt = 0; arpForce = false; stepHit = false;
  rHead = 0; rTail = 0; rDone = 0; rLoopCnt = 0; rEnded = false; rSeqEnd = 0xFFFFFFFFu;
  seqCmd = 1; rMode = 2;
}
void loop1() {
  if (rMode == 1) renderBegin();
  if (rMode == 2) {
    if (rHead - rTail + rCh > RBUF) { i2s.write((int16_t)0); i2s.write((int16_t)0); return; }   // リングが満杯(PC側が遅い): 生成を止めて待つ(WAVには影響しない)。ステレオは1サンプルに2要素
    int16_t l, r; genSampleLR(l, r);
    if (rEnded && rDone >= rSeqEnd + rTailN) rMode = 3;                              // 曲の終わり + 余韻まで生成した(このサンプルは含めない)
    else { rbuf[rHead & (RBUF - 1)] = l; if (rCh == 2) rbuf[(rHead + 1) & (RBUF - 1)] = r; __asm__ volatile("" ::: "memory"); rHead = rHead + rCh; rDone = rDone + 1; }   // ステレオは L,R の順に並べる(出力ボリュームはかけない)
    i2s.write(outScale(l)); i2s.write(outScale(r)); return;                        // 同じ音をスピーカーでもモニターする(実時間ペース。こちらには出力ボリュームがかかる)
  }
  int16_t l, r; genSampleLR(l, r); i2s.write(outScale(l)); i2s.write(outScale(r));
}

// ---- core0側API ----
void pushEv(uint8_t t, uint16_t a, uint16_t b, uint16_t c, uint8_t d) {
  uint8_t n = (eqH + 1) & 63; if (n == eqL) return;
  eqT[eqH] = t; eqA[eqH] = a; eqB[eqH] = b; eqC[eqH] = c; eqD[eqH] = d; eqH = n;
}
void snd(uint16_t f0, uint16_t f1, uint16_t ms, uint8_t ty) { pushEv(5, f0, f1, ms, ty); }
void snd(uint16_t f0, uint16_t f1, uint16_t ms) { pushEv(5, f0, f1, ms, 0); }
