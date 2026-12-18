// ====================================================================
//  EDIT TOOLS (EDITページで Y をタップして開く) : パターン/範囲に対する編集操作
//   範囲: Yを押しながら L/R で選択(未選択ならパターン全体)。 メニュー: U/D=操作 L/R=値 A=実行 B/Y=閉じる
//   UNDO / REDO(32段。曲の音符・コード・小節の並びすべてが対象) / CLEAR / COPY / PASTE / DUPLICATE TO / SEMITONES / PITCH STEP / SPEED / SHIFT / REVERSE / FILL / RANDOM / LANES
//   非ドラムのトラックは「音符(開始+長さ=タイ)」単位で処理するので、REVERSE/SHIFT/SPEEDで音の長さが壊れない。ドラムは各レーンを1行として同じ処理を使う。
// ====================================================================
#define NEDOP 16
enum { OP_UNDO, OP_REDO, OP_CLEAR, OP_COPY, OP_PASTE, OP_DUP, OP_SEMI, OP_PITCH, OP_SPEED, OP_SHIFT, OP_REV, OP_REFIT, OP_FILL, OP_RAND, OP_LANES, OP_PRESET };   // OP_REFIT は REVERSE と FILL の間(チュートリアルの「上へ何回」の数えが変わらないように)
const char* const EDN[NEDOP] = { "UNDO", "REDO", "CLEAR", "COPY", "PASTE", "DUPLICATE TO", "SEMITONES", "PITCH STEP", "SPEED", "SHIFT", "REVERSE", "REFIT FIGURE", "FILL", "RANDOM", "LANES", "PRESET" };
const char* const FLN[6] = { "EVERY STEP", "EVERY 2ND", "EVERY 4TH", "EVERY 8TH", "OFFBEAT 8THS", "BACKBEAT" };
const uint8_t FLNN[6] = { 1, 2, 4, 8, 4, 8 }, FLNO[6] = { 0, 0, 0, 0, 2, 4 }, RNDP[4] = { 20, 35, 50, 70 };
uint8_t clipV[8][16], clipTrk = 255, clipN = 0, clipLn = 0; uint32_t edRng = 2463534242u;

uint32_t edRand() { edRng ^= edRng << 13; edRng ^= edRng >> 17; edRng ^= edRng << 5; return edRng; }
uint8_t* edPatPtr(uint8_t t, uint8_t pi, uint8_t* len) {                            // トラックtのパターンpiの生データ(ドラム32B / 他16B)
  if (t == 0) { *len = 32; return S.dr[pi & 3]; }
  *len = 16; return t == 1 ? S.bs[pi & 3] : (t == 2 ? S.cr[pi & 3] : S.ld[pi & 7]);
}
// ---- 複数段UNDO/REDO ----------------------------------------------------------------
//  対象: 曲の「小節数・キー・コード進行・パターン番号/移調(sel)・ドラム・ベース・コード刻み・リード」(=HSZ 466B)。MIXのKEY(transpose)は音符とキーを同時に動かすので、キーも含める。
//        テンポ/スケール/音色/FX/歌声/歌詞/サンプル割当は対象外。
//  方式: 編集箇所ごとに保存はしない。毎フレーム histPoll() が「いまの曲」と「履歴の現在地」を比べ、違えば新しい状態として積む
//        (EDIT/ARR/REC/1ステップ編集/MIDI入力がすべて漏れなく対象になる)。リング HN+1 個: 現在の状態 + 戻れる HN 段。
//  まとめ: ①同じセル(同じカーソル)で「値がある状態→値がある状態」へ変える連続編集(U/Dの音程変更・ドラム強弱の巡回・コード/パターン番号の連打)は、1.5秒以内なら1段。
//          置く/消す/タイ(0や128が絡む変更)は必ず独立した1段(X→Bのようにすぐ戻しても、途中の状態にUNDOで戻れる)
//          ②REC中は演奏が1周するごとに1段(RECを止めた時点の残りも1段) ③まとめた結果が元の値に戻ったら段を作らない。 曲の読込/新規/デモ(resetCursor)で履歴を空にする。
#define HN 32
#define HSZ 466
uint8_t hbuf[HN + 1][HSZ], hBase = 0, hLen = 0, hCur = 0, hLastPos = 0, hCoalOn = 0; uint16_t hCoalOff = 0; uint32_t hCoalKey = 0, hCoalT = 0;
void histPack(uint8_t* d) {
  static_assert(sizeof(S.chord) + sizeof(S.sel) + sizeof(S.dr) + sizeof(S.bs) + sizeof(S.cr) + sizeof(S.ld) + 2 == HSZ, "history size");
  d[0] = S.bars; memcpy(d + 1, S.chord, 16); memcpy(d + 17, S.sel, 64); memcpy(d + 81, S.dr, 128); memcpy(d + 209, S.bs, 64); memcpy(d + 273, S.cr, 64); memcpy(d + 337, S.ld, 128); d[465] = S.key;
}
void histUnpack(const uint8_t* d) {
  S.bars = d[0]; memcpy(S.chord, d + 1, 16); memcpy(S.sel, d + 17, 64); memcpy(S.dr, d + 81, 128); memcpy(S.bs, d + 209, 64); memcpy(S.cr, d + 273, 64); memcpy(S.ld, d + 337, 128); S.key = d[465];
}
bool histMergeable(const uint8_t* c, const uint8_t* t, int off) {                // 「値がある→値がある」の変更だけまとめる(置く/消す/タイは別の段)
  if (off >= 1 && off < 81) return true;                                            // コード進行 / パターン番号+移調
  if (off >= 81 && off < 209) { uint8_t x = c[off] ^ t[off]; int sh = 0; while (!((x >> sh) & 3)) sh += 2; if (x & ~(3 << sh)) return false; return ((c[off] >> sh) & 3) && ((t[off] >> sh) & 3); }   // ドラム(2bit詰め): そのセルの前後がどちらも0でない
  if (off >= 209 && off < 465) return c[off] > 0 && c[off] < 128 && t[off] > 0 && t[off] < 128;   // ベース/コード刻み/リード: 音符から音符へ
  return false;
}
uint8_t* hSlot(uint8_t i) { return hbuf[(hBase + i) % (HN + 1)]; }
void histReset() { figValid = false; hBase = 0; hLen = 1; hCur = 0; hCoalOn = 0; hLastPos = gPos; histPack(hbuf[0]); }
uint8_t histUndoN() { return hLen ? hCur : 0; }
uint8_t histRedoN() { return hLen ? hLen - 1 - hCur : 0; }
uint32_t histKey() { uint32_t k = gbPage; k = k * 4 + selTrack; k = k * 8 + edPat[selTrack & 3]; k = k * 8 + curLane; k = k * 16 + curStep; k = k * 16 + arCur; return k * 8 + arRow; }
void histCommit(bool recPass) {                                                     // いまの曲が履歴の現在地と違えば、新しい状態として積む
  if (hLen == 0) histReset();
  uint8_t t[HSZ]; histPack(t); uint8_t* c = hSlot(hCur);
  if (!memcmp(t, c, HSZ)) return;
  uint32_t now = millis(); int nd = 0, off = 0;
  for (int i = 0; i < HSZ && nd < 2; i++) if (t[i] != c[i]) { if (!nd) off = i; nd++; }
  uint32_t key = histKey();
  hLen = hCur + 1;                                                                  // 新しい編集をしたら、やり直し(REDO)側は捨てる
  if (!recPass && hCoalOn && nd == 1 && off == hCoalOff && key == hCoalKey && now - hCoalT < 1500 && hCur > 0 && histMergeable(c, t, off)) {
    if (!memcmp(t, hSlot(hCur - 1), HSZ)) { hCur--; hLen = hCur + 1; hCoalOn = 0; return; }   // 元の値に戻った: 段を作らない
    memcpy(c, t, HSZ); hCoalT = now; return;                                        // 同じセルの連続編集: 直前の段にまとめる
  }
  if (hLen == HN + 1) { hBase = (hBase + 1) % (HN + 1); hLen--; hCur--; }           // 一番古い段を捨てる
  hLen++; hCur++; memcpy(hSlot(hCur), t, HSZ);
  hCoalOn = (!recPass && nd == 1); hCoalOff = off; hCoalKey = key; hCoalT = now;
}
// ---- PRESET選択画面: ライブラリの区間(INTRO/MAIN/VAR/FILL1/FILL2/BREAK/END)を、いま編集中のパターン枠へ仮に読み込んで聴き比べる ----
int bfJump(int i, int dir) {
  int c = BFIGP[i].cat; for (int k = 1; k < NBFIG; k++) { int q = (i + dir * k + NBFIG * 2) % NBFIG; if (BFIGP[q].cat != c) { while (q > 0 && BFIGP[q - 1].cat == BFIGP[q].cat) q--; return q; } } return i; }
