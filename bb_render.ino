// ====================================================================
//  WAV書き出し (core0側)
//   core1が曲を頭から実時間で再生しつつ、同じ音をリングバッファ(rbuf)へ溜める。
//   core0はPCから "G" (チャンク要求) が来た分だけ、溜まった音を USB へ送る。
//   リングが満杯になったらcore1は生成を止めて待つ(音は欠けない)。PCが8秒以上応答しなければ中止。
//   形式: 32kHz / 16bit / モノ (パン/WIDEを使う曲だけステレオ: "W n rate 2" のあと L,R,L,R… の交互。"K n" の n は int16 の個数)。PC側のツールが .wav に包む
// ====================================================================
uint32_t rCredit = 0, rEst = 0, rLastAct = 0;

void renderStart(int loops, int tailMs) {
  if (rMode) { Serial.println("ERR busy"); return; }
  if (cur != GB_IDX) { Serial.println("ERR open GROOVE BOX first"); return; }
  loops = iclamp(loops, 1, 16); tailMs = iclamp(tailMs, 0, 8000);
  allOff(); rec = false; gMetro = 0; gPlay = false; seqCmd = 2; pushEv(4, 0, 0, 0, 0); delay(3);
  uint32_t bs = SR * 15UL / (S.bpm < 40 ? 40 : S.bpm), sw = SWP[S.swing & 3], one = 0;                  // 曲1周のサンプル数(スイング込み)
  for (int p = 0; p < S.bars * 16; p++) one += (p & 1) ? bs * (100 - sw) / 100 : bs * (100 + sw) / 100;
  rLoops = loops; rTailN = (uint32_t)tailMs * SR / 1000; rEst = one * loops + rTailN; rCredit = 0; rLastAct = millis();
  rCh = songStereo(S) ? 2 : 1;                                                                        // パン/WIDEを使う曲だけステレオ(L,Rの交互)で送る。使わない曲は今までどおりモノ
  if (rCh == 2) Serial.printf("W %lu %d 2\n", (unsigned long)rEst, SR); else Serial.printf("W %lu %d\n", (unsigned long)rEst, SR);   // "W <サンプル数(フレーム)> <rate> [2]"
  Serial.flush();
  rMode = 1;
}
void renderCredit() { if (rMode) { rCredit++; rLastAct = millis(); } }
void renderAbort(const char* why) {
  if (!rMode) return;
  rMode = 0; rCredit = 0; gPlay = false; seqCmd = 2; pushEv(4, 0, 0, 0, 0);
  if (why) Serial.println(why);
}
void renderPoll() {
  if (rMode < 2) return;
  while (rCredit > 0) {
    uint32_t avail = rHead - rTail; bool fin = (rMode == 3);
    if (avail < RCH && !fin) break;                                                   // まだ1チャンク溜まっていない
    uint32_t n = avail < RCH ? avail : RCH, idx = rTail & (RBUF - 1), a = RBUF - idx; if (a > n) a = n;
    Serial.printf("K %lu\n", (unsigned long)n);
    size_t w = 0; if (n) { w = Serial.write((const uint8_t*)&rbuf[idx], a * 2); if (n > a) w += Serial.write((const uint8_t*)rbuf, (n - a) * 2); }
    if (w != n * 2) { renderAbort("ERR usb"); return; }                               // USBが詰まった/切断された
    rTail = rTail + n; rCredit--; rLastAct = millis();
    if (n == 0) { rMode = 0; gPlay = false; return; }                                 // "K 0" = 終了を通知した
  }
  if (millis() - rLastAct > 8000) renderAbort("ERR timeout");
}
void renderUi() {                                                                     // レンダー中の本体操作: B / SELECT / START で中止
  uint16_t P = pAcc | rAcc; pAcc = rAcc = 0;
  if (P & (KB | KSE | KS)) renderAbort("CANCEL");
}
void drawRender() {
  uint32_t now = millis(); char b[24]; cls(); drawBand(now);
  uint32_t est = rEst ? rEst : 1, dn = rDone > est ? est : rDone; int w = (int)((uint64_t)dn * 120 / est);
  pr(d1, 0, 18, 1, "EXPORT WAV (USB)"); pr(d1, 0, 28, 1, rMode == 1 ? "STARTING..." : (rMode == 3 ? "SENDING..." : "RECORDING..."));
  d1.drawRect(3, 42, 122, 9, 1); d1.fillRect(4, 43, w, 7, 1);
  snprintf(b, 24, "%.1f / %.1f SEC", dn / (float)SR, est / (float)SR); pr(d2, 0, 18, 1, b);
  snprintf(b, 24, "%d LOOP + TAIL", (int)rLoops); pr(d2, 0, 27, 1, b);
  pr(d2, 0, 36, 1, "KEEP USB CONNECTED"); pr(d2, 0, 45, 1, "B:CANCEL");
  flip();
}
