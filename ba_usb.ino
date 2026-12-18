// ====================================================================
//  USB(シリアル)通信: ブラウザツール tools/groovebox_tool.html から使う  (115200bps, Web Serial)
//   V\n        -> "GBX 6\n"                         バージョン確認
//   D\n        -> "D <len>\n" + EEPROM全体(4096B)    全曲バックアップ (8枠 x 496B + サンプル割り当て領域128B)
//   R <len>\n + データ -> EEPROMへ書き込み "OK\n"   復元 (len=4096 / 旧形式の3968 どちらも可)
//   C\n        -> "C <len>\n" + 現在の曲(Song構造体)  MIDI書き出し/曲単体の保存用
//   L <len>\n + データ -> 現在の曲に読み込み "OK\n"  曲単体の復元 (旧形式の493/494Bも可)
//   --- WAV書き出し (GROOVE BOXを開いて曲を読み込んだ状態で) ---
//   W <周回数> <余韻ms>\n -> "W <推定サンプル数> <サンプルレート>\n"  曲の頭から実時間でレンダー開始
//   G\n        -> 次の1チャンクを要求 (何個か先に送っておく = 送信ウィンドウ)
//                 機器は "K <n>\n" + n個のint16(LE,モノ) を返す。 "K 0\n" が終了の合図
//   X\n        -> 中止 ("CANCEL\n" が返る)
//   --- MIDIコントローラー入力 (PC経由。GROOVE BOXを開いている時のみ有効。応答なし) ---
//   M <status> <data1> <data2>\n -> MIDIメッセージ1つ(10進)。ノートオン/オフ、CC120/123(全ノートオフ)。ch10=ドラム(GM配置)、他=鍵盤
//   --- 遠隔操作 (GBX 6。Q / QP / T / P。詳細は be_remote.ino の先頭) ---
//   エラー時は "ERR ...\n" が返る
// ====================================================================
#define EEPROM_ALL 4096                                                               // EEPROM全体(曲枠 + 歌詞 + サンプル割り当て + レイアウト識別子)
static uint8_t ubuf[EEPROM_ALL]; uint16_t uNeed = 0, uGot = 0; char uCmd = 0, uLine[40]; uint8_t uLen = 0;
void renderStart(int loops, int tailMs); void renderCredit(); 

void usbDone() {
  if (spOn) spStop();                                                               // SONGページの試聴中は、編集中の曲に戻してから(試聴中の曲を保存/送信しない)
  if (uCmd == 'R') {
    if (uNeed != LEGACY_SLOTS * SLOTSZ && uNeed != EEPROM_ALL) { Serial.println("ERR size"); return; }       // 4096=全体(v2以降) / 3968=v1の8曲分
    for (int i = 0; i < uNeed; i++) EEPROM.write(i, ubuf[i]);
    if (uNeed == LEGACY_SLOTS * SLOTSZ) for (int i = EXTBASE; i < EEPROM_ALL; i++) EEPROM.write(i, 0xFF);   // 旧形式: サンプル割り当てはクリア
    EEPROM.commit(); eepromFix(); Serial.println("OK");                                 // 旧8曲形式のバックアップなら、曲6,7は破棄され歌詞領域は初期化される
  } else if (uCmd == 'L') {
    static Song t; if (uNeed != sizeof(Song) && uNeed != SONG_V27 && uNeed != SONG_V3 && uNeed != SONG_V1 && uNeed != SONG_V1 + 1) { Serial.println("ERR size"); return; }
    memset(&t, 0, sizeof t); memcpy(&t, ubuf, uNeed > SONG_V1 + 1 ? uNeed : SONG_V1);                  // 旧形式(493/494Bは割り当て無し、504Bは歌声なし、658B(v27まで)はパンなし)は足りない部分が0
    if (uNeed < sizeof(Song)) memset((uint8_t*)&t + offsetof(Song, pan), 0, sizeof(Song) - offsetof(Song, pan));   // 658Bの末尾1バイトは構造体の詰め物(中身は不定) → パンはセンターにする
    if ((t.magic != 0xA5 && t.magic != 0xA6) || t.bars < 1 || t.bars > 16 || t.scale >= NSC) { Serial.println("ERR data"); return; }
    fixSmp(t); fixVoc(t); fixPan(t); renderAbort("CANCEL");
    uint8_t mv = S.vol[5]; gPlay = false; seqCmd = 2; delay(2); memcpy(&S, &t, sizeof(Song)); S.magic = 0xA5; S.vol[5] = mv; resetCursor(); Serial.println("OK");
  }
}
void usbLine() {
  if (spOn && uLine[0] != 'Q') spStop();                                             // Q(状態の問い合わせ)だけは SONG の試聴を止めない
  char c = uLine[0];
  if (c == 'V') Serial.println("GBX 6");
  else if (c == 'D') { int n = EEPROM_ALL; for (int i = 0; i < n; i++) ubuf[i] = EEPROM.read(i); Serial.printf("D %d\n", n); Serial.write(ubuf, n); }
  else if (c == 'C') { Serial.printf("C %d\n", (int)sizeof(Song)); Serial.write((const uint8_t*)&S, sizeof(Song)); }
  else if (c == 'R' || c == 'L') { int n = atoi(uLine + 2); if (n <= 0 || n > (int)sizeof ubuf) { Serial.println("ERR len"); return; } uNeed = n; uGot = 0; uCmd = c; }
  else if (c == 'W') { int lp = 1, tl = 2000; sscanf(uLine + 1, "%d %d", &lp, &tl); renderStart(lp, tl); }
  else if (c == 'G') renderCredit();
  else if (c == 'M') { int s = 0, a = 0, b = 0; if (sscanf(uLine + 1, "%d %d %d", &s, &a, &b) == 3) midiIn(s, a, b); }
  else if (c == 'X') renderAbort("CANCEL");
  else if (c == 'Q') { if (uLine[1] == 'P') remQP(); else if (uLine[1] == 'S') remQS(); else remQ(); }                  // 遠隔操作(GBX 6): be_remote.ino
  else if (c == 'T') remT();
  else if (c == 'P') remP();
}
void usbPoll() {
  while (Serial.available()) {
    int c = Serial.read();
    if (uCmd) { ubuf[uGot++] = c; if (uGot >= uNeed) { usbDone(); uCmd = 0; } continue; }
    if (c == '\n' || c == '\r') { if (uLen) { uLine[uLen] = 0; usbLine(); uLen = 0; } } else if (uLen < 38) uLine[uLen++] = c;
  }
}