void presetApply() { if (psTrack == 1 && psFig) { memcpy(S.bs[psSlot & 3], BFIGP[bfIdx].d, 16); return; } presetLoad(PSECS[psStyle][psSec], psTrack, psSlot); }   // BASS: X でスタイルのライブラリ ⇄ BASSフィギュア
void presetOpen() {
  if (selTrack > 2) { leadOpen(); return; }                                          // LEAD: フレーズのライブラリ
  histCommit(rec && gPlay);                                                          // 開く前の状態を履歴に確定(取消/UNDOの基準)
  psTrack = selTrack; psSlot = edPat[selTrack] & 3;
  if (psTrack == 0) memcpy(psBak, S.dr[psSlot], 32); else if (psTrack == 1) memcpy(psBak, S.bs[psSlot], 16); else memcpy(psBak, S.cr[psSlot], 16);
  psStyle = (S.style < NSTYLE) ? S.style : 0; psSec = SEC_MAIN; edMenu = 0; selOn = false; histHold = true; edPre = true;
  psAud = !gAud; if (!gAud) audToggle();                                             // 聴き比べのため試聴ループを自動で開始(閉じる時に止める)
  presetApply();
}
void presetClose(bool keep) {
  if (!edPre) return;
  if (!keep) { if (psTrack == 0) memcpy(S.dr[psSlot], psBak, 32); else if (psTrack == 1) memcpy(S.bs[psSlot], psBak, 16); else memcpy(S.cr[psSlot], psBak, 16); }
  edPre = false; histHold = false; if (keep) histCommit(false);                      // 確定=UNDO1段
  if (psAud && !gPlay) seqCmd = 2; psAud = false;                                  // 自分で始めた試聴は(開始指示が未処理でも)必ず止める。曲が鳴り始めていたら触らない
}
void presetUpdate(uint16_t P, int dlt) {
  bool bf = (psTrack == 1 && psFig);
  if (P & KB) { presetClose(false); say(bf ? "FIGURE CANCELED" : "PRESET CANCELED"); return; }
  if (P & KA) { presetClose(true); say(bf ? "FIGURE LOADED" : "PRESET LOADED"); return; }
  bool ch = false;
  if ((P & KX) && psTrack == 1) { psFig ^= 1; presetApply(); return; }               // BASS: X = STYLE LIBRARY <-> BASS FIGURE
  if (bf) {
    if (P & KD) { bfIdx = (bfIdx + 1) % NBFIG; ch = true; } if (P & KU) { bfIdx = (bfIdx + NBFIG - 1) % NBFIG; ch = true; }
    if (P & KZR) { bfIdx = bfJump(bfIdx, 1); ch = true; } if (P & KZL) { bfIdx = bfJump(bfIdx, -1); ch = true; }
    if (ch) presetApply(); return; }
  if (P & KD) { psStyle = STYLE_ORD[(styleRank(psStyle) + 1) % NSTYLE]; ch = true; }
  if (P & KU) { psStyle = STYLE_ORD[(styleRank(psStyle) + NSTYLE - 1) % NSTYLE]; ch = true; }
  if (P & KZR) { psStyle = genreStep(psStyle, 1); ch = true; }
  if (P & KZL) { psStyle = genreStep(psStyle, -1); ch = true; }
  if (dlt) { psSec = (psSec + NSEC + dlt) % NSEC; ch = true; }
  if (ch) presetApply();
}
void drawPreset(uint32_t now) {
  if (psTrack == 1 && psFig) {                                                       // BASSフィギュア: コードに追従する(BASSのパターンはもともとコード相対)
    char t[44]; const PBFig& F = BFIGP[bfIdx]; pr(d2, 0, 18, 1, "PRESET T2 BASS FIGURE"); snprintf(t, 44, "%s: %s", BFCATN[F.cat], F.name); t[21] = 0; pr(d2, 0, 27, 1, t); pr(d2, 0, 36, 1, "FOLLOWS THE CHORDS");
    if (millis() < msgUntil) pr(d2, 0, 45, 1, msg); else { int k = (now / 2200) % 3; pr(d2, 0, 45, 1, k == 0 ? "U/D:FIG ZL/ZR:TYPE" : (k == 1 ? "X:STYLE <-> FIGURE" : "A:OK B:NO")); }
    return; }
  char b[24]; snprintf(b, 24, "PRESET T%d %s", psTrack + 1, TRN[psTrack]); pr(d2, 0, 18, 1, b);
  pr(d2, 0, 27, 1, STYLE[psStyle].name); snprintf(b, 24, "%s  %d/%d", SECN[psSec], psSec + 1, NSEC); pr(d2, 0, 36, 1, b);
  { int k = (now / 2200) % (psTrack == 1 ? 3 : 2); pr(d2, 0, 45, 1, millis() < msgUntil ? msg : (k == 1 ? "ZL/ZR:GENRE A:OK B:NO" : (k == 0 ? "U/D:STYLE L/R:SECTION" : "X:BASS FIGURE"))); }
}
// ================= コード進行プリセット(ARRのコード行でSELECT短押し) =================
static void progBackup() { memcpy(cpBakChord, S.chord, 16); memcpy(cpBakSel, S.sel, sizeof S.sel); cpBakBars = S.bars; cpBakScale = S.scale; }
static void progRestore() { memcpy(S.chord, cpBakChord, 16); memcpy(S.sel, cpBakSel, sizeof S.sel); S.bars = cpBakBars; S.scale = cpBakScale; if (arCur >= S.bars) arCur = S.bars - 1; }
void progApplyTo(int pi, bool setScale, bool matchBars) {                          // 進行を曲に書く(曲のキーに移調。小節数が足りなければ繰り返し、matchBarsなら小節数を進行の長さまで延ばす)
  const PProg& Q = PROG[pi];
  if (matchBars && Q.len > S.bars) { uint8_t nb = S.bars; for (int b = nb; b < Q.len; b++) for (int t = 0; t < 4; t++) S.sel[t][b] = S.sel[t][b % nb]; S.bars = Q.len; }
  for (int b = 0; b < S.bars; b++) { uint8_t c = Q.ch[b % Q.len]; S.chord[b] = (c & 0xF0) | (uint8_t)(((c & 15) + S.key) % 12); }
  if (setScale) S.scale = Q.scale;
}
int progJump(int i, int dir) {                                                       // 次/前のカテゴリの先頭
  int c = PROG[i].cat; for (int k = 1; k < NPROG; k++) { int q = (i + dir * k + NPROG * 2) % NPROG; if (PROG[q].cat != c) { while (q > 0 && PROG[q - 1].cat == PROG[q].cat) q--; return q; } } return i; }
