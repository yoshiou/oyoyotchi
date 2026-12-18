// ====================================================================
//  GROOVE BOX (パターン方式) : PLAY / EDIT / ARR / SOUND / MIX / FX / SONG / SMPL / ARP の9ページ
//   L / R : ページ切替   START : 再生/停止   MINUS/PLUS : テンポ
//   曲 = コード進行(1小節ごと) + 各トラックのパターン番号の並び(最大16小節)。
//   スタイル(SOUNDページ最下行)を選ぶと ドラム/ベース/コード刻みのパターンが丸ごと入る。
//   PLAY : 十字+ABXY=8パッド (SELECT短押し=種別 / 長押し=REC)  ZL+パッド=FX  ZL単独(離したとき)=パッドのスケール  ZL+MINUS/PLUS=出力ボリューム  ZR+MINUS/PLUS=トラック音量
//          ZR+十字=T1-T4ミュート ZR+Y/X/A/B=ソロ  ZR+SELECT=REC対象(T2/T3/T4)  ZR単独=オクターブ
//   EDIT : 選択トラックのパターンを編集 (ZL/ZR=パターン切替 Y=1つ前のパターンをコピー SELECT=トラック)
//   SMPL : サンプル割り当て。ドラム8レーン(KICK..CRASH)とBASS/CHORD/LEADを、内蔵音の代わりにサンプルで鳴らす (U/D=行 L/R=サンプル ZL/ZR=8個ずつ A=試聴 B=解除)
//   ARP  : アルペジエーター設定 (ON/OFF, MODE, RATE, OCT, GATE, LATCH)。PLAYページで ZL+SELECT でもON/OFF。押さえた鍵(パッドKEYS/SPLIT/SMP KEYS, MIDI鍵盤)を曲のテンポに同期して1音ずつ鳴らす。REC中はステップに乗った音がREC対象トラックに記録される
//   ARR  : 小節ごとのコード(X/Y=根音 A/B=種類)とパターン番号(A/B)  ZR=前の小節をコピー ZL=和音を試聴
// ====================================================================
const uint16_t PADBIT[8] = { KL, KU, KR, KD, KY, KX, KA, KB };
const uint8_t padLane[8] = { 1, 2, 3, 0, 5, 7, 6, 4 };
const int8_t SPLITDEG[4] = { 0, 2, 4, 7 };
const char* const PGN[10] = { "PLAY", "EDIT", "ARR", "SOUND", "MIX", "FX", "SONG", "SMPL", "ARP", "VOICE" };
const char* const ARMN[5] = { "UP", "DOWN", "UP-DN", "ORDER", "RANDOM" }, * const ARRN[8] = { "1/4", "1/4T", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T" };
const char* const TRN[4] = { "DRUMS", "BASS", "CHORD", "LEAD" };
const char* const TMN[3] = { "MONO", "CHORD", "ARP" };
const char* const SLN[9] = { "DRUM", "BASS", "CHRD", "LEAD", "PKIT", "PKEY", "STYLE", "SBANK", "SKEY" };
const char* const FXL[8] = { "DLY", "FLT", "REV", "DST", "CRS", "DUB", "-DR", "-BS" };
const char* const MIXN[15] = { "DRUM", "BASS", "CHRD", "LEAD", "PAD", "MSTR", "TEMPO", "SWING", "KEY", "SCALE", "BARS", "PADSC", "CLICK", "LOOP A", "LOOP B" };
const char* const FXN[7] = { "DIST", "CRSH", "FILT", "DLY", "D.TM", "REV", "WIDE" };   // WIDE は S.fx[] ではなく S.wide(0 OFF / 1 DLYピンポン / 2 DLY+REVも広がる)
const char* const WIDEN[3] = { "OFF", "DLY", "DLY+REV" }; const char* const PANN[5] = { "L2", "L1", "C", "R1", "R2" };
const char* const ARL[5] = { "CD", "DR", "BS", "CR", "LD" };
const uint8_t FXMAX[7] = { 3, 3, 8, 4, 3, 4, 2 };
const char* const DTN[4] = { "1/16", "1/8", "1/8.", "1/4" };
#define STYLE_NONE 255                       // Song.style = 255: スタイルから作った曲ではない(NEW (EMPTY) / デモ曲)
#define NSLOT 6                              // ユーザー曲の保存数(v6で8→6: 空いた領域に曲ごとの歌詞と声の設定を置く)
#define SLOTSZ 496
#define NSONG (NDEMO + 1 + NSLOT)
#define SONG_V1 ((int)offsetof(Song, dsmp))   // 旧形式(サンプル割り当て無し)のバイト数 = 493。保存枠にはこの範囲だけを書く(旧データと互換)
#define SONG_V3 ((int)offsetof(Song, voc))   // v2〜v5のSong(歌声なし)のバイト数 = 504
#define SONG_V27 658                        // v27までのSongのバイト数(パン無し)。USBの 'L' はこの長さも受け付ける(パンはセンターになる)
static_assert(offsetof(Song, pan) == SONG_V27 - 1 && sizeof(Song) == SONG_V27 + 6, "pan fields appended at the end of the v27 Song");
#define LEGACY_SLOTS 8                       // v5までの曲数。サンプル割り当て領域の位置は互換のため据え置き
#define EXTBASE (LEGACY_SLOTS * SLOTSZ)      // サンプル割り当ては枠の外(EEPROM末尾の余り領域)に1曲16バイトずつ保存する (=3968)
#define EXTSZ   16
#define LYRBASE (NSLOT * SLOTSZ)             // 歌詞+声の設定: 空いた旧スロット6,7の領域(2976..)に1曲160バイトずつ
#define LYRSZ   160
#define LAYOUT_MARK 4095                     // レイアウト識別子の位置/値。無ければ(=旧ファーム)歌詞領域を初期化する
#define LAYOUT_VER 0xB4
static_assert(SONG_V1 <= SLOTSZ, "Song too big for EEPROM slot");
static_assert(LYRBASE + NSLOT * LYRSZ <= EXTBASE, "lyric area overlaps ext area");
static_assert(EXTBASE + NSLOT * EXTSZ <= LAYOUT_MARK, "EEPROM overflow");
static_assert(1 + 16 + 1 + LYRMAX + 1 <= LYRSZ, "lyric entry too big");
#define PANOFS 12                           // EXT記録の12..15: [12]=0xE5(パン有効の印) [13..15]=パン5×3bit+WIDE 2bit (v28)
static_assert(1 + 8 + 3 <= PANOFS && PANOFS + 4 <= EXTSZ, "ext too big");

uint8_t gbPage = 0, padMode = 0, selTrack = 0, curStep = 0, curLane = 0, soundSel = 0, mixSel = 0, fxSel = 0, edPat[4], penC = 1, penN = 60, padScale = 1, recTrack = 2, arCur = 0, arRow = 0, styleSel = 0, sBank = 0, sKey = 0, smpSel = 0, arpSel = 0;
uint8_t keySrc = 0;                                                                   // 鍵盤(MIDI入力/ブラウザの鍵盤)が鳴らす音。0=PKEY(音色設定の PKEY) 1=サンプル(SKEY で選んだサンプルの音程)。パッドの種類(padMode)とは別。保存しない(起動時は0)
uint8_t voiceSel = 0, lyKR = 0, lyKC = 0, lyCur = 0, lyFrom = 0; bool lyEdit = false;   // VOICEページ/歌詞エディタ(bd_voice.ino)
uint8_t cpForStyle = 255, lpForStyle = 255;                                                                                                   // 進行/フレーズの選択画面の初期値をどのスタイルに合わせたか(スタイルが変わったら初期値に戻す)
bool cpOn = false, cpScale = false, cpBars = true, cpAud = false, lpOn = false; uint8_t cpIdx = 0, cpBakChord[16], cpBakSel[4][16], cpBakBars, cpBakScale;   // コード進行の選択画面(ARRのコード行)
bool figValid = false; uint8_t figFig = 0, figSlot = 0, lpFell = 0, psFig = 0, bfIdx = 0; int8_t figOct = 0;   // REFIT(最後に確定したLEADフィギュア) / BASSフィギュアの選択
uint8_t lpMode = 0, lpFig = 0, lpNq = 1, lpIdx = 0, lpSlot = 0, lpBakPat = 0, lpPlay = 0, lpBakLd[8][16], lpBakSel[16]; int8_t lpOct = 0;                                         // LEADフレーズの選択画面(EDIT>PRESET>LEAD)
bool edPre = false, histHold = false, psAud = false; uint8_t psStyle = 0, psSec = 1, psTrack = 0, psSlot = 0, psBak[32];   // PRESET選択画面(EDIT)の状態 / histHold=選択中は履歴に積まない
uint8_t edMenu = 0, edOp = 0, edDst = 1, edLanes = 0, edSpeed = 0, edFill = 0, edRnd = 2, selLo = 0, selHi = 15, selAnc = 0; int8_t edSemi = 1, edPitch = 1, edShift = 1; bool selOn = false, yUsed = false;   // EDITツール(bc_edit.ino)
uint8_t loopA = 1, loopB = 0, tapN = 0, plMode = 0, plRep = 0; uint32_t tapLast = 0, tapT[4];   // MIXの LOOP A/B(小節。B=0は曲の最後まで) / タップテンポ / SONGページの再生モード(0 ONE LOOP,1 ALL SEQ,2 ALL SHUF,3 DEMO SEQ,4 DEMO SHUF,5 USER SEQ,6 USER SHUF)と繰り返し(0,1,2 = x1,x2,x4)
int8_t octS = 0; bool rec = false, selTap = false, seDone = false, zrUsed = false, zlUsed = false; uint16_t zTap = 0; bool zlPend = false, zrPend = false; uint8_t chordMod[2] = { 0, 0 };   // chordMod[MINUS/PLUS]: そのキーを押した瞬間に ZL(1)/ZR(2) を押していたか(離すまで保持。画面転送の途中でも入力を読むので、押した後に ZL を先に離しても取りこぼさない)
// zTap: ZL/ZR を「離したとき(PLUS/MINUSなどと組み合わせなかったとき)」に1回だけ届ける印(PLAY以外のページ)
 int songSel = 0, liveNote[8]; uint32_t seT = 0, msgUntil = 0;
char msg[16]; int pvNote[4]; uint8_t pvN = 0; uint32_t pvOffT = 0, pvKitT = 0; int8_t pvKit = -1; int pvArpO[4]; uint8_t pvArpI = 4, pvArpV = 0; uint32_t pvArpT = 0;   // pvArp*: CHRDがARPのときの試聴(4音を順に鳴らす)の進み具合(pvArpI=4で待機)

static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int imax(int a, int b) { return a > b ? a : b; }
void noteName(int n, char* b) { snprintf(b, 6, "%s%d", NOTEN[n % 12], n / 12 - 1); }
void chName(uint8_t cb, char* b) { snprintf(b, 8, "%s%s", NOTEN[cb & 15], CQN[(cb >> 4) & 7]); }
void say(const char* s) { strncpy(msg, s, 15); msg[15] = 0; msgUntil = millis() + 1400; }
int winTop(int sel, int n, int vis) { int t = sel - vis / 2; if (t > n - vis) t = n - vis; if (t < 0) t = 0; return t; }
char chAt(const char* s, int i) { return i < (int)strlen(s) ? s[i] : '.'; }

// ---- スタイル適用 / 曲の生成 ----
// ---- 音色/キットの並び: カテゴリ順(→番号順)。L/R=表示順に1つずつ、ZL/ZR=カテゴリ単位 ----
static void ordBuild(const uint8_t* cat, int n, uint8_t* o) { int k = 0; for (int c = 0; c < 16; c++) for (int j = 0; j < n; j++) if (cat[j] == c) o[k++] = j; }
static int ordPos(const uint8_t* o, int n, int i) { for (int k = 0; k < n; k++) if (o[k] == i) return k; return 0; }
static int ordStep(const uint8_t* cat, int n, int i, int dir) { uint8_t o[128]; if (i >= n) i = 0; ordBuild(cat, n, o); return o[(ordPos(o, n, i) + n + dir) % n]; }
static int ordJump(const uint8_t* cat, int n, int i, int dir) {                  // 次/前のカテゴリの先頭
  uint8_t o[128]; if (i >= n) i = 0; ordBuild(cat, n, o); int r = ordPos(o, n, i), c = cat[i];
  for (int k = 1; k < n; k++) { int q = (r + dir * k + n * 2) % n; if (cat[o[q]] != c) { while (q > 0 && cat[o[q - 1]] == cat[o[q]]) q--; return o[q]; } }
  return i; }
int instStep(int i, int dir) { return ordStep(INST_CAT, NINST, i, dir); }
int instJump(int i, int dir) { return ordJump(INST_CAT, NINST, i, dir); }
int kitStep(int i, int dir) { return ordStep(KIT_CAT, NKIT, i, dir); }
int kitJump(int i, int dir) { return ordJump(KIT_CAT, NKIT, i, dir); }
int styleRank(int s) { for (int i = 0; i < NSTYLE; i++) if (STYLE_ORD[i] == s) return i; return 0; }          // 表示順(ジャンルごとにまとまる)での位置
int styleStep(int s, int dir) {                                                    // 同じジャンル内で次/前のタイプ(端は回り込み)
  int r = styleRank(s); for (int k = 1; k < NSTYLE; k++) { int q = STYLE_ORD[(r + dir * k + NSTYLE * 2) % NSTYLE]; if (!strcmp(STYLE[q].genre, STYLE[s].genre)) return q; } return s; }
int genreStep(int s, int dir) {                                                    // 次/前のジャンルの先頭のタイプ
  int r = styleRank(s); for (int k = 1; k < NSTYLE; k++) { int q = STYLE_ORD[(r + dir * k + NSTYLE * 2) % NSTYLE]; if (strcmp(STYLE[q].genre, STYLE[s].genre)) {
    int rr = styleRank(q); while (rr > 0 && !strcmp(STYLE[STYLE_ORD[rr - 1]].genre, STYLE[q].genre)) rr--; return STYLE_ORD[rr]; } } return s; }
int genreSize(int s, int* pos) { int n = 0; for (int i = 0; i < NSTYLE; i++) { int q = STYLE_ORD[i]; if (!strcmp(STYLE[q].genre, STYLE[s].genre)) { if (q == s && pos) *pos = n; n++; } } return n; }
int styleCount() { return NSTYLE; }
int kitCount() { return NKIT; }
int progCount() { return NPROG; }
int styleProg(int i) { return STYLE_PROG[i]; }
int styleLead(int i) { return STYLE_LEAD[i]; }
int progCatCount() { return NPCAT; }
const PProg& progDef(int i) { return PROG[i]; }
const char* progCatName(int i) { return PCATN[i]; }
int leadCount() { return NLEAD; }
int leadCatCount() { return NLCAT; }
const PLead& leadDef(int i) { return LEADP[i]; }
int figCount() { return NFIG; }
int figCatCount() { return NFCAT; }
const PFig& figDef(int i) { return FIGP[i]; }
int bfigCount() { return NBFIG; }
int bfigCatCount() { return NBFCAT; }
const PBFig& bfigDef(int i) { return BFIGP[i]; }
const Inst& instDef(int i) { return INST[i]; }
int instCat(int i) { return INST_CAT[i]; }
int kitCat(int i) { return KIT_CAT[i]; }
int instCatCount() { return NICAT; }
int kitCatCount() { return NKCAT; }
const char* kitName(int i) { return KNAME[i]; }
int instCount() { return NINST; }                                                // (テスト用の窓口)
const StyleDef& styleDef(int i) { return STYLE[i]; }
const PSec& styleSec(int i, int sec) { return PSECS[i][sec]; }
void presetLoad(const PSec& sc, uint8_t track, uint8_t slot) {                     // ライブラリの1区間を、指定トラックの指定パターン枠へ読み込む(track 0=DRUM 1=BASS 2=CHORD)
  if (track == 0) memcpy(S.dr[slot & 3], sc.dr, 32);
  else if (track == 1) for (int s = 0; s < 16; s++) { uint8_t v = (sc.bs[s >> 1] >> ((s & 1) * 4)) & 15; S.bs[slot & 3][s] = (v == 7) ? 128 : v; }
  else if (track == 2) for (int s = 0; s < 16; s++) { uint8_t v = (sc.cr[s >> 2] >> ((s & 3) * 2)) & 3; S.cr[slot & 3][s] = (v == 2) ? 128 : v; }
}
void applyStyle(int i) {                                                          // スタイル一括適用: テンポ/音色 + A=MAIN B=VAR C=BREAK D=FILL1 (全トラック) + 小節の並び
  const StyleDef& D = STYLE[i]; S.style = i; S.bpm = D.bpm; S.swing = D.swing; S.inst[0] = D.kit; S.inst[1] = D.bassI; S.inst[2] = D.chordI; S.tmode[0] = 0; S.tmode[1] = D.tm; S.tmode[2] = 0;
  memset(S.dr, 0, sizeof S.dr); memset(S.bs, 0, sizeof S.bs); memset(S.cr, 0, sizeof S.cr);
  static const uint8_t SLOTSEC[4] = { SEC_MAIN, SEC_VAR, SEC_BREAK, SEC_FILL1 };
  for (int pt = 0; pt < 4; pt++) for (int t = 0; t < 3; t++) presetLoad(PSECS[i][SLOTSEC[pt]], t, pt);
  for (int b = 0; b < 16; b++) { uint8_t idx = "BAAD"[b % 4] - 'A'; S.sel[0][b] = idx; S.sel[1][b] = S.sel[2][b] = (idx == 1) ? 1 : 0; }
}
void resetCursor() { histReset(); loopA = 1; loopB = 0; arCur = curStep = 0; selTrack = 0; curLane = 0; arRow = 0; padScale = S.scale; penC = 1; penN = S.key + 60; for (int t = 0; t < 4; t++) edPat[t] = 0; styleSel = S.style < NSTYLE ? S.style : 0; }
// ---- 曲の組み立て(いまの曲 S を書き換えずに、別の Song に作る。SONGページの内容表示・試聴・プレイリストが使う) ----
void buildDemo(Song& t, int idx) {            // デモ曲(従来のテキスト形式)を パターン+コード進行 に変換して t に作る
  const SongDef& D = DEMO[idx];
  auto dG = [&](uint8_t pi, uint8_t l, uint8_t st) { return (uint8_t)((t.dr[pi & 3][l * 4 + (st >> 2)] >> ((st & 3) * 2)) & 3); };
  auto dS = [&](uint8_t pi, uint8_t l, uint8_t st, uint8_t v) { uint8_t& b = t.dr[pi & 3][l * 4 + (st >> 2)]; uint8_t sh = (st & 3) * 2; b = (b & ~(3 << sh)) | ((v & 3) << sh); };
  memset(&t, 0, sizeof t); vocDefaults(t); t.magic = 0xA5; t.bars = 4; t.bpm = D.bpm; t.swing = D.swing; t.key = D.key; t.scale = D.scale;
  for (int i = 0; i < 6; i++) { t.inst[i] = D.inst[i]; t.fx[i] = D.fx[i]; }
  static const uint8_t dv[6] = {7, 6, 5, 6, 6, 6}; memcpy(t.vol, dv, 6); t.tmode[1] = D.tm; t.style = STYLE_NONE;
  int n = SCN[D.scale];
  for (int s = 0; s < 16; s++) {
    for (int l = 0; l < 7; l++) { char c = chAt(D.dr[l], s); uint8_t v = c == 'X' ? 3 : (c == 'x' ? 2 : (c == 'o' ? 1 : 0)); dS(0, l, s, v); dS(1, l, s, v); }
    dS(1, 7, s, chAt(D.dr[7], s) == 'X' ? 3 : 0);
    for (int l : {2, 3, 6}) dS(2, l, s, dG(0, l, s));
    for (int l = 0; l < 8; l++) dS(3, l, s, dG(0, l, s));
    if (D.fill && s >= 12) { dS(3, 1, s, s == 15 ? 3 : 2); if (s >= 14) dS(3, 4, s, 2); }
    char b = chAt(D.bass, s), c = chAt(D.chord, s);
    t.bs[0][s] = b == '0' ? 1 : (b == '3' ? 2 : (b == '5' ? 3 : (b == '8' ? 4 : (b == '-' ? 128 : 0)))); t.cr[0][s] = c == 'x' ? 1 : (c == '-' ? 128 : 0);
  }
  for (int bar = 0; bar < 4; bar++) {
    int deg = D.prog[bar], r0 = scaleNote(D.key, D.scale, deg), th = scaleNote(D.key, D.scale, deg + 2) - r0, fi = scaleNote(D.key, D.scale, deg + 4) - r0, q;
    q = (fi == 6) ? 6 : (th == 5 ? 5 : (th <= 3 ? 1 : 0)); t.chord[bar] = (q << 4) | (((r0 % 12) + 12) % 12);
    t.sel[0][bar] = (bar == 0 && chAt(D.dr[7], 0) == 'X') ? 1 : ((bar == 3 && D.fill) ? 3 : 0); t.sel[1][bar] = t.sel[2][bar] = 0; t.sel[3][bar] = bar;
    for (int s = 0; s < 16; s++) { char c3 = chAt(D.lead[bar], s); int ld = -999;
      if (c3 >= '1' && c3 <= '7') ld = c3 - '1'; else if (c3 >= 'a' && c3 <= 'g') ld = c3 - 'a' + n; else if (c3 >= 'A' && c3 <= 'G') ld = c3 - 'A' - n;
      t.ld[bar][s] = (c3 == '-') ? 128 : (ld == -999 ? 0 : iclamp(scaleNote(D.key + 60, D.scale, ld), 1, 127)); }
  }
}
void buildEmpty(Song& t) {                    // 本当に空の曲: パターンは全部空 / コードは全部C / スタイルなし(STYLE_NONE)。音色とFXは基本の値、テンポ120
  memset(&t, 0, sizeof t); vocDefaults(t); t.magic = 0xA5; t.bars = 4; t.bpm = 120; t.swing = 0; t.key = 0; t.scale = 0; t.style = STYLE_NONE;
  static const uint8_t iv[6] = {0, 4, 5, 10, 0, 10}, dv[6] = {7, 6, 5, 6, 6, 6}, fv[6] = {0, 0, 8, 1, 1, 1};
  memcpy(t.inst, iv, 6); memcpy(t.vol, dv, 6); memcpy(t.fx, fv, 6); t.tmode[1] = 1;
}
void loadDemo(int idx) {                      // デモ曲を読み込む(編集中の曲は置き換わる)
  uint8_t mv = S.vol[5]; gPlay = false; seqCmd = 2; delay(2); static Song t; buildDemo(t, idx); S = t; S.vol[5] = mv; gMute = 0; gSolo = 0; resetCursor();
}
void newEmpty() {                             // NEW (EMPTY): 本当に空の曲
  uint8_t mv = S.vol[5]; gPlay = false; seqCmd = 2; delay(2); static Song t; buildEmpty(t); S = t; S.vol[5] = mv; gMute = 0; gSolo = 0; resetCursor();
}
void transpose(int dl) {
  S.key = (S.key + dl + 12) % 12;
  for (int b = 0; b < 16; b++) S.chord[b] = (S.chord[b] & 0xF0) | (((S.chord[b] & 15) + dl + 12) % 12);
  for (int t = 0; t < 8; t++) for (int p = 0; p < 16; p++) { int n = S.ld[t][p]; if (n > 0 && n < 128) S.ld[t][p] = iclamp(n + dl, 1, 127); }
  penN = iclamp(penN + dl, 12, 108);
}
void fixSmp(Song& s) { for (int k = 0; k < 8; k++) if (s.dsmp[k] > NSMP) s.dsmp[k] = 0; for (int k = 0; k < 3; k++) if (s.tsmp[k] > NSMP) s.tsmp[k] = 0; }   // サンプル数が減った場合の保険
void fixPan(Song& s) { for (int i = 0; i < 5; i++) if (s.pan[i] < -2 || s.pan[i] > 2) s.pan[i] = 0; if (s.wide > 2) s.wide = 0; }   // 範囲外(壊れた/旧データ)はセンター/OFF
uint32_t panPack(const Song& s) { uint32_t v = 0; for (int i = 0; i < 5; i++) { int p = s.pan[i]; if (p < -2 || p > 2) p = 0; v |= (uint32_t)(p + 2) << (3 * i); } v |= (uint32_t)(s.wide > 2 ? 0 : s.wide) << 15; return v; }
bool panUnpack(Song& t, uint32_t v) { int8_t p[5]; for (int i = 0; i < 5; i++) { int c = (v >> (3 * i)) & 7; if (c > 4) return false; p[i] = (int8_t)(c - 2); } int w = (v >> 15) & 3; if (w > 2) return false; for (int i = 0; i < 5; i++) t.pan[i] = p[i]; t.wide = (uint8_t)w; return true; }
void eepromFix() {                                                                  // 起動時: 旧レイアウト(8曲)なら、歌詞領域(=旧スロット6,7)を空にしてレイアウト識別子を書く
  if (EEPROM.read(LAYOUT_MARK) == LAYOUT_VER) return;
  for (int i = LYRBASE; i < EXTBASE; i++) EEPROM.write(i, 0xFF);
  for (int i = EXTBASE + NSLOT * EXTSZ; i < 4096; i++) EEPROM.write(i, 0xFF);
  EEPROM.write(LAYOUT_MARK, LAYOUT_VER); EEPROM.commit();
}
uint8_t lyrSum(const Song& s) { uint8_t c = 0xE3; for (int k = 0; k < 16; k++) c += s.voc[k]; c += s.lyrN; for (int k = 0; k < LYRMAX; k++) c += s.lyr[k]; return c; }
void saveSlot(int i) {
  const uint8_t* p = (const uint8_t*)&S; int b = i * SLOTSZ, e = EXTBASE + i * EXTSZ, l = LYRBASE + i * LYRSZ;
  for (int k = 0; k < SONG_V1; k++) EEPROM.write(b + k, p[k]);
  EEPROM.write(e, 0xE1); for (int k = 0; k < 8; k++) EEPROM.write(e + 1 + k, S.dsmp[k]); for (int k = 0; k < 3; k++) EEPROM.write(e + 9 + k, S.tsmp[k]);
  { uint32_t pv = panPack(S); EEPROM.write(e + PANOFS, 0xE5); for (int k = 0; k < 3; k++) EEPROM.write(e + PANOFS + 1 + k, (pv >> (8 * k)) & 255); }   // パンとWIDE(v28)
  EEPROM.write(l, 0xE3); for (int k = 0; k < 16; k++) EEPROM.write(l + 1 + k, S.voc[k]); EEPROM.write(l + 17, S.lyrN); for (int k = 0; k < LYRMAX; k++) EEPROM.write(l + 18 + k, S.lyr[k]); EEPROM.write(l + 18 + LYRMAX, lyrSum(S));
  EEPROM.commit();
}
bool readSlot(int i, Song& t) {               // USER SLOT i を t に読む(壊れている/空なら false)。編集中の曲には触らない
  memset(&t, 0, sizeof t); uint8_t* p = (uint8_t*)&t; int b = i * SLOTSZ, e = EXTBASE + i * EXTSZ, l = LYRBASE + i * LYRSZ;
  for (int k = 0; k < SONG_V1; k++) p[k] = EEPROM.read(b + k);
  if (t.magic != 0xA6 || t.bars < 1 || t.bars > 16 || t.scale >= NSC) return false;
  if (EEPROM.read(e) == 0xE1) { for (int k = 0; k < 8; k++) t.dsmp[k] = EEPROM.read(e + 1 + k); for (int k = 0; k < 3; k++) t.tsmp[k] = EEPROM.read(e + 9 + k); }   // 旧データには無い → 全部0(内蔵音)
  if (EEPROM.read(e + PANOFS) == 0xE5) { uint32_t pv = 0; for (int k = 0; k < 3; k++) pv |= (uint32_t)EEPROM.read(e + PANOFS + 1 + k) << (8 * k); panUnpack(t, pv); }   // 旧データ/壊れた値 → 全部センター・WIDE OFF(memsetで0のまま)
  vocDefaults(t);                                                                   // 歌詞領域が無い/壊れている曲は、歌声OFF・歌詞なし
  if (EEPROM.read(l) == 0xE3) { Song c; memset(&c, 0, sizeof c); for (int k = 0; k < 16; k++) c.voc[k] = EEPROM.read(l + 1 + k); c.lyrN = EEPROM.read(l + 17); for (int k = 0; k < LYRMAX; k++) c.lyr[k] = EEPROM.read(l + 18 + k);
    if (EEPROM.read(l + 18 + LYRMAX) == lyrSum(c)) { memcpy(t.voc, c.voc, sizeof t.voc); t.lyrN = c.lyrN; memcpy(t.lyr, c.lyr, sizeof t.lyr); } }
  fixSmp(t); fixVoc(t); fixPan(t); t.magic = 0xA5; return true;
}
bool loadSlot(int i) {
  static Song t; if (!readSlot(i, t)) return false;
  uint8_t mv = S.vol[5]; gPlay = false; seqCmd = 2; delay(2); S = t; S.vol[5] = mv; gMute = 0; gSolo = 0; resetCursor(); return true;
}

// ---- 再生まわり: ループ範囲 / タップテンポ / START(カーソル小節から・カウントイン) ----
void loopStepA(int dlt) { int effB = loopB == 0 ? S.bars : imin(loopB, S.bars), a = iclamp(loopA + dlt, 1, S.bars); loopA = (uint8_t)a; if (effB < a) loopB = (a >= S.bars) ? 0 : (uint8_t)a; }   // LOOP A: ループの最初の小節
void loopStepB(int dlt) { int a = iclamp(loopA, 1, S.bars), effB = loopB == 0 ? S.bars : imin(loopB, S.bars), nb = iclamp(effB + dlt, a, S.bars); loopB = (nb >= S.bars) ? 0 : (uint8_t)nb; }   // LOOP B: ループの最後の小節
void loopSync() {                                                                    // MIXの LOOP A/B を、いまの曲の小節数に合わせてエンジンへ渡す(A=1でBが最後なら範囲なし)
  int bars = S.bars < 1 ? 1 : S.bars, a = iclamp(loopA, 1, bars), b = (loopB == 0 || loopB > bars) ? bars : loopB; if (b < a) b = a;
  loopLo = (uint16_t)((a - 1) * 16); loopHi = (uint16_t)(b * 16); loopOn = !(a == 1 && b == bars);
}
void tapTempo(uint32_t now) {                                                        // MIX の TEMPO 行で A を叩く: 直近4回の間隔の平均。2秒あくとやり直し
  if (tapN && now - tapLast > 2000) tapN = 0; tapLast = now;
  if (tapN < 4) tapT[tapN++] = now; else { for (int i = 0; i < 3; i++) tapT[i] = tapT[i + 1]; tapT[3] = now; }
  if (tapN < 2) { say("TAP..."); return; }
  uint32_t avg = (tapT[tapN - 1] - tapT[0]) / (tapN - 1); if (avg == 0) return;
  S.bpm = iclamp((int)((60000UL + avg / 2) / avg), 50, 200); char b[16]; snprintf(b, 16, "TAP %d", S.bpm); say(b);
}
void startPlayback() {                                                               // START: ARRページならカーソルの小節から / ループ範囲があればその中から / RECが入っていれば1小節のカウントインのあと
  loopSync(); uint16_t pos = (gbPage == 2) ? (uint16_t)arCur * 16 : 0;
  if (loopOn && (pos < loopLo || pos >= loopHi)) pos = loopLo;
  startPos = (uint8_t)pos; seqCmd = rec ? 5 : 1;
}

// ---- SONGページ: 内容表示 / 試聴 / プレイリスト ----
static Song Sbak;                                                                    // 試聴中: 編集中の曲の退避(試聴をやめると元どおりに戻す)
uint8_t spMute = 0, spSolo = 0, spOrd[24], spOrdN = 0, spOrdK = 0, spNextK = 0; bool spRec = false; uint32_t spRng = 2463534242u;
const char* const PLMN[7] = { "ONE LOOP", "ALL SEQ", "ALL SHUF", "DEMO SEQ", "DEMO SHUF", "USER SEQ", "USER SHUF" };
const uint8_t PLREP[3] = { 1, 2, 4 };
uint32_t spRand() { spRng ^= spRng << 13; spRng ^= spRng >> 17; spRng ^= spRng << 5; return spRng; }
bool songBuild(int idx, Song& t) {                                                   // 曲番号(0..15 デモ / 16 NEW / 17.. USER)から曲を作る。空のスロットは false
  if (idx < NDEMO) { buildDemo(t, idx); return true; } if (idx == NDEMO) { buildEmpty(t); return true; } return readSlot(idx - NDEMO - 1, t);
}
void songInfo(int idx, char* l1, char* l2, char* l3, bool* kana) {                  // SONGページ右画面の3行(l3は64バイト)。いまの曲には触らない
  static Song t; *kana = false; l1[0] = l2[0] = l3[0] = 0; bool isNew = (idx == NDEMO);
  if (!songBuild(idx, t)) { strcpy(l1, "EMPTY SLOT"); strcpy(l2, "NOTHING SAVED YET"); return; }
  snprintf(l1, 24, "%dBAR %dBPM KEY %s", t.bars, t.bpm, NOTEN[t.key % 12]);
  if (idx < NDEMO) snprintf(l2, 24, "%s", DEMO[idx].genre); else if (isNew) strcpy(l2, "EMPTY: NO STYLE"); else if (t.style < NSTYLE) snprintf(l2, 24, "%s", STYLE[t.style].name); else strcpy(l2, "NO STYLE");
  if (!isNew && t.lyrN > 0) { *kana = true; strcpy(l3, "LY:"); int n = 0; for (int i = 0; i < t.lyrN && n < 9; i++, n++) { if (t.lyr[i] == SYL_END) break; strncat(l3, moraStr(t.lyr[i]), 20); } }
  else { char cn[8]; for (int i = 0; i < t.bars && i < 4; i++) { chName(t.chord[i], cn); if (i) strcat(l3, " "); strcat(l3, cn); } }
}
int spRange(uint8_t mode, uint8_t* out) {                                            // 再生モードの範囲: 1,2=ALL(デモ+USER) 3,4=DEMO 5,6=USER。空のスロットは飛ばす
  int n = 0; bool dm = mode >= 1 && mode <= 4, us = (mode >= 1 && mode <= 2) || mode >= 5; static Song t;
  if (dm) for (int i = 0; i < NDEMO; i++) out[n++] = i;
  if (us) for (int i = 0; i < NSLOT; i++) if (readSlot(i, t)) out[n++] = NDEMO + 1 + i;
  return n;
}
void spShuffle(uint8_t first) {                                                      // 並びをシャッフル(first が範囲にあれば先頭に。前の周の最後と同じ曲が続かないようにする)
  for (int i = spOrdN - 1; i > 0; i--) { int j = spRand() % (i + 1); uint8_t x = spOrd[i]; spOrd[i] = spOrd[j]; spOrd[j] = x; }
  if (first != 255) for (int i = 0; i < spOrdN; i++) if (spOrd[i] == first) { uint8_t x = spOrd[0]; spOrd[0] = spOrd[i]; spOrd[i] = x; break; }
}
void spBuildOrder(int cur) {                                                         // 再生モードから曲の並びを作る。cur = いま鳴らす曲(範囲にあれば並びの先頭/その位置)
  spOrdN = spRange(plMode, spOrd); spOrdK = 0; spNextK = 0; if (spOrdN == 0) return;
  bool shuf = (plMode == 2 || plMode == 4 || plMode == 6); int at = -1; for (int i = 0; i < spOrdN; i++) if (spOrd[i] == cur) at = i;
  if (shuf) { spShuffle(at >= 0 ? (uint8_t)cur : 255); spOrdK = 0; } else spOrdK = at >= 0 ? at : 0;
}
void spPrepare() {                                                                   // 次の曲を Snext に作っておく(プレイリストのとき。曲の頭で core1 が入れ替える)
  spReady = false; spPlaylist = false;
  if (plMode == 0 || spOrdN == 0) return;
  int k = spOrdK + 1; uint8_t prevLast = spOrd[spOrdN - 1];
  if (k >= spOrdN) { if (plMode == 2 || plMode == 4 || plMode == 6) { spShuffle(255); if (spOrdN > 1 && spOrd[0] == prevLast) { uint8_t x = spOrd[0]; spOrd[0] = spOrd[1]; spOrd[1] = x; } } k = 0; }
  spPlaylist = true; spWant = PLREP[plRep % 3]; spVol = Sbak.vol[5]; spNextK = k;
  if (!songBuild(spOrd[k], Snext)) { spPlaylist = false; return; }                // (消えたスロットなど)作れなければ、いまの曲のままループ
  spNextIdx = spOrd[k]; spReady = true;
}
void spStop() {                                                                      // 試聴をやめて、編集中の曲を(ビット単位で)元に戻す
  if (!spOn) return;
  spPlaylist = false; spReady = false; gPlay = false; seqCmd = 2; delay(2); memcpy(&S, &Sbak, sizeof S); gMute = spMute; gSolo = spSolo; rec = spRec; spOn = false; spChanged = false;
}
bool spPlayIdx(int idx) {                                                            // idx の曲を試聴する(試聴中なら切り替え)。鳴らせない(空)なら false
  if (idx == NDEMO) { say("NOTHING TO HEAR"); return false; }
  static Song t; if (!songBuild(idx, t)) { say("EMPTY SLOT"); return false; }
  if (!spOn) { histCommit(false); memcpy(&Sbak, &S, sizeof S); spMute = gMute; spSolo = gSolo; spRec = rec; rec = false; spOn = true; spRng ^= millis() * 2654435761u; }
  spPlaylist = false; spReady = false; gPlay = false; seqCmd = 2; delay(2);
  S = t; S.vol[5] = Sbak.vol[5]; gMute = 0; gSolo = 0; spCur = idx; startPos = 0; seqCmd = 1;
  spBuildOrder(idx); spPrepare(); return true;
}
void spStartKey() {                                                                  // SONGページの START: 試聴の開始/停止
  if (spOn) { spStop(); say("STOPPED"); return; }
  int idx = songSel;
  if (plMode != 0) { uint8_t r[24]; int n = spRange(plMode, r); if (n == 0) { say("NO SONGS"); return; } bool in = false; for (int i = 0; i < n; i++) if (r[i] == idx) in = true; if (!in) idx = r[0]; songSel = idx; }
  spPlayIdx(idx);
}
void spPoll() { if (spChanged) { spChanged = false; songSel = spCur; spOrdK = spNextK; spPrepare(); } }   // 曲が入れ替わったら、選択を追従させて次の曲を用意する

// ---- プレビュー ----
void pvStop() { for (int i = 0; i < pvN; i++) pushEv(3, 0, pvNote[i], 0, 0); pvN = 0; pvArpI = 4; }
void audNote(uint8_t inst, int note) { pvStop(); pushEv(1, inst, note, 230, 0); pvNote[0] = note; pvN = 1; pvOffT = millis() + 300; }
void audKit(uint8_t kit) { pvStop(); pushEv(2, kit, 0, 3, 0); pvKit = kit; pvKitT = millis() + 170; }
void audTrkNote(uint8_t trk, int note) {                                            // trk 1..3: サンプル割り当てがあればサンプルで試聴 / LEADは歌声ONなら歌で試聴
  if (trk == 3 && S.voc[0]) { pushEv(9, audCode(), note, 40, 0); return; }
  if (S.tsmp[trk - 1]) { pvStop(); pushEv(6, S.tsmp[trk - 1] - 1, note, 230, 1); } else audNote(S.inst[trk], note);
}
void audChord(uint8_t cb) {
  pvStop(); int o[4]; chordTones(cb, 48, o);
  if (S.tsmp[1]) { for (int k = 0; k < 3; k++) pushEv(6, S.tsmp[1] - 1, o[k], 200, 1); return; }
  for (int k = 0; k < 3; k++) { pushEv(1, S.inst[2], o[k], 200, 0); pvNote[k] = o[k]; } pvN = 3; pvOffT = millis() + 450;
}
void pvChordNote(int note, uint8_t vel) {                                           // 試聴の1音(CHRDにサンプルが割り当てられていればサンプル、なければ音色)
  if (S.tsmp[1]) { pushEv(6, S.tsmp[1] - 1, note, vel, 1); return; }
  pushEv(1, S.inst[2], note, vel, 0); if (pvN < 4) pvNote[pvN++] = note; pvOffT = millis() + 450;
}
void audChordMode(uint8_t cb) {                                                      // CHRDの試聴: 演奏モード(MONO/CHORD/ARP)どおりに鳴らす(エンジンの trigStep と同じ音・同じ強さ)
  pvStop(); int o[4]; chordTones(cb, 48, o); uint8_t q = cb >> 4, md = S.tmode[1];
  if (md == 1) { pvChordNote(o[0], 190); pvChordNote(o[1], 190); pvChordNote((q >= 2 && q <= 4) ? o[3] : o[2], 190); }
  else if (md == 2) { for (int k = 0; k < 4; k++) pvArpO[k] = o[k]; pvArpV = 255; pvChordNote(o[0], 255); pvArpI = 1; pvArpT = millis() + 130; }   // ARP: 4音を130msおきに順番に
  else pvChordNote(o[0], 255);
}
void pvArpPoll(uint32_t now) { if (pvArpI < 4 && now >= pvArpT) { pvChordNote(pvArpO[pvArpI], pvArpV); pvArpI++; pvArpT = now + 130; } }
void previewSlot() {
  switch (soundSel) {
    case 0: audKit(S.inst[0]); break;
    case 4: audKit(S.inst[4]); break;
    case 1: audTrkNote(1, bassNote(S.chord[0], 1)); break;
    case 2: audChordMode(S.chord[0]); break;
    case 3: audTrkNote(3, S.key + 60 + 4); break;
    case 5: audNote(S.inst[5], S.key + 60); break;
    case 7: { int si = iclamp(sBank * 8, 0, NSMP - 1); pushEv(6, si, SMPROOT[si], 255, 1); } break;
    case 8: pushEv(6, sKey, SMPROOT[sKey], 255, 1); break;
  }
}

// ---- SMPL: サンプル割り当て (行0-7=ドラムの各レーン / 8=BASS / 9=CHORD / 10=LEAD) ----
uint8_t* smpSlot(uint8_t r) { return r < 8 ? &S.dsmp[r] : &S.tsmp[r - 8]; }
const char* smpRowName(uint8_t r) { static const char* const M[3] = { "BASS", "CHORD", "LEAD" }; return r < 8 ? LN[r] : M[r - 8]; }
void smpAudition(uint8_t r) {
  uint8_t v = *smpSlot(r);
  if (r < 8) { pvStop(); if (v && v <= NSMP) pushEv(6, v - 1, SMPROOT[v - 1], 255, 1); else pushEv(2, S.inst[0], r, 3, 0); }
  else if (r == 9) audChord(S.chord[0]);
  else audTrkNote(r == 8 ? 1 : 3, r == 8 ? bassNote(S.chord[0], 1) : S.key + 60 + 4);
}

// ---- ライブパッド / REC ----
// ---- USB MIDI入力(PC経由): ブラウザツールが "M <status> <d1> <d2>" で転送してくる (ノートオン/オフ, CC120/123=全ノートオフ) ----
void keyOn(uint8_t src, int n, uint16_t vel) {                                      // 鍵(パッドKEYS/SPLIT/SMP KEYS, MIDI鍵盤)を押した: ARP ONならアルペジエーターへ、OFFなら直接発音
  if (arpOn) pushEv(7, src, n, vel, 0); else if (src) pushEv(6, src - 1, n, vel, 0); else pushEv(1, S.inst[5], n, vel, 0);
}
void keyOff(int n) { pushEv(3, 0, n, 0, 0); pushEv(8, 0, n, 0, 0); }                 // 発音中の音も、アルペジエーターの保持音も離す(途中でARPを切り替えても音が残らない)
void arpSet(bool on) { arpOn = on ? 1 : 0; pushEv(8, 0, 255, 0, 0); say(on ? "ARP ON" : "ARP OFF"); }
void arpRecPoll() {                                                                 // アルペジエーターが鳴らした音(ステップに乗ったもの)をREC対象トラックに記録
  while (arpQt != arpQh) { uint8_t n = arpQn[arpQt], p = arpQp[arpQt]; arpQt = (arpQt + 1) & 7; if (rec && gPlay && !ciLeft) recNoteAt(n, p); }
}
uint8_t mNote[128];                                                                 // 押されているMIDIノート -> 実際に鳴らした音程(0=押されていない)
void midiAllOff() { for (int n = 0; n < 128; n++) if (mNote[n]) { keyOff(mNote[n]); mNote[n] = 0; } }
void allOff() { midiAllOff(); for (int p = 0; p < 8; p++) if (liveNote[p]) { keyOff(liveNote[p]); liveNote[p] = 0; } pushEv(8, 0, 254, 0, 0); fxHold = 0; fxRemote = 0; remPadHeld = 0; pvStop(); }   // 254=指を全部離した(ラッチ中の音は残す)。遠隔でつかんでいるものも離す
uint8_t quantPos() { uint16_t len = S.bars * 16; int p = gPos; if (gPhase >= 128) { p++; if (p >= len) p = 0; } return p; }
void recNoteAt(int n, uint8_t p) {
  uint8_t bar = (p >> 4) & 15, st = p & 15;
  if (recTrack == 2) S.ld[selIdx(3, bar)][st] = iclamp(n - selTr(3, bar), 1, 127);                 // 小節に移調が付いていても、弾いた音がそのまま鳴るように打ち消して記録
  else if (recTrack == 1) S.cr[selIdx(2, bar) & 3][st] = 1;
  else { int iv = ((((n - selTr(1, bar)) - (S.chord[bar] & 15)) % 12) + 12) % 12; S.bs[selIdx(1, bar) & 3][st] = (iv == 0) ? 1 : (iv <= 5 ? 2 : (iv <= 9 ? 3 : 5)); }
}
void recNote(int n) { recNoteAt(n, quantPos()); }
int padNote(int p) { int deg = (padMode == 1 || padMode == 4) ? p : SPLITDEG[p - 4]; return iclamp(scaleNote(S.key + 60 + 12 * octS, padScale, deg), 1, 127); }
bool padIsDrum(int p) { return padMode == 0 || (padMode == 2 && p < 4); }
void padPress(int p) {
  if (held16 & (KZL | KZR)) return;
  if (padMode == 3) { int si = sBank * 8 + p; if (si < NSMP) pushEv(6, si, SMPROOT[si], 255, 1); return; }                       // サンプル(ワンショット)
  if (padMode == 4) { int n = SMPROOT[sKey] + (padNote(p) - (S.key + 60)); n = iclamp(n, 1, 127); keyOn(sKey + 1, n, 255); liveNote[p] = n; return; }   // サンプル鍵盤
  if (padIsDrum(p)) { uint8_t l = padLane[p]; pushEv(2, S.inst[4], l, 3, 1); if (rec && gPlay && !ciLeft) { uint8_t q = quantPos(); drSet(S.sel[0][(q >> 4) & 15], l, q & 15, 2); } }
  else { int n = padNote(p); keyOn(0, n, 255); liveNote[p] = n; if (rec && gPlay && !ciLeft && !arpOn) recNote(n); }          // ARP ONのときはアルペジエーターが鳴らした音を記録する
}
void padRelease(int p) { if (liveNote[p]) { keyOff(liveNote[p]); liveNote[p] = 0; } }
int gmLane(int n) {                                                                 // GMドラムのノート番号 -> ドラム8レーン (-1=対象外)
  switch (n) {
    case 35: case 36: return 0;                                                     // KICK
    case 37: case 38: case 40: return 1;                                            // SNARE (サイドスティック/スネア)
    case 42: case 44: return 2;                                                     // HAT (クローズ/ペダル)
    case 46: return 3;                                                              // OPEN HAT
    case 41: case 43: case 45: case 47: case 48: case 50: return 4;                // TOM
    case 39: return 5;                                                              // CLAP
    case 49: case 51: case 52: case 55: case 57: case 59: return 7;                 // CRASH / RIDE
    default: return (n >= 53 && n <= 81) ? 6 : -1;                                  // その他の打楽器は PERC
  }
}
void midiIn(int s, int a, int b) {
  if (rMode || cur != GB_IDX) return;                                               // GROOVE BOX以外/WAV書き出し中は無視
  int ty = s & 0xF0, ch = s & 15; a &= 127; b &= 127;
  if (ty == 0x90 && b == 0) ty = 0x80;                                              // ベロシティ0のノートオン = ノートオフ
  if (ty == 0xB0) { if (a == 120 || a == 123) { midiAllOff(); pushEv(8, 0, 255, 0, 0); } return; }   // 全ノートオフ(ラッチ中の音も消す)
  if (ty == 0x90 && ch == 9) {                                                      // チャンネル10 = ドラム: 強弱は3段階(ゴースト/通常/アクセント)
    int l = gmLane(a); if (l < 0) return; uint8_t v = b < 50 ? 1 : (b < 100 ? 2 : 3);
    pushEv(2, S.inst[4], l, v, 1); if (rec && gPlay && !ciLeft) { uint8_t q = quantPos(); drSet(S.sel[0][(q >> 4) & 15], l, q & 15, v); }
  } else if (ty == 0x90) {                                                          // それ以外のチャンネル = 鍵盤(keySrc=0 なら PKEY音色 / 1 ならサンプル鍵盤。padMode には依存しない)
    if (mNote[a]) { keyOff(mNote[a]); mNote[a] = 0; }
    uint16_t vel = b * 2 > 255 ? 255 : b * 2;
    if (keySrc) { int n = iclamp(SMPROOT[sKey] + (a - 60), 1, 127); keyOn(sKey + 1, n, vel); mNote[a] = n; }
    else { int n = iclamp(a, 1, 127); keyOn(0, n, vel); mNote[a] = n; if (rec && gPlay && !ciLeft && !arpOn) recNote(n); }
  } else if (ty == 0x80 && ch != 9) { if (mNote[a]) { keyOff(mNote[a]); mNote[a] = 0; } }
}
uint8_t barUsing(uint8_t t, uint8_t pat) { for (uint8_t b = 0; b < S.bars && b < 16; b++) if (selIdx(t, b) == pat) return b; return 0; }   // そのパターンを使っている最初の小節(無ければ0)
void audToggle() {                                                                 // パターン試聴ループ ON/OFF (EDIT/ARRのSELECT長押し)
  if (gAud) { seqCmd = 2; say("STOPPED"); return; }
  uint8_t t, pat, bar;
  if (gbPage == 1) { t = selTrack; pat = edPat[t]; bar = barUsing(t, pat); }
  else if (gbPage == 2 && arRow >= 1) { t = arRow - 1; pat = selIdx(t, arCur); bar = arCur; }
  else { say("PICK A PATTERN ROW"); return; }
  pvStop(); audTrk = t; audPat = pat; audBar = bar; seqCmd = 3; say(audBand ? "LOOP: WITH BAND" : "LOOP: SOLO");
}
void audFollow() {                                                                 // 試聴中は、選択中のトラック/パターン/小節にループを追従させる。EDIT/ARR以外へ移ったら止める
  if (!gAud) return;
  if (gbPage == 1) { audTrk = selTrack; audPat = edPat[selTrack]; audBar = barUsing(selTrack, edPat[selTrack]); }
  else if (gbPage == 2) { if (arRow >= 1) { audTrk = arRow - 1; audPat = selIdx(arRow - 1, arCur); audBar = arCur; } }
  else seqCmd = 2;
}
void gbPoll(uint16_t dn, uint16_t up) {
  if (rMode) return;                                                              // WAV書き出し中は演奏入力を受け付けない
  uint32_t now = millis();
  // ZL/ZR は修飾キーにもなる(ZL+PLUS/MINUS=出力ボリューム ZR+PLUS/MINUS=そのページのトラックの音量)。何かと組み合わせて使ったら zlUsed/zrUsed を立てて、離したときの単独の動作を出さない
  // 押している間に別のキー(PLUS/MINUS以外)が押されたら、その時点で ZL/ZR の動作を確定する(指を重ねて「ZR Y A B」と続けて押しても、今までと同じ順番になる)
  { uint16_t padAll = 0; for (int p = 0; p < 8; p++) padAll |= PADBIT[p];
    if ((dn & ~(KZL | KZR | KMI | KPL)) && gbPage != 0) { if (zlPend) { zTap |= KZL; zlPend = false; } if (zrPend) { zTap |= KZR; zrPend = false; } }
    if (dn & KZL) { zlUsed = false; zlPend = (gbPage != 0); if (gbPage == 0 && (held16 & padAll)) zlUsed = true; }   // PLAY: パッドを押したまま ZL を押したらFX用(スケール巡回はしない)
    if (dn & KZR) { zrUsed = false; zrPend = (gbPage != 0); }
    if (dn & (KMI | KPL)) { if (held16 & KZL) zlUsed = true; if (held16 & KZR) zrUsed = true; }
    for (int k = 0; k < 2; k++) { uint16_t key = k ? KPL : KMI; if (dn & key) chordMod[k] = ((held16 & KZL) ? 1 : 0) | ((held16 & KZR) ? 2 : 0); else if (up & key) chordMod[k] = 0; }
    if (up & KZL) { if (zlPend && !zlUsed) zTap |= KZL; zlPend = false; }                // PLAY以外: 単独の ZL/ZR は離したときに P へ届く(上で確定済みなら届かない)
    if (up & KZR) { if (zrPend && !zrUsed) zTap |= KZR; zrPend = false; } }
  if (gbPage == 1) { if (dn & KY) { yUsed = false; selAnc = curStep; } if ((up & KY) && !yUsed && !edPre && !lpOn) { edMenu ^= 1; if (edMenu) edDst = (edPat[selTrack] + 1) % ((selTrack == 3) ? 8 : 4); } }   // EDIT: Yタップ=ツールを開閉 / Y+L/R=範囲選択
  if (gbPage == 2) { if ((up & KZL) && !zlUsed) audChord(S.chord[arCur]); }   // ARR: ZLをタップしたらコードを聴く(移調に使った時は鳴らさない)
  if (gbPage == 1 || gbPage == 2) {                                               // EDIT/ARR: SELECT 短押し(離した時)=トラック切替/EDITへ  長押し=パターン試聴
    if (dn & KSE) { seT = now; seDone = false; }
    if ((held16 & KSE) && !seDone && now - seT > 500) { seDone = true; audToggle(); }
    if ((up & KSE) && !seDone) selTap = true;
  }
  if (gbPage != 0) { fxHold = fxRemote; return; }                                  // PLAY以外では物理パッドのライブFXは無いが、遠隔のライブFXはどのページでも効く
  bool zr = held16 & KZR;
  if (dn & KZR) zrUsed = false;
  if (dn & KSE) { seT = now; seDone = false; if ((held16 & KZL) && !zr) { arpSet(!arpOn); seDone = true; zlUsed = true; } else if (zr) { recTrack = (recTrack + 1) % 3; zrUsed = true; seDone = true; say(recTrack == 0 ? "REC>T2 BASS" : (recTrack == 1 ? "REC>T3 CHRD" : "REC>T4 LEAD")); } }
  if ((held16 & KSE) && !seDone && now - seT > 500) { seDone = true; rec = !rec; gMetro = rec; if (rec && !gPlay) startPlayback(); }   // RECを入れたとき停止中なら、1小節のカウントインのあとに再生を始めて録音
  if ((up & KSE) && !seDone) padMode = (padMode + 1) % 5;
  for (int p = 0; p < 8; p++) {
    if (zr && (dn & PADBIT[p])) { zrUsed = true; if (p < 4) gMute ^= 1 << (p & 3); else gSolo ^= 1 << (p & 3); }
    else if (dn & PADBIT[p]) { if (held16 & KZL) zlUsed = true; padPress(p); }
    if (up & PADBIT[p]) padRelease(p);
  }
  if ((up & KZR) && !zrUsed) { octS++; if (octS > 1) octS = -1; }
  if ((up & KZL) && !zlUsed) { padScale = (padScale + 1) % NSC; say(SCNAME[padScale]); }   // ZL単独(離したとき)=パッドのスケールを巡回(ZR単独=オクターブと同じ作り)
  uint8_t fh = 0; if (held16 & KZL) for (int p = 0; p < 8; p++) if (held16 & PADBIT[p]) fh |= 1 << p;
  fxHold = fh | fxRemote;
}
void gbInit() { gbPage = 0; zTap = 0; zlPend = zrPend = false; chordMod[0] = chordMod[1] = 0; zlUsed = zrUsed = false; rec = false; gMetro = 0; gClick = 0; arpQt = arpQh; allOff(); loadDemo(songSel < NDEMO ? songSel : 0); }

// ---- 更新 ----
int prevLead(int pt, int p) { for (int i = p; i >= 0; i--) { int n = S.ld[pt][i]; if (n > 0 && n < 128) return n; if (n == 0) return 0; } return 0; }
int ctxTrack() {                                                                    // ZR+PLUS/MINUS の対象: 0..4=そのトラック 5=マスター -1=このページには対応するトラックがない
  switch (gbPage) {
    case 0: case 8: return 4;                                                       // PLAY / ARP = PAD
    case 1: return selTrack & 3;                                                    // EDIT = 編集中のトラック
    case 2: return arRow == 0 ? 2 : ((arRow - 1) & 3);                              // ARR = カーソルの行(コード行はCHORD)
    case 3: return soundSel <= 3 ? soundSel : (soundSel <= 5 ? 4 : -1);             // SOUND = 選んでいる行の楽器のトラック(キット=DRUM/PAD。STYLE/BANK/KEY行は無し)
    case 4: return mixSel <= 4 ? mixSel : (mixSel == 5 ? 5 : -1);                   // MIX = カーソルの行(MSTR行はマスター)
    case 9: return 3;                                                               // VOICE = LEAD(歌う声)
    default: return -1;                                                             // FX / SONG / SMPL
  }
}
void trackVolKey(int d) {
  int t = ctxTrack();
  if (t < 0) { say("NO TRACK"); return; }
  if (t == 5) { volStep(d); return; }
  S.vol[t] = (uint8_t)iclamp(S.vol[t] + d, 0, 8); char b[16]; snprintf(b, 16, "%s VOL %d", MIXN[t], S.vol[t]); say(b);
}
void gbUpdateInner() {
  if (rMode) { zTap = 0; zlPend = zrPend = false; chordMod[0] = chordMod[1] = 0; renderUi(); return; }
  uint32_t now = millis(); uint16_t P = pAcc | rAcc; pAcc = rAcc = 0;
  arpRecPoll(); histPoll();                                                       // 前のフレームまでの編集をUNDO履歴に積む
  loopSync(); spPoll();
  pvArpPoll(now); if (pvN && now > pvOffT && pvArpI >= 4) pvStop();
  if (pvKit >= 0 && now > pvKitT) { pushEv(2, pvKit, 1, 3, 0); pvKit = -1; }
  if (P & KS) { if (gbPage == 6) spStartKey(); else if (gPlay) seqCmd = 2; else startPlayback(); }
  P = (P & ~(KZL | KZR)) | zTap; zTap = 0;                                         // ZL/ZR は離したときに1回だけ届く(PLUS/MINUSなどと組み合わせたときは届かない)
  { for (int k = 0; k < 2; k++) { uint16_t key = k ? KPL : KMI; if (!(P & key)) continue; int d = k ? 1 : -1; bool zlh = chordMod[k] & 1, zrh = chordMod[k] & 2;   // 押した瞬間の ZL/ZR で決める(長押しのリピートも同じ)
      if (zlh && !zrh) { zlUsed = true; volStep(d); }                               // ZL+PLUS/MINUS = 出力ボリューム(どのページでも)
      else if (zrh && !zlh) { zrUsed = true; trackVolKey(d); }                      // ZR+PLUS/MINUS = そのページ/カーソルのトラックの音量
      else if (!zlh && !zrh) S.bpm = (uint16_t)iclamp((int)S.bpm + d, 50, 200);     // PLUS/MINUS だけ = テンポ
    } }
  if (P & (KL1 | KR1)) { if (spOn) spStop(); if (edPre) presetClose(false); if (lpOn) leadClose(false); if (cpOn) progClose(false); }   // 選択画面(PRESET / LEADフレーズ / コード進行)の途中でページを離れたら取り消し
  if (P & KL1) { gbPage = (gbPage + 9) % 10; allOff(); edMenu = 0; selOn = false; lyEdit = false; selTap = false; }
  if (P & KR1) {
    if (gbPage == 1) { uint8_t t = selTrack, pat = edPat[t]; arRow = t + 1; if (selIdx(t, arCur) != pat) { uint8_t b = barUsing(t, pat); if (selIdx(t, b) == pat) arCur = b; } }   // EDIT→ARR: 編集中のトラック行・そのパターンを使う小節へ
    gbPage = (gbPage + 1) % 10; allOff(); edMenu = 0; selOn = false; lyEdit = false; selTap = false;
  }
  int dlt = (P & KR) ? 1 : ((P & KL) ? -1 : 0);
  audFollow();
  switch (gbPage) {
    case 0: break;
    case 1: {                                                                       // EDIT: パターン編集
      if (edPre) { selTap = false; presetUpdate(P, dlt); break; }
      if (lpOn) { selTap = false; leadUpdate(P, dlt); break; }                       // LEADフレーズの選択画面: U/D=フレーズ ZL/ZR=カテゴリ L/R=オクターブ A=確定 B=取消                    // PRESET選択画面: U/D=スタイル L/R=区間 ZL/ZR=ジャンル A=確定 B=取消
      bool yh = held16 & KY, inMenu = edMenu;                                       // inMenu: このフレームの最初の状態(Bで閉じた直後に、同じBでセルを消さないため)
      if (yh && (P & (KA | KB | KX | KU | KD))) yUsed = true;                       // Yを押したまま他のキーを使ったら、離してもツールは開かない
      if (selTap) { selTap = false; selTrack = (selTrack + 1) & 3; selOn = false; }
      int np = (selTrack == 3) ? 8 : 4;
      if (P & KZL) { edPat[selTrack] = (edPat[selTrack] + np - 1) % np; selOn = false; }
      if (P & KZR) { edPat[selTrack] = (edPat[selTrack] + 1) % np; selOn = false; }
      if (edMenu && !yh) edMenuUpdate(P, dlt);                                     // ツール表示中: U/D=操作 L/R=値 A=実行 B=閉じる
      else {
        if (P & (KL | KR)) { curStep = ((P & KL) ? (curStep + 15) : (curStep + 1)) & 15;
          if (yh) { yUsed = true; selOn = true; selLo = selAnc < curStep ? selAnc : curStep; selHi = selAnc < curStep ? curStep : selAnc; } }   // Y+L/R: 範囲選択
        if (yh && (P & KB)) { selOn = false; yUsed = true; }                       // Y+B: 選択解除
      }
      uint8_t pi = edPat[selTrack], s = curStep;
      if (!inMenu && !yh) if (selTrack == 0) {
        if (P & KU) curLane = (curLane + 7) & 7; if (P & KD) curLane = (curLane + 1) & 7;
        if (P & KA) { uint8_t v = drGet(pi, curLane, s); v = (v == 0) ? 2 : (v == 2 ? 3 : (v == 3 ? 1 : 0)); drSet(pi, curLane, s, v); if (v) pushEv(2, S.inst[0], curLane, v, 1); }
        if (P & KB) drSet(pi, curLane, s, 0);
        if (P & KX) pushEv(2, S.inst[0], curLane, 2, 1);
      } else if (selTrack == 1) {
        uint8_t& c = S.bs[pi][s];
        if (P & (KU | KD)) { penC = iclamp(penC + ((P & KU) ? 1 : -1), 1, 6); audTrkNote(1, bassNote(S.chord[0], penC)); if (c > 0 && c < 128) c = penC; }
        if (P & KA) { if (c == penC) c = 0; else { c = penC; audTrkNote(1, bassNote(S.chord[0], penC)); } }
        if (P & KX) c = (c == 128) ? 0 : 128; if (P & KB) c = 0;
      } else if (selTrack == 2) {
        uint8_t& c = S.cr[pi][s];
        if (P & KA) { c = (c == 0) ? 1 : (c == 1 ? 128 : 0); if (c == 1) audChord(S.chord[0]); }
        if (P & KX) c = (c == 128) ? 0 : 128; if (P & KB) c = 0;
      } else {
        uint8_t& c = S.ld[pi][s];
        if (P & (KU | KD)) { int d = noteToDeg(penN, S.key + 60, S.scale) + ((P & KU) ? 1 : -1); penN = iclamp(scaleNote(S.key + 60, S.scale, d), 12, 108); audTrkNote(3, penN); if (c > 0 && c < 128) c = penN; }
        if (P & KA) { if (c == penN) c = 0; else { c = penN; audTrkNote(3, penN); } }
        if (P & KX) c = (c == 128) ? 0 : 128; if (P & KB) c = 0;
      }
    } break;
    case 2: {                                                                       // ARR: コード進行と並び
      if (cpOn) { selTap = false; progUpdate(P); break; }                           // コード進行の選択画面: U/D=進行 ZL/ZR=カテゴリ X=スケール Y=小節数 A=確定 B=取消
      bool zlh = held16 & KZL;
      if (selTap) { selTap = false;                                                 // SELECT短押し: 選択中のトラック/パターンのEDITへ飛ぶ
        if (arRow >= 1) { uint8_t t = arRow - 1; selTrack = t; edPat[t] = selIdx(t, arCur); selOn = false; edMenu = 0; gbPage = 1; allOff(); char jb[24]; snprintf(jb, 24, "EDIT T%d PAT %c", t + 1, 'A' + edPat[t]); say(jb); }
        else progOpen();                                                               // コード行のSELECT短押し: コード進行プリセットの選択画面
      }
      if (zlh) {                                                                    // ZLを押しながら: この小節のこのトラック(BASS/CHORD/LEAD)を移調 U/D=±1半音 L/R=±12(1オクターブ)
        if (P & KA) { zlUsed = true; figRefit(); }                                  // ZL+A: LEADフィギュアを今のコードに合わせ直す(REFIT)
        int d = (P & KU) ? 1 : ((P & KD) ? -1 : ((P & KR) ? 12 : ((P & KL) ? -12 : 0)));
        if (d) { zlUsed = true;
          if (arRow >= 2) { int tr = iclamp(selTr(arRow - 1, arCur) + d, -12, 12); selSetTr(arRow - 1, arCur, tr);
            if (arRow == 2) audTrkNote(1, iclamp(bassNote(S.chord[arCur], 1) + tr, 1, 127)); else if (arRow == 4) audTrkNote(3, iclamp(S.key + 64 + tr, 1, 127)); }
          else say("NO TRANSPOSE"); }
      } else {
      if (P & KL) arCur = (arCur + S.bars - 1) % S.bars; if (P & KR) arCur = (arCur + 1) % S.bars;
      if (P & KU) arRow = (arRow + 4) % 5; if (P & KD) arRow = (arRow + 1) % 5; }
      if (arRow == 0 && !zlh) {
        int rt = S.chord[arCur] & 15, q = (S.chord[arCur] >> 4) & 7, o = S.chord[arCur];
        if (P & KX) rt = (rt + 1) % 12; if (P & KY) rt = (rt + 11) % 12; if (P & KA) q = (q + 1) & 7; if (P & KB) q = (q + 7) & 7;
        S.chord[arCur] = (q << 4) | rt; if (S.chord[arCur] != o) audChord(S.chord[arCur]);
      } else if (!zlh) { int t = arRow - 1, np = (t == 3) ? 8 : 4; if (P & (KA | KX)) selSetIdx(t, arCur, (selIdx(t, arCur) + 1) % np); if (P & (KB | KY)) selSetIdx(t, arCur, (selIdx(t, arCur) + np - 1) % np); }
      if ((P & KZR) && arCur > 0) { S.chord[arCur] = S.chord[arCur - 1]; for (int t = 0; t < 4; t++) S.sel[t][arCur] = S.sel[t][arCur - 1]; say("BAR COPIED"); }
    } break;
    case 3:
      if (P & KU) soundSel = (soundSel + 8) % 9; if (P & KD) soundSel = (soundSel + 1) % 9;
      if (soundSel == 6) { if (dlt) styleSel = styleStep(styleSel, dlt); if (P & KZR) styleSel = genreStep(styleSel, 1); if (P & KZL) styleSel = genreStep(styleSel, -1); if (P & KA) { applyStyle(styleSel); say("STYLE SET!"); } }
      else if (soundSel == 7) { if (dlt) { sBank = (sBank + NBANK + dlt) % NBANK; previewSlot(); } }
      else if (soundSel == 8) { if (dlt) { sKey = (sKey + NSMP + dlt) % NSMP; previewSlot(); } if (P & KA) previewSlot(); }
      else {
        { bool kit = (soundSel == 0 || soundSel == 4); int cur = S.inst[soundSel], nx = cur;                  // L/R=表示順に1つ ZL/ZR=カテゴリ単位(BASS/KEYS/PAD/SYNTH/PLUCK/WIND, キットも同様)
          if (dlt) nx = kit ? kitStep(cur, dlt) : instStep(cur, dlt);
          if (P & KZR) nx = kit ? kitJump(cur, 1) : instJump(cur, 1); if (P & KZL) nx = kit ? kitJump(cur, -1) : instJump(cur, -1);
          if (nx != cur) { S.inst[soundSel] = nx; previewSlot(); } }
        if (P & KA) { if (soundSel == 2) { S.tmode[1] = (S.tmode[1] + 1) % 3; previewSlot(); } else if (soundSel == 1 || soundSel == 3) previewSlot(); }   // A: 演奏モード(MONO/CHORD/ARP)はCHRDだけ。BASS/LEADはエンジンに演奏モードが無いので、Aは試聴だけ
      }
      break;
    case 4:
      if (P & KU) mixSel = (mixSel + 14) % 15; if (P & KD) mixSel = (mixSel + 1) % 15;
      if (mixSel < 4) { if (P & KA) gMute ^= 1 << mixSel; if (P & KX) gSolo ^= 1 << mixSel; }
      if (mixSel == 6 && (P & KA)) tapTempo(now);                                   // TEMPO行で A = タップテンポ
      if (mixSel == 12 && (P & KA)) { gClick ^= 1; say(gClick ? "CLICK ON" : "CLICK OFF"); }
      if ((P & KY) && mixSel < 5) say("Y+L/R:PAN");                                 // トラック行で Y を押すと操作を案内
      if (dlt && (held16 & KY) && mixSel < 5) { int np = iclamp(S.pan[mixSel] + dlt, -2, 2); S.pan[mixSel] = (int8_t)np; char pb[16]; snprintf(pb, 16, "%s PAN %s", MIXN[mixSel], PANN[np + 2]); say(pb); }   // Y+L/R: そのトラックのパン(L2 L1 C R1 R2)。音量は変えない
      else if (dlt) switch (mixSel) {
        case 5: volStep(dlt); break;                                                // MSTR = 出力ボリューム(0..16)
        case 6: S.bpm = iclamp(S.bpm + dlt, 50, 200); break;
        case 7: S.swing = iclamp(S.swing + dlt, 0, 3); break;
        case 8: transpose(dlt); break;
        case 9: S.scale = (S.scale + NSC + dlt) % NSC; break;
        case 10: { int nb = iclamp(S.bars + dlt, 1, 16); for (int b = S.bars; b < nb; b++) { S.chord[b] = S.chord[b - 1]; for (int t = 0; t < 4; t++) S.sel[t][b] = S.sel[t][b - 1]; } S.bars = nb; if (arCur >= nb) arCur = nb - 1; } break;
        case 11: padScale = (padScale + NSC + dlt) % NSC; break;
        case 12: gClick = dlt > 0; break;                                           // CLICK: メトロノームを再生中ずっと鳴らす
        case 13: loopStepA(dlt); break;
        case 14: loopStepB(dlt); break;
        default: S.vol[mixSel] = iclamp(S.vol[mixSel] + dlt, 0, 8);
      }
      break;
    case 5:
      if (P & KU) fxSel = (fxSel + 6) % 7; if (P & KD) fxSel = (fxSel + 1) % 7;
      if (dlt) { if (fxSel == 6) S.wide = (uint8_t)iclamp(S.wide + dlt, 0, FXMAX[6]); else S.fx[fxSel] = iclamp(S.fx[fxSel] + dlt, 0, FXMAX[fxSel]); }
      break;
    case 6: {                                                                       // SONG: 一覧 / START=試聴 / L/R=再生モード / ZL・ZR=繰り返し
      int oldSel = songSel;
      if (P & KU) songSel = (songSel + NSONG - 1) % NSONG; if (P & KD) songSel = (songSel + 1) % NSONG;
      if (spOn && songSel != oldSel && !spPlayIdx(songSel)) spStop();                // 試聴中に選択を動かすと、その曲に切り替わる(鳴らせない曲なら試聴をやめる)
      if (dlt) { plMode = (plMode + 7 + dlt) % 7; if (spOn) { spPlaylist = false; spReady = false; delay(1); spBuildOrder(spCur); spPrepare(); } say(PLMN[plMode]); }
      if (P & (KZL | KZR)) { plRep = (plRep + ((P & KZR) ? 1 : 2)) % 3; if (spOn) { spPlaylist = false; spReady = false; delay(1); spPrepare(); } char rb[16]; snprintf(rb, 16, "REPEAT x%d", PLREP[plRep]); say(rb); }
      if ((P & KB) && spOn) { spStop(); say("STOPPED"); }
      if (P & KA) { if (spOn) spStop(); if (songSel < NDEMO) { loadDemo(songSel); say("LOADED"); } else if (songSel == NDEMO) { newEmpty(); say("NEW SONG"); }
                    else say(loadSlot(songSel - NDEMO - 1) ? "LOADED" : "EMPTY SLOT"); }
      if ((P & KX) && songSel > NDEMO) { if (spOn) spStop(); S.magic = 0xA6; saveSlot(songSel - NDEMO - 1); S.magic = 0xA5; say("SAVED!"); }
    } break;
    case 7: {                                                                       // SMPL: サンプル割り当て
      if (P & KU) smpSel = (smpSel + 10) % 11; if (P & KD) smpSel = (smpSel + 1) % 11;
      uint8_t& v = *smpSlot(smpSel); int d = dlt ? dlt : ((P & KZR) ? 8 : ((P & KZL) ? -8 : 0));
      if (d) { int m = NSMP + 1; v = (uint8_t)((((int)v + d) % m + m) % m); smpAudition(smpSel); }
      else if (P & KA) smpAudition(smpSel);
      if (P & (KB | KX)) { v = 0; say("CLEARED"); }
    } break;
    case 8:                                                                         // ARP: アルペジエーター設定
      if (P & KU) arpSel = (arpSel + 5) % 6; if (P & KD) arpSel = (arpSel + 1) % 6;
      if (dlt || (P & KA)) {
        int d = dlt ? dlt : 1;
        switch (arpSel) {
          case 0: arpSet(!arpOn); break;
          case 1: arpMode = (arpMode + 5 + d) % 5; pushEv(8, 0, 255, 0, 0); break;
          case 2: arpRate = iclamp(arpRate + dlt, 0, 7); break;
          case 3: arpOct = iclamp(arpOct + dlt, 1, 4); break;
          case 4: arpGate = iclamp(arpGate + dlt, 0, 4); break;
          case 5: arpLatch = !arpLatch; pushEv(8, 0, 255, 0, 0); break;
        }
      }
      if (P & KB) { arpOn = 0; pushEv(8, 0, 255, 0, 0); say("ARP OFF"); }
      break;
    case 9:                                                                         // VOICE: 歌声の設定 / 歌詞エディタ
      if (lyEdit) lyrEditUpdate(P); else voiceUpdate(P, dlt);
      break;
  }
}

// ---- 描画 (行間を空けた 9px ピッチ。選択行は反転) ----
void lrow(Adafruit_SSD1306& d, int i, const char* s, bool sel) { int y = 18 + i * 9; if (sel) { d.fillRect(0, y - 1, 128, 9, 1); txt(d, 3, y, 1, s, 0); } else txt(d, 3, y, 1, s, 1); }
void drawFooter(uint32_t now) {
  pr(d2, 0, 57, 1, PGN[gbPage]); int x = 34; char b[12];
  if (gPlay) d2.fillTriangle(x, 57, x, 63, x + 5, 60, 1); else d2.fillRect(x, 58, 5, 5, 1);
  snprintf(b, 12, "%d", S.bpm); pr(d2, x + 9, 57, 1, b);
  if (gPlay) { snprintf(b, 12, "%d:%02d", gPos / 16 + 1, gPos % 16 + 1); pr(d2, 66, 57, 1, b); }
  if (rec && (now & 256)) d2.fillCircle(92, 60, 2, 1);
  for (int i = 0; i < 10; i++) { int dx = 98 + i * 3; if (i == gbPage) d2.fillRect(dx, 58, 3, 4, 1); else d2.drawPixel(dx + 1, 60, 1); }
}
void drawPlay(uint32_t now) {
  static const uint8_t PX[8] = {0,19,38,19,70,89,108,89}, PY[8] = {32,19,32,45,32,19,32,45};
  bool fxl = held16 & KZL, zr = held16 & KZR; char lb[8];
  for (int p = 0; p < 8; p++) {
    bool dn = held16 & PADBIT[p];
    if (zr) { snprintf(lb, 8, "%c%d", p < 4 ? 'M' : 'S', (p & 3) + 1); dn = (p < 4) ? ((gMute >> (p & 3)) & 1) : ((gSolo >> (p & 3)) & 1); }
    else if (fxl) strcpy(lb, FXL[p]); else if (padMode == 3) snprintf(lb, 8, "S%d", sBank * 8 + p + 1); else if (padIsDrum(p)) strcpy(lb, LS[padLane[p]]); else noteName(padNote(p), lb);
    if (dn) d1.fillRect(PX[p], PY[p], 19, 12, 1); else d1.drawRect(PX[p], PY[p], 19, 12, 1);
    txt(d1, PX[p] + (19 - 6 * (int)strlen(lb)) / 2, PY[p] + 2, 1, lb, dn ? 0 : 1);
  }
  static const char* const PM[5] = {"DRUMS", "KEYS", "SPLIT", "SAMPLES", "SMP KEYS"}; char b[24];
  snprintf(b, 24, "%s  OCT%+d", PM[padMode], octS); pr(d2, 0, 18, 1, b);
  if (arpOn) { d2.fillRect(103, 17, 20, 9, 1); txt(d2, 105, 18, 1, "ARP", 0); }                // ARP ON表示
  pr(d2, 0, 27, 1, padMode == 3 ? "BANK ONE-SHOTS" : (padMode == 4 ? SMPNAME[sKey] : (padMode == 0 ? KNAME[S.inst[4]] : INST[S.inst[5]].name)));
  snprintf(b, 24, "%s %s", NOTEN[S.key], SCNAME[padScale]); pr(d2, 0, 36, 1, b);
  if (rec) { snprintf(b, 24, "REC>T%d %d:%02d", recTrack + 2, gPos / 16 + 1, gPos % 16 + 1); pr(d2, 0, 45, 1, b); }
  else if (millis() < msgUntil) pr(d2, 0, 45, 1, msg);
  else { int k = (now / 2200) % 5; pr(d2, 0, 45, 1, k == 0 ? "ZL+PAD:FX ZR:OCT" : (k == 1 ? "ZR+PAD:MUTE/SOLO" : (k == 2 ? "ZL TAP:PAD SCALE" : (k == 3 ? "ZL+SELECT:ARP" : "ZL+-/+:VOL ZR+-/+:TRK")))); }
}
void drawEdit(uint32_t now) {
  const int x0 = 16; uint8_t pi = edPat[selTrack]; char b[24];
  bool here = (gPlay && (selIdx(selTrack, gPos >> 4) == pi)) || (gAud && audTrk == selTrack && audPat == pi);
  if (selTrack == 0) {
    for (int l = 0; l < 8; l++) for (int s = 0; s < 16; s++) { int v = drGet(pi, l, s), x = x0 + s * 7, y = 19 + l * 4;
      if (v == 0) d1.drawPixel(x + 2, y + 1, 1); else if (v == 1) d1.fillRect(x + 2, y + 1, 2, 1, 1); else if (v == 2) d1.fillRect(x + 1, y, 4, 3, 1); else d1.fillRect(x, y, 6, 3, 1); }
    d1.drawRect(x0 + curStep * 7 - 1, 19 + curLane * 4 - 1, 8, 5, 1); pr(d1, 0, 19 + curLane * 4 - 2, 1, LS[curLane]);
  } else if (selTrack == 1) {
    for (int s = 0; s < 16; s++) { int c = S.bs[pi][s], x = x0 + s * 7; if (c == 0) { d1.drawPixel(x + 2, 54, 1); continue; }
      if (c == 128) { int k = s; while (k > 0 && S.bs[pi][k] == 128) k--; c = S.bs[pi][k]; if (c > 6) continue; int y = 19 + (6 - c) * 6; d1.fillRect(x, y + 1, 7, 2, 1); continue; }
      d1.fillRect(x, 19 + (6 - c) * 6, 6, 4, 1); }
    d1.drawRect(x0 + curStep * 7 - 1, 19 + (6 - penC) * 6 - 1, 8, 6, 1); int c = S.bs[pi][curStep]; pr(d1, 3, 26, 1, BCN[(c > 0 && c < 7) ? c : penC]);
  } else if (selTrack == 2) {
    for (int s = 0; s < 16; s++) { int c = S.cr[pi][s], x = x0 + s * 7; if (c == 0) d1.drawPixel(x + 2, 54, 1); else if (c == 1) d1.fillRect(x, 26, 6, 18, 1); else d1.fillRect(x, 32, 7, 6, 1); }
    d1.drawRect(x0 + curStep * 7 - 1, 24, 8, 22, 1); pr(d1, 3, 30, 1, "x");
  } else {
    int cn = S.ld[pi][curStep], focus = (cn > 0 && cn < 128) ? cn : penN, base = iclamp(((focus - 6) / 6) * 6, 0, 100);
    for (int s = 0; s < 16; s++) { int n = S.ld[pi][s], x = x0 + s * 7; if (n == 0) { d1.drawPixel(x + 2, 54, 1); continue; }
      if (n == 128) n = prevLead(pi, s); if (!n) continue; int row = iclamp(n - base, 0, 17), y = 19 + (17 - row) * 2;
      if (S.ld[pi][s] == 128) d1.fillRect(x, y, 7, 1, 1); else d1.fillRect(x, y, 6, 2, 1); }
    d1.drawRect(x0 + curStep * 7 - 1, 19 + (17 - iclamp(penN - base, 0, 17)) * 2 - 1, 8, 4, 1);
    int ln = (cn > 0 && cn < 128) ? cn : ((cn == 128) ? prevLead(pi, curStep) : penN);                       // 左端の余白: 音程
    snprintf(b, 24, "%s", NOTEN[ln % 12]); pr(d1, 0, 22, 1, b); snprintf(b, 24, "%d", ln / 12 - 1); pr(d1, 0, 32, 1, b); if (!(cn > 0 && cn < 128)) pr(d1, 0, 42, 1, "p");
  }
  if (selOn) { int xa = x0 + selLo * 7, xb = x0 + selHi * 7 + 5; d1.drawFastHLine(xa, 56, xb - xa + 1, 1); d1.drawFastVLine(xa, 55, 3, 1); d1.drawFastVLine(xb, 55, 3, 1); }   // 選択範囲
  if (here) d1.fillRect(x0 + (gPos & 15) * 7, 58, 6, 2, 1);
  for (int s = 0; s < 16; s += 4) d1.drawPixel(x0 + s * 7 + 2, 62, 1);
  if (edPre) { drawPreset(now); return; }
  if (lpOn) { drawLead(now); return; }
  if (edMenu) { drawEditMenu(now); return; }
  snprintf(b, 24, "T%d %s PAT %c%s%s", selTrack + 1, TRN[selTrack], 'A' + pi, (gMute >> selTrack) & 1 ? " M" : "", gAud ? " >" : ((gSolo >> selTrack) & 1 ? " S" : "")); pr(d2, 0, 18, 1, b);
  pr(d2, 0, 27, 1, (selTrack > 0 && S.tsmp[selTrack - 1] && S.tsmp[selTrack - 1] <= NSMP) ? SMPNAME[S.tsmp[selTrack - 1] - 1] : (selTrack == 0 ? KNAME[S.inst[0]] : INST[S.inst[selTrack]].name));
  if (selTrack == 0) snprintf(b, 24, "STEP %02d  %s", curStep + 1, (S.dsmp[curLane] && S.dsmp[curLane] <= NSMP) ? SMPNAME[S.dsmp[curLane] - 1] : LN[curLane]);
  else if (selTrack == 1) snprintf(b, 24, "STEP %02d  PEN %s", curStep + 1, BCN[penC]);
  else if (selTrack == 2) snprintf(b, 24, "STEP %02d  %s", curStep + 1, TMN[S.tmode[1]]);
  else { char nn[6]; noteName(penN, nn); snprintf(b, 24, "STEP %02d  PEN %s", curStep + 1, nn); }
  pr(d2, 0, 36, 1, b);
  if (millis() < msgUntil) pr(d2, 0, 45, 1, msg);
  else if (selOn) { snprintf(b, 24, "SEL %02d-%02d  Y:TOOLS", selLo + 1, selHi + 1); pr(d2, 0, 45, 1, b); }
  else { int k = (now / 2200) % 5; pr(d2, 0, 45, 1, k == 0 ? "A:SET B:DEL X:TIE" : (k == 1 ? "ZL/ZR:PATTERN A-H" : (k == 2 ? "Y:TOOLS SEL:TRACK" : (k == 3 ? "HOLD SEL:HEAR PAT" : "HOLD Y+L/R:SELECT")))); }
}
void drawArr(uint32_t now) {
  int pg = arCur / 8, x0 = 16; char b[12]; bool pl = gPlay;
  for (int r = 0; r < 5; r++) pr(d1, 0, 19 + r * 8, 1, ARL[r]);
  for (int c = 0; c < 8; c++) {
    int bar = pg * 8 + c; if (bar >= S.bars) break; int x = x0 + c * 14;
    for (int r = 0; r < 5; r++) {
      if (r == 0) { uint8_t cb = S.chord[bar]; const char* q = CQN[(cb >> 4) & 7]; snprintf(b, 12, "%s", NOTEN[cb & 15]); if (b[1] == 0 && q[0]) { b[1] = q[0]; b[2] = 0; } }
      else { int tr = (r >= 2) ? selTr(r - 1, bar) : 0; snprintf(b, 12, "%c%s", 'A' + selIdx(r - 1, bar), tr > 0 ? "+" : (tr < 0 ? "-" : "")); }   // 移調がある小節は +/- を表示
      bool sel = (bar == arCur && r == arRow); int y = 19 + r * 8;
      if (sel) { d1.fillRect(x - 1, y - 1, 13, 9, 1); txt(d1, x, y, 1, b, 0); } else txt(d1, x, y, 1, b, 1);
    }
    if ((pl && (int)(gPos >> 4) == bar) || (gAud && bar == arCur)) d1.fillRect(x, 60, 12, 2, 1);
  }
  if (cpOn) { drawProg(now); return; }
  chName(S.chord[arCur], b); char t[24]; snprintf(t, 24, "BAR %d/%d  %s", arCur + 1, S.bars, b); pr(d2, 0, 18, 1, t);
  static const char* const RN[5] = {"CHORD", "DRUM PAT", "BASS PAT", "CHORD PAT", "LEAD PAT"}; pr(d2, 0, 27, 1, RN[arRow]);
  if (arRow == 0) pr(d2, 0, 36, 1, "X/Y:ROOT A/B:TYPE"); else { int tr = (arRow >= 2) ? selTr(arRow - 1, arCur) : 0; if (arRow >= 2) snprintf(t, 24, "PATTERN %c  TR %+d", 'A' + selIdx(arRow - 1, arCur), tr); else snprintf(t, 24, "PATTERN %c", 'A' + selIdx(arRow - 1, arCur)); pr(d2, 0, 36, 1, t); }
  if (millis() < msgUntil) pr(d2, 0, 45, 1, msg); else { int k = (now / 2200) % 8; pr(d2, 0, 45, 1, k == 7 ? "START:FROM THIS BAR" : k == 0 ? "ZR:COPY PREV BAR" : (k == 1 ? "ZL TAP:HEAR CHORD" : (k == 2 ? "ZL+UD/LR:TRANSPOSE" : (k == 3 ? "SEL:GO TO EDIT" : (k == 4 ? "HOLD SEL:HEAR PAT" : (k == 5 ? "ZL+A:REFIT FIGURE" : "CHORD ROW SEL:PROGS")))))); }
}
void drawSound() {
  char b[24]; int top = winTop(soundSel, 9, 5);
  for (int r = 0; r < 5; r++) { int i = top + r;
    if (i == 6) snprintf(b, 24, "STYLE %s", STYLE[styleSel].name);
    else if (i == 7) snprintf(b, 24, "SBANK %d/%d", sBank + 1, NBANK);
    else if (i == 8) snprintf(b, 24, "SKEY %s", SMPNAME[sKey]);
    else snprintf(b, 24, "%s %s%s", SLN[i], (i >= 1 && i <= 3 && S.tsmp[i - 1] && S.tsmp[i - 1] <= NSMP) ? "*" : "", (i >= 1 && i <= 3 && S.tsmp[i - 1] && S.tsmp[i - 1] <= NSMP) ? SMPNAME[S.tsmp[i - 1] - 1] : ((i == 0 || i == 4) ? KNAME[S.inst[i]] : INST[S.inst[i]].name));
    lrow(d1, r, b, i == soundSel);
    if (i == 2) { b[0] = "MCA"[S.tmode[1]]; b[1] = 0; txt(d1, 118, 18 + r * 9, 1, b, i == soundSel ? 0 : 1); } }
  if (soundSel == 6) { pr(d2, 0, 18, 1, STYLE[styleSel].genre);
    int pos = 0, n = genreSize(styleSel, &pos), t2 = winTop(pos, n, 2), shown = 0, k = 0;                  // ジャンル内のタイプ一覧(2行窓)
    for (int i = 0; i < NSTYLE && shown < 2; i++) { int q = STYLE_ORD[i]; if (strcmp(STYLE[q].genre, STYLE[styleSel].genre)) continue; if (k >= t2) { lrow(d2, shown + 1, STYLE[q].name, q == styleSel); shown++; } k++; }
    pr(d2, 0, 45, 1, millis() < msgUntil ? msg : (((millis() / 2200) & 1) ? "ZL/ZR:GENRE A:APPLY" : "L/R:TYPE A:APPLY")); return; }
  if (soundSel >= 7) {                                                                   // サンプル: 一覧(バンクは8個ずつ)
    int base = (soundSel == 7) ? sBank * 8 : sKey; snprintf(b, 24, soundSel == 7 ? "PADS S%d-S%d" : "PAD MODE: SMP KEYS", base + 1, imin(base + 8, NSMP)); pr(d2, 0, 18, 1, b);
    int t2 = winTop(base, NSMP, 3); for (int r = 0; r < 3; r++) { int k = t2 + r; snprintf(b, 24, "%d %s", k + 1, SMPNAME[k]); lrow(d2, r + 1, b, soundSel == 8 ? k == sKey : (k >= sBank * 8 && k < sBank * 8 + 8)); }
    return; }
  bool kit = (soundSel == 0 || soundSel == 4); int cnt = kit ? NKIT : NINST, idx = S.inst[soundSel]; if (idx >= cnt) idx = 0;
  uint8_t o[128]; ordBuild(kit ? KIT_CAT : INST_CAT, cnt, o); int pos = ordPos(o, cnt, idx);                  // 一覧はカテゴリ順
  { char hb[44]; snprintf(hb, 44, "%s: %s", kit ? KCATN[KIT_CAT[idx]] : ICATN[INST_CAT[idx]], kit ? KGEN[idx] : INST[idx].genre); hb[21] = 0; pr(d2, 0, 18, 1, hb); }
  int t2 = winTop(pos, cnt, 3);
  for (int r = 0; r < 3; r++) { int k = o[t2 + r]; lrow(d2, r + 1, kit ? KNAME[k] : INST[k].name, k == idx); }
}
void bar8x(Adafruit_SSD1306& d, int y, int v, int mx, bool inv, int x0, int w) { d.drawRect(x0, y, w, 6, inv ? 0 : 1); d.fillRect(x0 + 1, y + 1, v * (w - 2) / mx, 4, inv ? 0 : 1); }
void bar8(Adafruit_SSD1306& d, int y, int v, int mx, bool inv) { bar8x(d, y, v, mx, inv, 46, 76); }
void drawMix() {
  char b[24]; int t1 = winTop(mixSel < 6 ? mixSel : 0, 6, 5);
  for (int r = 0; r < 5; r++) { int i = t1 + r, y = 18 + r * 9; bool sel = i == mixSel; lrow(d1, r, MIXN[i], sel);
    if (i < 4) { if ((gMute >> i) & 1) txt(d1, 33, y, 1, "M", sel ? 0 : 1); if ((gSolo >> i) & 1) txt(d1, 39, y, 1, "S", sel ? 0 : 1); }
    if (i < 5 && S.pan[i]) txt(d1, 47, y, 1, PANN[iclamp(S.pan[i], -2, 2) + 2], sel ? 0 : 1);   // センター以外のときだけ L2/L1/R1/R2 を出す
    if (i == 5) bar8x(d1, y, outStep, 16, sel, 60, 62); else bar8x(d1, y, S.vol[i], 8, sel, 60, 62); }
  int t2 = winTop(mixSel >= 6 ? mixSel - 6 : 0, 9, 4);
  for (int r = 0; r < 4; r++) { int i = 6 + t2 + r;
    switch (i) { case 6: snprintf(b, 24, "TEMPO %d", S.bpm); break; case 7: snprintf(b, 24, "SWING %d", S.swing); break; case 8: snprintf(b, 24, "KEY %s (TRANSPOSE)", NOTEN[S.key]); break;
                 case 9: snprintf(b, 24, "SCALE %s", SCNAME[S.scale]); break; case 10: snprintf(b, 24, "BARS %d", S.bars); break; case 11: snprintf(b, 24, "PAD %s", SCNAME[padScale]); break;
                 case 12: snprintf(b, 24, "CLICK %s", gClick ? "ON" : "OFF"); break; case 13: snprintf(b, 24, "LOOP A %d%s", iclamp(loopA, 1, S.bars), loopOn ? "  ON" : ""); break;
                 default: snprintf(b, 24, "LOOP B %d", (loopB == 0 || loopB > S.bars) ? (int)S.bars : (int)loopB); }
    lrow(d2, r, b, i == mixSel); }
}
void drawFx() {
  int top = winTop(fxSel, 7, 5);
  for (int r = 0; r < 5; r++) { int i = top + r, y = 18 + r * 9; bool sel = i == fxSel; lrow(d1, r, FXN[i], sel);
    if (i == 4) txt(d1, 46, y, 1, DTN[S.fx[4]], sel ? 0 : 1); else if (i == 6) txt(d1, 46, y, 1, WIDEN[S.wide > 2 ? 0 : S.wide], sel ? 0 : 1); else bar8(d1, y, S.fx[i], FXMAX[i], sel); }
  pr(d2, 0, 18, 1, "LIVE FX (PLAY page)"); pr(d2, 0, 27, 1, "ZL+L:DLY U:FLT R:REV"); pr(d2, 0, 36, 1, "ZL+D:DST Y:CRS X:DUB"); pr(d2, 0, 45, 1, "ZL+A:-DRUM B:-BASS");
}
void drawSong() {
  int top = winTop(songSel, NSONG, 5); char b[24], l1[24], l2[24], l3[64]; bool kana = false;
  for (int r = 0; r < 5; r++) { int i = top + r; if (i < NDEMO) snprintf(b, 24, "%d %s", i + 1, DEMO[i].name); else if (i == NDEMO) strcpy(b, "NEW (EMPTY)"); else snprintf(b, 24, "USER SLOT %d", i - NDEMO); lrow(d1, r, b, i == songSel); }
  songInfo(songSel, l1, l2, l3, &kana);                                            // 右画面: 小節数/BPM/キー、スタイル(ジャンル)、歌詞の頭(なければコード進行)
  pr(d2, 0, 18, 1, l1); pr(d2, 0, 26, 1, l2); if (kana) jp(d2, 0, 33, l3, 1); else pr(d2, 0, 35, 1, l3);
  if (millis() < msgUntil) pr(d2, 0, 45, 1, msg);
  else if (spOn) { if (plMode == 0) snprintf(b, 24, ">%s", PLMN[0]); else snprintf(b, 24, ">%s x%d", PLMN[plMode], PLREP[plRep % 3]); pr(d2, 0, 45, 1, b); }
  else { int k = (millis() / 2200) % 4; if (k == 2) snprintf(b, 24, "MODE %s x%d", PLMN[plMode], PLREP[plRep % 3]); pr(d2, 0, 45, 1, k == 0 ? "START:HEAR A:LOAD" : (k == 1 ? "L/R:MODE ZL/ZR:REPEAT" : (k == 2 ? b : (songSel > NDEMO ? "X:SAVE B:STOP" : "B:STOP")))); }
}
void drawSmpl(uint32_t now) {
  char b[24]; int top = winTop(smpSel, 11, 5);
  for (int r = 0; r < 5; r++) { int i = top + r; uint8_t v = *smpSlot(i);
    if (v && v <= NSMP) snprintf(b, 24, "%-8s>%s", smpRowName(i), SMPNAME[v - 1]); else snprintf(b, 24, "%-8s %s", smpRowName(i), i < 8 ? "KIT" : "SYNTH");
    lrow(d1, r, b, i == smpSel); }
  uint8_t v = *smpSlot(smpSel); pr(d2, 0, 18, 1, smpSel < 8 ? "DRUM LANE SAMPLE" : "TRACK SAMPLE");
  if (v && v <= NSMP) { char nn[6]; noteName(SMPROOT[v - 1], nn);
    snprintf(b, 24, "%d/%d %s", v, NSMP, SMPNAME[v - 1]); pr(d2, 0, 27, 1, b);
    snprintf(b, 24, "ROOT %s  %.1fs", nn, SMPLEN[v - 1] / (float)SMPRATE[v - 1]); pr(d2, 0, 36, 1, b); }
  else { pr(d2, 0, 27, 1, smpSel < 8 ? "BUILT-IN DRUM KIT" : "BUILT-IN SYNTH"); pr(d2, 0, 36, 1, smpSel < 8 ? KNAME[S.inst[0]] : INST[S.inst[smpSel - 7]].name); }
  pr(d2, 0, 45, 1, millis() < msgUntil ? msg : ((now / 2200) & 1 ? "ZL/ZR:+-8 SAMPLES" : "L/R:PICK A:HEAR B:CLR"));
}
void drawArp(uint32_t now) {
  char b[24]; int top = winTop(arpSel, 6, 5);
  for (int r = 0; r < 5; r++) { int i = top + r;
    switch (i) {
      case 0: snprintf(b, 24, "ARP     %s", arpOn ? "ON" : "OFF"); break;
      case 1: snprintf(b, 24, "MODE    %s", ARMN[arpMode % 5]); break;
      case 2: snprintf(b, 24, "RATE    %s", ARRN[arpRate & 7]); break;
      case 3: snprintf(b, 24, "OCTAVES %d", arpOct); break;
      case 4: snprintf(b, 24, "GATE    %d%%", ARG[arpGate > 4 ? 4 : arpGate]); break;
      default: snprintf(b, 24, "LATCH   %s", arpLatch ? "ON" : "OFF"); }
    lrow(d1, r, b, i == arpSel); }
  pr(d2, 0, 18, 1, arpOn ? "ARPEGGIATOR  ON" : "ARPEGGIATOR  OFF");
  snprintf(b, 24, "%s %s x%dOCT", ARMN[arpMode % 5], ARRN[arpRate & 7], arpOct); pr(d2, 0, 27, 1, b);
  snprintf(b, 24, "GATE %d%% %s", ARG[arpGate > 4 ? 4 : arpGate], arpLatch ? "LATCH" : ""); pr(d2, 0, 36, 1, b);
  pr(d2, 0, 45, 1, millis() < msgUntil ? msg : ((now / 2200) & 1 ? "PLAY:ZL+SELECT=ON/OFF" : "L/R:CHANGE B:ARP OFF"));
}
void gbUpdate() { gbUpdateInner(); audFollow(); }                                   // 入力処理の直後にも試聴を追従させる(パターン/トラック変更をすぐ反映)
void gbDraw() {
  if (rMode) { drawRender(); return; }
  uint32_t now = millis(); cls(); drawBand(now);
  switch (gbPage) { case 0: drawPlay(now); break; case 1: drawEdit(now); break; case 2: drawArr(now); break; case 3: drawSound(); break; case 4: drawMix(); break; case 5: drawFx(); break; case 6: drawSong(); break; case 7: drawSmpl(now); break; case 8: drawArp(now); break; default: if (lyEdit) drawLyrEdit(now); else drawVoice(now); }
  drawFooter(now); flip();
}