static void progShow() { progRestore(); progApplyTo(cpIdx, cpScale, cpBars); }
void progOpen() {
  histCommit(rec && gPlay);                                                          // 開く前の状態を履歴に確定(取消/UNDOの基準)
  progBackup(); if (cpIdx >= NPROG) cpIdx = 0;
  if (cpForStyle != S.style) { cpForStyle = S.style; if (S.style < NSTYLE && STYLE_PROG[S.style] < NPROG) cpIdx = STYLE_PROG[S.style]; }   // そのスタイルで最初に開くときは、スタイルの推奨の進行から始める(2回目以降は前回の続き)
  cpScale = false; cpBars = true; histHold = true; cpOn = true;
  cpAud = !gPlay; if (cpAud) seqCmd = 1;                                             // 曲が止まっていたら自動で再生して、今のドラム/ベース/コード/リードの上で進行を聴き比べられるようにする
  progShow();
}
void progClose(bool keep) {
  if (!cpOn) return;
  if (!keep) progRestore();
  cpOn = false; histHold = false; if (keep) histCommit(false);                       // 確定=UNDO1段(コード・小節数・並び。スケールはUNDOの対象外)
  if (cpAud) seqCmd = 2; cpAud = false;
}
void progUpdate(uint16_t P) {
  if (P & KB) { progClose(false); say("PROG CANCELED"); return; }
  if (P & KA) { progClose(true); say("PROG LOADED"); return; }
  bool ch = false;
  if (P & KD) { cpIdx = (cpIdx + 1) % NPROG; ch = true; }
  if (P & KU) { cpIdx = (cpIdx + NPROG - 1) % NPROG; ch = true; }
  if (P & KZR) { cpIdx = progJump(cpIdx, 1); ch = true; }
  if (P & KZL) { cpIdx = progJump(cpIdx, -1); ch = true; }
  if (P & KX) { cpScale = !cpScale; ch = true; say(cpScale ? "SCALE: SET (NO UNDO)" : "SCALE: KEEP"); }
  if (P & KY) { cpBars = !cpBars; ch = true; say(cpBars ? "BARS: MATCH" : "BARS: KEEP"); }
  if (ch) progShow();
}
void drawProg(uint32_t now) {
  char t[44], u[24]; const PProg& Q = PROG[cpIdx]; bool pick = (S.style < NSTYLE && STYLE_PROG[S.style] == cpIdx); snprintf(t, 44, "%s%s: %s", pick ? "*" : "", PCATN[Q.cat], Q.name); t[21] = 0; pr(d2, 0, 18, 1, t);   // *=このスタイルの推奨
  t[0] = 0; for (int b = 0; b < 6 && b < S.bars; b++) { chName(S.chord[b], u); if (strlen(t) + strlen(u) + 1 > 21) break; if (b) strcat(t, " "); strcat(t, u); } pr(d2, 0, 27, 1, t);   // 実際に書き込まれたコード(曲のキーで)
  snprintf(t, 44, "SC:%s BARS:%s", cpScale ? SCNAME[Q.scale] : "KEEP", cpBars ? "MATCH" : "KEEP"); t[21] = 0; pr(d2, 0, 36, 1, t);
  if (millis() < msgUntil) pr(d2, 0, 45, 1, msg); else { int k = (now / 2200) % 3; pr(d2, 0, 45, 1, k == 0 ? "U/D:PROG ZL/ZR:TYPE" : (k == 1 ? "X:SCALE Y:BARS" : "A:OK B:CANCEL")); }
}
// ================= LEADフレーズ(EDIT > ツール > PRESET をLEADで) =================
static uint8_t leadScale(uint8_t sc) { if (SCN[sc] == 7) return sc; for (int i = 0; i < 3; i++) { if (SC[sc][i] == 3) return 1; if (SC[sc][i] == 4) return 0; } return 1; }   // 5/6音のスケールは長調/短調として扱う
int leadNote(uint8_t b, int oct) { int n = scaleNote(S.key + 60, leadScale(S.scale), (int)b - 20) + oct * 12; return n < 1 ? 1 : (n > 127 ? 127 : n); }
void leadApplyTo(int li, int oct, uint8_t slot) {                                    // フレーズを LEAD のパターン slot.. に書く。2/4小節は連続する枠に書いて、小節の割り当てを繰り返しで設定
  const PLead& L = LEADP[li];
  for (int k = 0; k < L.len; k++) for (int st = 0; st < 16; st++) { uint8_t b = L.d[k][st]; S.ld[slot + k][st] = (b == 0) ? 0 : (b == 1 ? 128 : (uint8_t)leadNote(b, oct)); }
  if (L.len > 1) for (int bar = 0; bar < S.bars; bar++) selSetIdx(3, bar, slot + (bar % L.len));
}
// ---- LEADフィギュア(コードトーン): 根音をC4(60)として作り、小節のコードの種類ごとに1パターン、根音の違いは小節ごとの移調(sel高位ビット)で表す ----
int figNote(uint8_t q, uint8_t b, int oct) { int k = (int)b - 2, n = 60 + CQ[q & 7][k & 3] + ((k >> 2) - 1 + oct) * 12; return n < 1 ? 1 : (n > 127 ? 127 : n); }   // b=2..13: 音(0根音 1三度 2五度 3トップ)+オクターブ(-1 0 +1)
uint8_t figApplyEx(int fi, int oct, uint8_t slot, uint8_t* nUsed, bool* fell) {      // 曲の各小節のコード(S.chord)に合わせて LEAD に書く。戻り値=使い始めたパターン番号。型の1つの「(コードの種類, 前半/後半)」が1パターン。8を超える2小節型は1小節目だけにする(*fell)
  const PFig& F = FIGP[fi]; uint8_t qs[8], hs[8], pi[16], np, len = F.len ? F.len : 1; bool over, fb = false;
  for (;;) {
    np = 0; over = false;
    for (uint8_t bar = 0; bar < S.bars && bar < 16; bar++) { uint8_t q = (S.chord[bar] >> 4) & 7, h = bar % len, j = 0; while (j < np && !(qs[j] == q && hs[j] == h)) j++;
      if (j == np) { if (np == 8) { over = true; break; } qs[np] = q; hs[np] = h; np++; } pi[bar] = j; }
    if (!over || len == 1) break;
    len = 1; fb = true;                                                              // 入りきらない: 1小節目だけを繰り返す(コードの種類は最大8なので必ず収まる)
  }
  if (np == 0) { qs[0] = 0; hs[0] = 0; np = 1; }
  if (slot + np > 8) slot = 8 - np;
  for (uint8_t j = 0; j < np; j++) for (int st = 0; st < 16; st++) { uint8_t b = F.d[hs[j]][st]; S.ld[slot + j][st] = (b == 0) ? 0 : (b == 1 ? 128 : (uint8_t)figNote(qs[j], b, oct)); }
  for (uint8_t bar = 0; bar < S.bars && bar < 16; bar++) { int r = (S.chord[bar] & 15) % 12, tr = r <= 6 ? r : r - 12; S.sel[3][bar] = (uint8_t)(((tr & 31) << 3) | ((slot + pi[bar]) & 7)); }   // 根音C=0 からの距離(-5..+6)
  if (nUsed) *nUsed = np;
  if (fell) *fell = fb;
  return slot;
}
uint8_t figApplyTo(int fi, int oct, uint8_t slot, uint8_t* nUsed) { return figApplyEx(fi, oct, slot, nUsed, nullptr); }
// ---- REFIT: 最後に確定したフィギュアを、いまのコードに合わせて書き直す(RAMだけ。曲を読み込む/フレーズを確定すると忘れる) ----
bool figRefit() {
  if (!figValid) { say("NO FIGURE YET"); return false; }
  uint8_t nq = 1; bool fell = false; figSlot = figApplyEx(figFig, figOct, figSlot, &nq, &fell); say(fell ? "1ST BAR ONLY" : "FIGURE REFIT"); return true;
}
int figJump(int i, int dir) {
  int c = FIGP[i].cat; for (int k = 1; k < NFIG; k++) { int q = (i + dir * k + NFIG * 2) % NFIG; if (FIGP[q].cat != c) { while (q > 0 && FIGP[q - 1].cat == FIGP[q].cat) q--; return q; } } return i; }
int leadJump(int i, int dir) {
  int c = LEADP[i].cat; for (int k = 1; k < NLEAD; k++) { int q = (i + dir * k + NLEAD * 2) % NLEAD; if (LEADP[q].cat != c) { while (q > 0 && LEADP[q - 1].cat == LEADP[q].cat) q--; return q; } } return i; }
static void leadBackup() { memcpy(lpBakLd, S.ld, sizeof S.ld); memcpy(lpBakSel, S.sel[3], 16); lpBakPat = edPat[3]; }
static void leadRestore() { memcpy(S.ld, lpBakLd, sizeof S.ld); memcpy(S.sel[3], lpBakSel, 16); edPat[3] = lpBakPat; }
static void leadShow() { leadRestore(); if (lpMode) { uint8_t nq = 1; bool fell = false; edPat[3] = figApplyEx(lpFig, lpOct, lpSlot, &nq, &fell); lpNq = nq; lpFell = fell; return; } int len = LEADP[lpIdx].len; uint8_t slot = lpSlot; if (slot + len > 8) slot = 8 - len; leadApplyTo(lpIdx, lpOct, slot); edPat[3] = slot; }
static void leadPlay() {                                                             // 1小節=試聴ループ、2/4小節=曲として再生(自分で始めたものだけ。もともと曲が鳴っていたら触らない)
  if (lpPlay == 3) return;
  if (lpMode || LEADP[lpIdx].len > 1) { if (!gPlay) seqCmd = 1; lpPlay = 2; }                // フィギュアは曲全体(コードが変わる)を鳴らす
  else { if (!gAud) audToggle(); lpPlay = 1; }
}
void leadOpen() {
  histCommit(rec && gPlay); lpSlot = edPat[3] & 7; leadBackup(); if (lpIdx >= NLEAD) lpIdx = 0; lpOct = 0;
  if (lpForStyle != S.style) { lpForStyle = S.style; if (S.style < NSTYLE && STYLE_LEAD[S.style] < NLEAD) lpIdx = STYLE_LEAD[S.style]; }   /* 同じく、スタイルの推奨のフレーズから始める */
  histHold = true; lpOn = true; edMenu = 0; selOn = false;
  lpPlay = gPlay ? 3 : 0; leadShow(); leadPlay();
}
void leadClose(bool keep) {
  if (!lpOn) return;
  if (!keep) leadRestore();
  else if (lpMode) { figValid = true; figFig = lpFig; figOct = lpOct; figSlot = edPat[3]; }   // REFIT 用に覚える
  else figValid = false;                                                             // フレーズを確定したら、REFIT は何も上書きしない
  lpOn = false; histHold = false; if (keep) histCommit(false);
  if (lpPlay == 1 || lpPlay == 2) seqCmd = 2; lpPlay = 0;
}
void leadUpdate(uint16_t P, int dlt) {
  if (P & KB) { leadClose(false); say(lpMode ? "FIGURE CANCELED" : "PHRASE CANCELED"); return; }
  if (P & KA) { leadClose(true); say(lpMode ? "FIGURE LOADED" : "PHRASE LOADED"); return; }
  bool ch = false;
  if (P & KX) { lpMode ^= 1; ch = true; }                                            // X: PHRASE <-> FIGURE
  if (P & KD) { if (lpMode) lpFig = (lpFig + 1) % NFIG; else lpIdx = (lpIdx + 1) % NLEAD; ch = true; }
  if (P & KU) { if (lpMode) lpFig = (lpFig + NFIG - 1) % NFIG; else lpIdx = (lpIdx + NLEAD - 1) % NLEAD; ch = true; }
  if (P & KZR) { if (lpMode) lpFig = figJump(lpFig, 1); else lpIdx = leadJump(lpIdx, 1); ch = true; }
  if (P & KZL) { if (lpMode) lpFig = figJump(lpFig, -1); else lpIdx = leadJump(lpIdx, -1); ch = true; }
  if (dlt) { lpOct = iclamp(lpOct + dlt, -2, 2); ch = true; }
  if (ch) { leadShow(); leadPlay(); }
}
void drawLead(uint32_t now) {
  if (lpMode) {                                                                      // FIGURE: コードトーンの型。曲の各小節のコードに合わせて書かれる
    char t[44]; const PFig& F = FIGP[lpFig]; snprintf(t, 44, "FIG %s: %s", FCATN[F.cat], F.name); t[21] = 0; pr(d2, 0, 18, 1, t);
    snprintf(t, 44, "CHORD-FOLLOW OCT %+d", (int)lpOct); pr(d2, 0, 27, 1, t);
    if (F.len < 2) snprintf(t, 44, "%d TYPE%s %d BAR%s", (int)lpNq, lpNq > 1 ? "S" : "", (int)S.bars, S.bars > 1 ? "S" : "");
    else if (lpFell) snprintf(t, 44, "2BAR>1ST BAR ONLY"); else snprintf(t, 44, "2BAR %d PATS %d BARS", (int)lpNq, (int)S.bars);
    pr(d2, 0, 36, 1, t);
    if (millis() < msgUntil) pr(d2, 0, 45, 1, msg); else { int k = (now / 2200) % 4; pr(d2, 0, 45, 1, k == 0 ? "U/D:FIGURE ZL/ZR:TYPE" : (k == 1 ? "L/R:OCTAVE" : (k == 2 ? "X:PHRASE <-> FIGURE" : "A:OK B:CANCEL"))); }
    return; }
  char t[44]; const PLead& L = LEADP[lpIdx]; bool pick = (S.style < NSTYLE && STYLE_LEAD[S.style] == lpIdx); snprintf(t, 44, "%s%s: %s", pick ? "*" : "", LCATN[L.cat], L.name); t[21] = 0; pr(d2, 0, 18, 1, t);   // *=このスタイルの推奨
  snprintf(t, 44, "%d BAR%s  OCT %+d", L.len, L.len > 1 ? "S" : "", (int)lpOct); pr(d2, 0, 27, 1, t);
  snprintf(t, 44, "KEY %s  %s", NOTEN[S.key % 12], SCNAME[S.scale]); t[21] = 0; pr(d2, 0, 36, 1, t);
  if (millis() < msgUntil) pr(d2, 0, 45, 1, msg); else { int k = (now / 2200) % 4; pr(d2, 0, 45, 1, k == 0 ? "U/D:PHRASE ZL/ZR:TYPE" : (k == 1 ? "L/R:OCTAVE" : (k == 2 ? "X:PHRASE <-> FIGURE" : "A:OK B:CANCEL"))); }
}
void histPoll() {                                                                     // gbUpdate()から毎フレーム
  if (histHold || spOn) return;                                                           // 選択画面の最中 / SONGページの試聴中(曲が入れ替わっている)は履歴を触らない
  if (rec && gPlay) { uint8_t p = gPos; bool wrap = p < hLastPos; hLastPos = p; if (wrap) histCommit(true); return; }
  hLastPos = gPos; histCommit(false);
}
bool histUndo() { histCommit(rec && gPlay); if (hCur == 0) return false; hCur--; histUnpack(hSlot(hCur)); hCoalOn = 0; return true; }
bool histRedo() { histCommit(rec && gPlay); if (hCur + 1 >= hLen) return false; hCur++; histUnpack(hSlot(hCur)); hCoalOn = 0; return true; }
void lineLoad(uint8_t t, uint8_t pi, uint8_t lane, uint8_t* ln) { if (t == 0) { for (uint8_t s = 0; s < 16; s++) ln[s] = drGet(pi, lane, s); } else { uint8_t n; memcpy(ln, edPatPtr(t, pi, &n), 16); } }
void lineStore(uint8_t t, uint8_t pi, uint8_t lane, const uint8_t* ln) { if (t == 0) { for (uint8_t s = 0; s < 16; s++) drSet(pi, lane, s, ln[s]); } else { uint8_t n; memcpy(edPatPtr(t, pi, &n), ln, 16); } }

// ---- 1行(16ステップ)に対する操作。範囲 lo..hi。 ties=true なら 128 は「前の音の続き」 ----
int lineEvents(const uint8_t* ln, uint8_t lo, uint8_t hi, bool ties, EdEv* e) {      // 範囲内の音符(開始位置, 長さ, 値)を取り出す
  int n = 0;
  for (uint8_t s = lo; s <= hi; s++) { uint8_t v = ln[s]; if (v == 0 || v == 128) continue; uint8_t l = 1; if (ties) while (s + l <= hi && ln[s + l] == 128) l++; e[n].s = s; e[n].len = l; e[n].v = v; n++; }
  return n;
}
void lineClr(uint8_t* ln, uint8_t lo, uint8_t hi) { for (uint8_t s = lo; s <= hi; s++) ln[s] = 0; }
void linePut(uint8_t* ln, uint8_t lo, uint8_t hi, bool ties, uint8_t s, uint8_t len, uint8_t v) {
  if (s < lo || s > hi) return; ln[s] = v; if (ties) for (uint8_t k = 1; k < len && s + k <= hi; k++) ln[s + k] = 128;
}
void lineWrite(uint8_t* ln, uint8_t lo, uint8_t hi, bool ties, EdEv* e, int n) {   // 音符を開始位置順に書く。次の音の手前で長さを詰める(タイが次の音を上書きしない)
  for (int i = 1; i < n; i++) { EdEv x = e[i]; int j = i; while (j > 0 && e[j - 1].s > x.s) { e[j] = e[j - 1]; j--; } e[j] = x; }
  for (int i = 0; i < n; i++) {
    if (i > 0 && e[i].s == e[i - 1].s) continue;
    int len = e[i].len; int k = i + 1; while (k < n && e[k].s == e[i].s) k++; if (k < n && e[i].s + len > e[k].s) len = e[k].s - e[i].s; if (len < 1) len = 1;
    linePut(ln, lo, hi, ties, e[i].s, len, e[i].v);
  }
}
void lineFixTail(uint8_t* ln, uint8_t hi) {                                         // 範囲の外側へ伸びていたタイが、前の音を失って取り残されたら消す
  for (uint8_t s = hi + 1; s < 16 && ln[s] == 128; s++) if (ln[s - 1] == 0) ln[s] = 0;
}
void lineReverse(uint8_t* ln, uint8_t lo, uint8_t hi, bool ties) {
  EdEv e[16]; int n = lineEvents(ln, lo, hi, ties, e); lineClr(ln, lo, hi);
  for (int i = 0; i < n; i++) e[i].s = lo + (hi - (e[i].s + e[i].len - 1));                                          // 区間[s, s+len-1]を鏡写しにする
  lineWrite(ln, lo, hi, ties, e, n);
}
void lineShift(uint8_t* ln, uint8_t lo, uint8_t hi, bool ties, int k) {            // 範囲内で k ステップ回す(はみ出した音は反対側へ。長さは範囲の端で切れる)
  EdEv e[16]; int n = lineEvents(ln, lo, hi, ties, e), w = hi - lo + 1; lineClr(ln, lo, hi);
  for (int i = 0; i < n; i++) e[i].s = lo + ((((e[i].s - lo + k) % w) + w) % w);
  lineWrite(ln, lo, hi, ties, e, n);
}
void lineSpeed(uint8_t* ln, uint8_t lo, uint8_t hi, bool ties, bool half) {
  EdEv e[16]; int n = lineEvents(ln, lo, hi, ties, e), w = hi - lo + 1; lineClr(ln, lo, hi);
  if (!half) {                                                                      // 2倍速: 範囲を前半に詰めて、後半に同じものを繰り返す(同じ位置に来る音は先のものを残す)
    int w2 = w / 2; if (w2 < 1) { lineWrite(ln, lo, hi, ties, e, n); return; }
    EdEv f[16]; int m = 0; bool taken[16] = { false };
    for (int i = 0; i < n; i++) { uint8_t s1 = lo + (e[i].s - lo) / 2; if (taken[s1]) continue; taken[s1] = true; f[m].s = s1; f[m].len = e[i].len / 2 < 1 ? 1 : e[i].len / 2; f[m].v = e[i].v; m++; }
    lineWrite(ln, lo, lo + w2 - 1, ties, f, m);
    for (int i = 0; i < w2; i++) if (lo + w2 + i <= hi) ln[lo + w2 + i] = ln[lo + i];
  } else {                                                                          // 半分の速さ: 前半を範囲いっぱいに引き伸ばす(後半の音は捨てられる)
    int h = (w + 1) / 2; EdEv f[16]; int m = 0;
    for (int i = 0; i < n; i++) if (e[i].s - lo < h) { f[m].s = lo + (e[i].s - lo) * 2; f[m].len = e[i].len * 2; f[m].v = e[i].v; m++; }
    lineWrite(ln, lo, hi, ties, f, m);
  }
}
uint8_t edPick(uint8_t t) {                                                         // ランダム生成の1音
  uint32_t r = edRand() >> 8;
  if (t == 0) { uint8_t q = r % 100; return q < 15 ? 1 : (q < 85 ? 2 : 3); }
  if (t == 1) { static const uint8_t C[9] = { 1, 1, 1, 2, 3, 3, 5, 4, 6 }; return C[r % 9]; }
  if (t == 2) return 1;
  int d = noteToDeg(penN, S.key + 60, S.scale) + (int)(r % 11) - 5; return (uint8_t)iclamp(scaleNote(S.key + 60, S.scale, d), 12, 108);
}

// ---- 実行 ----
void edApplyDo(uint8_t op) {
  uint8_t t = selTrack, pi = edPat[t], np = (t == 3) ? 8 : 4, lo = selOn ? selLo : 0, hi = selOn ? selHi : 15, l0 = 0, l1 = (t == 0) ? 7 : 0; bool ties = (t != 0);
  if (t == 0 && (edLanes || op == OP_FILL)) l0 = l1 = curLane;                           // ドラムのFILLは常に現在のレーンだけ
  if (op == OP_UNDO || op == OP_REDO) {                                              // 複数段UNDO/REDO(曲の音符・コード・並びすべて)
    bool ok = (op == OP_UNDO) ? histUndo() : histRedo(); char m[16];
    if (!ok) say(op == OP_UNDO ? "NOTHING TO UNDO" : "NOTHING TO REDO");
    else { snprintf(m, 16, "%s %d LEFT", op == OP_UNDO ? "UNDO" : "REDO", op == OP_UNDO ? histUndoN() : histRedoN()); say(m); }
    return;
  }
  if (op == OP_LANES) { edLanes ^= 1; return; }
  if (op == OP_COPY) {                                                                    // COPY: 範囲(未選択ならパターン全体)をクリップボードへ
    clipTrk = t; clipN = hi - lo + 1; clipLn = l1 - l0 + 1;
    for (uint8_t l = 0; l < clipLn; l++) { uint8_t ln[16]; lineLoad(t, pi, l0 + l, ln); for (uint8_t i = 0; i < clipN; i++) clipV[l][i] = ln[lo + i]; }
    say("COPIED"); return;
  }
  if (op == OP_PASTE) {                                                                    // PASTE: 選択範囲の先頭(未選択ならカーソル。全体コピーなら先頭)から貼る
    if (clipTrk != t) { say(clipTrk == 255 ? "CLIPBOARD EMPTY" : "OTHER TRACK"); return; }
    uint8_t st = selOn ? selLo : (clipN >= 16 ? 0 : curStep), n = clipN; if (st + n > 16) n = 16 - st;
    for (uint8_t l = 0; l < clipLn; l++) { uint8_t lane = (t == 0) ? ((clipLn == 1) ? curLane : l) : 0, ln[16]; lineLoad(t, pi, lane, ln); for (uint8_t i = 0; i < n; i++) ln[st + i] = clipV[l][i]; if (t) lineFixTail(ln, st + n - 1); lineStore(t, pi, lane, ln); }
    say("PASTED"); return;
  }
  if (op == OP_DUP) {                                                                    // DUPLICATE TO: パターン全体を別のパターンへ(上書き)
    uint8_t dst = edDst % np; if (dst == pi) { say("SAME PATTERN"); return; }
    uint8_t n, *src = edPatPtr(t, pi, &n), *dp = edPatPtr(t, dst, &n); memcpy(dp, src, n); say("DUPLICATED"); return;
  }
  if (op == OP_SEMI && t != 3) { say("LEAD ONLY"); return; }
  if (op == OP_PITCH && t == 2) { say("NOT FOR CHORD"); return; }
  if (op == OP_PITCH && t == 0) {                                                          // ドラム: レーンを上下に動かす(端は反対側へ)
    uint8_t tmp[8][16]; for (uint8_t l = 0; l < 8; l++) for (uint8_t s = lo; s <= hi; s++) tmp[(l + 8 + (edPitch % 8)) & 7][s] = drGet(pi, l, s);
    for (uint8_t l = 0; l < 8; l++) for (uint8_t s = lo; s <= hi; s++) drSet(pi, l, s, tmp[l][s]);
    say("LANES MOVED"); return;
  }
  edRng ^= micros() | 1;
  for (uint8_t l = l0; l <= l1; l++) {
    uint8_t ln[16]; lineLoad(t, pi, l, ln);
    switch (op) {
      case OP_CLEAR: lineClr(ln, lo, hi); break;
      case OP_SEMI: for (uint8_t s = lo; s <= hi; s++) if (ln[s] > 0 && ln[s] < 128) ln[s] = iclamp(ln[s] + edSemi, 1, 127); break;
      case OP_PITCH: for (uint8_t s = lo; s <= hi; s++) { uint8_t v = ln[s]; if (v == 0 || v >= 128) continue;
                if (t == 1) ln[s] = iclamp(v + edPitch, 1, 6); else ln[s] = iclamp(scaleNote(S.key + 60, S.scale, noteToDeg(v, S.key + 60, S.scale) + edPitch), 1, 127); } break;
      case OP_SPEED: lineSpeed(ln, lo, hi, ties, edSpeed == 1); break;
      case OP_SHIFT: lineShift(ln, lo, hi, ties, edShift); break;
      case OP_REV: lineReverse(ln, lo, hi, ties); break;
      case OP_FILL: { uint8_t val = (t == 0) ? 2 : (t == 1 ? penC : (t == 2 ? 1 : penN)); for (uint8_t s = lo; s <= hi; s++) if (s % FLNN[edFill % 6] == FLNO[edFill % 6]) ln[s] = val; } break;
      case OP_RAND: lineClr(ln, lo, hi); for (uint8_t s = lo; s <= hi; s++) if ((edRand() >> 8) % 100 < RNDP[(edRnd - 1) & 3]) ln[s] = edPick(t); break;
    }
    if (ties) lineFixTail(ln, hi);
    lineStore(t, pi, l, ln);
  }
  static const char* const OK[NEDOP] = { "", "", "CLEARED", "", "", "", "TRANSPOSED", "TRANSPOSED", "SPEED CHANGED", "SHIFTED", "REVERSED", "", "FILLED", "RANDOMIZED", "", "" };
  say(OK[op]);
}

void edApply(uint8_t op) {                                                          // ツール適用の前後で履歴を確定する(ツール1回=UNDO 1段。直前の手編集も別の段として残る)
  if (op == OP_PRESET) { presetOpen(); return; }
  if (op == OP_REFIT) { histCommit(rec && gPlay); figRefit(); histCommit(rec && gPlay); return; }                 // LEADフィギュアを今のコードに合わせ直す(UNDO 1段)                                    // 選択画面を開く(確定した時にだけ履歴に積む)
  histCommit(rec && gPlay); edApplyDo(op); histCommit(rec && gPlay);
}

// ---- メニュー操作 / 表示 ----
void edMenuUpdate(uint16_t P, int dlt) {
  uint8_t np = (selTrack == 3) ? 8 : 4;
  if (P & KU) edOp = (edOp + NEDOP - 1) % NEDOP; if (P & KD) edOp = (edOp + 1) % NEDOP;
  if (dlt) switch (edOp) {
    case OP_DUP: edDst = (edDst + np + dlt) % np; break;
    case OP_SEMI: edSemi = iclamp(edSemi + dlt, -12, 12); break;
    case OP_PITCH: edPitch = iclamp(edPitch + dlt, -7, 7); break;
    case OP_SPEED: edSpeed ^= 1; break;
    case OP_SHIFT: edShift = iclamp(edShift + dlt, -8, 8); break;
    case OP_FILL: edFill = (edFill + 6 + dlt) % 6; break;
    case OP_RAND: edRnd = iclamp(edRnd + dlt, 1, 4); break;
    case OP_LANES: edLanes ^= 1; break;
  }
  if (P & KX) { audBand = !audBand; say(audBand ? "HEAR: WITH BAND" : "HEAR: SOLO"); }   // 試聴(SELECT長押し)で他トラックも鳴らすか
  if (P & KA) edApply(edOp);
  if (P & KB) edMenu = 0;
}
void drawEditMenu(uint32_t now) {
  char b[24]; uint8_t t = selTrack, pi = edPat[t];
  if (selOn) snprintf(b, 24, "TOOLS %d/%d RNG %02d-%02d", edOp + 1, NEDOP, selLo + 1, selHi + 1); else snprintf(b, 24, "TOOLS %d/%d RNG ALL", edOp + 1, NEDOP);
  pr(d2, 0, 18, 1, b); lrow(d2, 1, EDN[edOp], true);
  switch (edOp) {
    case OP_UNDO: if (histUndoN()) snprintf(b, 24, "%d STEPS BACK", histUndoN()); else snprintf(b, 24, "(NOTHING TO UNDO)"); break;
    case OP_REDO: if (histRedoN()) snprintf(b, 24, "%d STEPS FORWARD", histRedoN()); else snprintf(b, 24, "(NOTHING TO REDO)"); break;
    case OP_CLEAR: snprintf(b, 24, "%s", (t == 0 && edLanes) ? "THIS LANE ONLY" : (t == 0 ? "ALL LANES" : "THE RANGE")); break;
    case OP_COPY: snprintf(b, 24, "TO CLIPBOARD"); break;
    case OP_PASTE: if (clipTrk == 255) snprintf(b, 24, "(CLIPBOARD EMPTY)"); else snprintf(b, 24, "%d STEPS AT %02d", clipN, (selOn ? selLo : (clipN >= 16 ? 0 : curStep)) + 1); break;
    case OP_DUP: snprintf(b, 24, "PAT %c -> %c", 'A' + pi, 'A' + edDst % ((t == 3) ? 8 : 4)); break;
    case OP_SEMI: snprintf(b, 24, t == 3 ? "%+d SEMITONES" : "LEAD ONLY", edSemi); break;
    case OP_PITCH: snprintf(b, 24, t == 0 ? "%+d LANES" : (t == 1 ? "%+d CHORD TONE" : (t == 3 ? "%+d SCALE STEPS" : "NOT FOR CHORD")), edPitch); break;
    case OP_SPEED: snprintf(b, 24, "%s", edSpeed ? "HALF SPEED (/2)" : "DOUBLE SPEED (x2)"); break;
    case OP_SHIFT: snprintf(b, 24, "%+d STEPS", edShift); break;
    case OP_REV: snprintf(b, 24, "REVERSE STEPS"); break;
    case OP_FILL: snprintf(b, 24, "%s", FLN[edFill % 6]); break;
    case OP_RAND: snprintf(b, 24, "DENSITY %d%%", RNDP[(edRnd - 1) & 3]); break;
    case OP_PRESET: snprintf(b, 24, "%s", selTrack > 2 ? "A:PHRASE/FIGURE" : (selTrack == 1 ? "A:LIBRARY/FIGURE" : "A:OPEN LIBRARY")); break;
    case OP_REFIT: if (figValid) snprintf(b, 24, "%s OCT %+d", FIGP[figFig].name, (int)figOct); else snprintf(b, 24, "(NO FIGURE YET)"); break;
    default: snprintf(b, 24, "%s", t == 0 ? (edLanes ? "THIS LANE ONLY" : "ALL LANES") : "(DRUMS ONLY)"); break;
  }
  pr(d2, 0, 36, 1, b);
  if (millis() < msgUntil) pr(d2, 0, 45, 1, msg); else { int k = (now / 2200) % 3; pr(d2, 0, 45, 1, k == 0 ? "L/R:VAL A:DO B:CLOSE" : (k == 1 ? "HOLD Y+L/R:SELECT" : (audBand ? "X:HEAR BAND>SOLO" : "X:HEAR SOLO>BAND"))); }
}
