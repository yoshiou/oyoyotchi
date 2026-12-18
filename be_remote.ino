// ====================================================================
//  遠隔操作 (GBX 6): ブラウザツールの「演奏」タブの操作パネルと、本体と同じ動きのパッド  (v32 段階B-1)
//   Q\n                 -> "Q gb=1 rm=0 pg= pl= rec= rt= ci= pm= sc= oc= arp= mu= so= fx= bpm= ov= ps= pn= ky= sp= v=a,b,c,d,e in=a,b,c,d,e,f sb= sk= pan=a,b,c,d,e wide= fxv=a,b,c,d,e,f kb= swg= ss= cl= la= lb= tm=\n"
//                          GROOVE BOXを開いていなければ "Q gb=0"、WAV書き出し中は "Q gb=1 rm=1"
//   QP\n                -> "QP n0,n1,..,n7"  本体の8パッドの名前(空白は _ )。DRUMS=レーン名 / KEYS・SPLITの鍵=音名 / SAMPLES=サンプル名
//   QS\n                -> "QS n0,n1,.."  本体に入っている全サンプルの名前(NSMP個。空白は _ )。GROOVE BOX を開いていなくても答える。ブラウザツールは、サンプルの数と名前をここから知る(samples.h を作り直しても、ツールを変えなくてよい)
//   T <項目> <値..>\n   -> "OK" / "ERR key"(項目が不明) / "ERR arg"(値が範囲外・個数が違う) / "ERR busy"(書き出し中)
//                          / "ERR open GROOVE BOX first" / "ERR song page"(play を SONG ページで)
//        play 0|1   rec 0|1   rt 0..2   pm 0..4   sc 0..NSC-1   oc -1..1   arp 0|1   mu 0..15   so 0..15
//        fx 0..255(ライブFX。パッドのビット。押している間だけ)   bpm 50..200   ov 0..16(出力ボリューム)
//        vol <トラック0..4> <0..8>   inst <枠0..5> <番号>(枠0と4=キット、他=音色)   sb <バンク>   sk <サンプル>
//        pan <トラック0..4> <-2..2>(L2 L1 C R1 R2)   wide <0..2>(FXの広がり OFF/DLY/DLY+REV)   fxv <つまみ0..5> <値>(DIST CRSH FILT DLY D.TM REV。値の上限は FXMAX = 3,3,8,4,3,4)
//        kb 0|1   鍵盤(MIDI入力・ブラウザの鍵盤)が鳴らす音。0=PKEY 1=サンプル(SKEYのサンプルを、鍵に合わせて音程を変えて鳴らす)。パッドの種類(pm)とは別。保存しない
//        swing 0..3  スウィング(MIXのSWING)
//        key -1|1  キー(MIXのKEY): 半音ずつ移調する。曲全体の音符とコードが動く(本体のL/Rと同じ。UNDOできる)
//        ss 0..18  曲のスケール(MIXのSCALE。パッドのスケール sc とは別)
//        click 0|1  クリック(メトロノーム)(MIXのCLICK)
//        la n / lb n  ループの最初・最後の小節(1..曲の小節数。MIXのLOOP A/B。Bが曲の最後のときは範囲なし)。Aより前のBや、Bより後のAは本体と同じ規則で直される
//        tm 0|1|2  CHRDの演奏モード 0=MONO 1=CHORD 2=ARP(BASSとLEADに演奏モードは無い)
//        pv <枠>  いまの設定で試聴(SOUNDページで選んだときと同じ音)。枠 0..5=音色/キット(0=DRUM 1=BASS 2=CHRD 3=LEAD 4=PKIT 5=PKEY) 7=サンプルのバンク 8=サンプルの鍵
//   P <パッド0..7> <0|1>\n -> 応答なし。本体の物理パッド({KL,KU,KR,KD,KY,KX,KA,KB})と同じ(padPress/padRelease)
//  どれも本体のボタンと同じ内部関数を呼ぶ。Tは「値を全部検査 → 通ったら実行」の2段階(エラーのとき何も変えない)。
//  遠隔でつかんでいるもの(パッド・ライブFX)は、1.5秒どのコマンドも来なければ自動で離す(Qが「生きている」合図)。
// ====================================================================
#define REM_HOLD_MS 1500

void remTouch() { remLast = millis(); }
void remRelease() {                                                                 // 遠隔でつかんでいるパッドとライブFXを全部離す
  for (int p = 0; p < 8; p++) if (remPadHeld & (1 << p)) padRelease(p);
  remPadHeld = 0; uint8_t fr = fxRemote; fxRemote = 0; fxHold &= ~fr;               // 書き出し中などで gbPoll が回らなくても、ライブFXが残らないように
}
void remPoll() {                                                                    // メインループから毎回: 1.5秒どのコマンドも来ない / GROOVE BOXを出た / 書き出し中 なら離す
  if (!remPadHeld && !fxRemote) return;
  if (cur != GB_IDX || rMode || (uint32_t)(millis() - remLast) > REM_HOLD_MS) remRelease();
}

static int remParse(const char* s, int* v, int maxv) {                             // 空白区切りの整数を最大maxv個。個数を返す。整数でないもの・多すぎるときは -1
  int n = 0;
  while (*s) {
    while (*s == ' ') s++;
    if (!*s) break;
    if (n >= maxv) return -1;
    char* e; long x = strtol(s, &e, 10);
    if (e == s || (*e && *e != ' ') || x < -1000 || x > 1000) return -1;
    v[n++] = (int)x; s = e;
  }
  return n;
}

#define NRK 28
static const char* const RK[NRK] = { "play", "rec", "rt", "pm", "sc", "oc", "arp", "mu", "so", "fx", "bpm", "ov", "vol", "inst", "sb", "sk", "pv", "pan", "wide", "fxv", "kb", "swing", "key", "ss", "click", "la", "lb", "tm" };
static const uint8_t RNARG[NRK] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 1, 1, 1, 2, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1 };
static bool remOk(int k, const int* v) {                                            // 項目kの値の範囲(端を含む)
  switch (k) {
    case 0: case 1: case 6: case 20: case 24: return v[0] >= 0 && v[0] <= 1;
    case 21: return v[0] >= 0 && v[0] <= 3;
    case 22: return v[0] == -1 || v[0] == 1;
    case 23: return v[0] >= 0 && v[0] < NSC;
    case 25: case 26: return v[0] >= 1 && v[0] <= S.bars;
    case 27: return v[0] >= 0 && v[0] <= 2;
    case 2: return v[0] >= 0 && v[0] <= 2;
    case 3: return v[0] >= 0 && v[0] <= 4;
    case 4: return v[0] >= 0 && v[0] < NSC;
    case 5: return v[0] >= -1 && v[0] <= 1;
    case 7: case 8: return v[0] >= 0 && v[0] <= 15;
    case 9: return v[0] >= 0 && v[0] <= 255;
    case 10: return v[0] >= 50 && v[0] <= 200;
    case 11: return v[0] >= 0 && v[0] <= 16;
    case 12: return v[0] >= 0 && v[0] <= 4 && v[1] >= 0 && v[1] <= 8;
    case 13: return v[0] >= 0 && v[0] <= 5 && v[1] >= 0 && v[1] < ((v[0] == 0 || v[0] == 4) ? NKIT : NINST);
    case 14: return v[0] >= 0 && v[0] < NBANK;
    case 15: return v[0] >= 0 && v[0] < NSMP;
    case 16: return (v[0] >= 0 && v[0] <= 5) || v[0] == 7 || v[0] == 8;                   // 6 は STYLE(音ではない)
    case 17: return v[0] >= 0 && v[0] <= 4 && v[1] >= -2 && v[1] <= 2;
    case 18: return v[0] >= 0 && v[0] <= 2;
    case 19: return v[0] >= 0 && v[0] <= 5 && v[1] >= 0 && v[1] <= FXMAX[v[0]];             // 本体の FX ページと同じ範囲
  }
  return false;
}
static void remExec(int k, const int* v) {                                          // 検査済みの値で、本体のボタンと同じ処理をする
  char b[16];
  switch (k) {
    case 0: if (v[0]) { if (!gPlay) startPlayback(); } else if (gPlay || gAud) seqCmd = 2; break;       // START と同じ(トグルではなく指定)
    case 1: rec = v[0] != 0; gMetro = rec ? 1 : 0; if (rec && !gPlay) startPlayback(); break;            // SELECT長押しと同じ
    case 2: recTrack = (uint8_t)v[0]; say(recTrack == 0 ? "REC>T2 BASS" : (recTrack == 1 ? "REC>T3 CHRD" : "REC>T4 LEAD")); break;
    case 3: padMode = (uint8_t)v[0]; snprintf(b, 16, "R:pm %d", v[0]); say(b); break;
    case 4: padScale = (uint8_t)v[0]; say(SCNAME[padScale]); break;
    case 5: octS = (int8_t)v[0]; snprintf(b, 16, "R:oc %d", v[0]); say(b); break;
    case 6: arpSet(v[0] != 0); break;
    case 7: gMute = (uint8_t)v[0]; snprintf(b, 16, "R:mu %d", v[0]); say(b); break;
    case 8: gSolo = (uint8_t)v[0]; snprintf(b, 16, "R:so %d", v[0]); say(b); break;
    case 9: fxRemote = (uint8_t)v[0]; break;                                          // ライブFX(押している間だけ)。fxHold へは次の gbPoll が物理パッドの分と合わせて入れる
    case 10: S.bpm = (uint16_t)v[0]; snprintf(b, 16, "R:bpm %d", v[0]); say(b); break;
    case 11: outStep = (uint8_t)v[0]; volUntil = millis() + 1200; break;             // 本体の VOL 表示が出る
    case 12: S.vol[v[0]] = (uint8_t)v[1]; snprintf(b, 16, "R:vol %d %d", v[0], v[1]); say(b); break;
    case 13: S.inst[v[0]] = (uint8_t)v[1]; snprintf(b, 16, "R:inst %d %d", v[0], v[1]); say(b); break;
    case 14: sBank = (uint8_t)v[0]; snprintf(b, 16, "R:sb %d", v[0]); say(b); break;
    case 15: sKey = (uint8_t)v[0]; snprintf(b, 16, "R:sk %d", v[0]); say(b); break;
    case 16: { uint8_t o = soundSel; soundSel = (uint8_t)v[0]; previewSlot(); soundSel = o; } break;   // SOUNDページの試聴(previewSlot)をそのまま使う。選択中の行は変えない
    case 17: S.pan[v[0]] = (int8_t)v[1]; snprintf(b, 16, "R:pan %d %d", v[0], v[1]); say(b); break;          // MIXページの Y+L/R と同じ(音量は変えない)
    case 18: S.wide = (uint8_t)v[0]; snprintf(b, 16, "R:wide %d", v[0]); say(b); break;
    case 19: S.fx[v[0]] = (uint8_t)v[1]; snprintf(b, 16, "R:fx %d %d", v[0], v[1]); say(b); break;           // FXページと同じ。エンジンが定期的に S.fx を読み直す(updFx)
    case 21: S.swing = (uint8_t)v[0]; snprintf(b, 16, "SWING %d", v[0]); say(b); break;
    case 22: transpose(v[0]); snprintf(b, 16, "KEY %s", NOTEN[S.key]); say(b); break;                   // 本体のMIX KEY の L/R と同じ(UNDOの履歴は histPoll が毎フレーム積む)
    case 23: S.scale = (uint8_t)v[0]; say(SCNAME[S.scale]); break;
    case 24: gClick = (uint8_t)v[0]; say(gClick ? "CLICK ON" : "CLICK OFF"); break;
    case 25: loopStepA(v[0] - (int)loopA); snprintf(b, 16, "LOOP A %d", (int)loopA); say(b); break;        // 本体のL/Rと同じ関数。loopSync は毎フレーム呼ばれるので、再生中でもすぐ効く
    case 26: { int eb = loopB == 0 ? S.bars : imin(loopB, S.bars); loopStepB(v[0] - eb); eb = loopB == 0 ? S.bars : imin(loopB, S.bars); snprintf(b, 16, "LOOP B %d", eb); say(b); } break;
    case 27: S.tmode[1] = (uint8_t)v[0]; snprintf(b, 16, "CHRD %s", TMN[v[0]]); say(b); break;
    case 20: keySrc = (uint8_t)v[0]; say(keySrc ? "KEYS>SAMPLE" : "KEYS>PKEY"); break;                 // 鍵盤の音: 次の鍵から切り替わる(押さえたままの鍵は、離したときにその鍵を鳴らした側の音が止まる)
  }
}
void remT() {                                                                       // T <項目> <値..>
  remTouch();
  if (cur != GB_IDX) { Serial.println("ERR open GROOVE BOX first"); return; }
  if (rMode) { Serial.println("ERR busy"); return; }
  const char* s = uLine + 1; while (*s == ' ') s++;
  char key[8]; int kn = 0; while (*s && *s != ' ') { if (kn < 7) key[kn] = *s; kn++; s++; }
  if (kn == 0 || kn > 7) { Serial.println("ERR key"); return; }
  key[kn] = 0; int k = -1; for (int i = 0; i < NRK; i++) if (!strcmp(key, RK[i])) { k = i; break; }
  if (k < 0) { Serial.println("ERR key"); return; }
  int v[3] = { 0, 0, 0 }; int n = remParse(s, v, 3);
  if (n != RNARG[k] || !remOk(k, v)) { Serial.println("ERR arg"); return; }       // 個数・整数・範囲を全部検査してから実行する
  if (k == 0 && gbPage == 6) { Serial.println("ERR song page"); return; }          // SONGページの START は試聴なので、遠隔の play は使わない
  remExec(k, v); Serial.println("OK");
}
void remP() {                                                                       // P <パッド0..7> <0|1> (応答なし)
  remTouch();
  if (cur != GB_IDX || rMode) return;
  int v[3] = { 0, 0, 0 }; int n = remParse(uLine + 1, v, 3);
  if (n != 2 || v[0] < 0 || v[0] > 7 || v[1] < 0 || v[1] > 1) return;
  int p = v[0];
  if (v[1]) { if (remPadHeld & (1 << p)) padRelease(p); remPadHeld |= (uint8_t)(1 << p); padPress(p); }   // 押したままもう一度押された: 先に離して鳴りっぱなしを防ぐ
  else { remPadHeld &= (uint8_t)~(1 << p); padRelease(p); }
}
void remQ() {                                                                       // Q: 状態を1行で
  remTouch();
  if (cur != GB_IDX) { Serial.println("Q gb=0"); return; }
  if (rMode) { Serial.println("Q gb=1 rm=1"); return; }
  char b[416];
  int lbEff = loopB == 0 ? S.bars : imin(loopB, S.bars);
  snprintf(b, sizeof b, "Q gb=1 rm=0 pg=%d pl=%d rec=%d rt=%d ci=%d pm=%d sc=%d oc=%d arp=%d mu=%d so=%d fx=%d bpm=%d ov=%d ps=%d pn=%d ky=%d sp=%d v=%d,%d,%d,%d,%d in=%d,%d,%d,%d,%d,%d sb=%d sk=%d pan=%d,%d,%d,%d,%d wide=%d fxv=%d,%d,%d,%d,%d,%d kb=%d swg=%d ss=%d cl=%d la=%d lb=%d tm=%d",
           (int)gbPage, gPlay ? 1 : 0, rec ? 1 : 0, (int)recTrack, ciLeft ? 1 : 0, (int)padMode, (int)padScale, (int)octS, arpOn ? 1 : 0, (int)gMute, (int)gSolo, (int)fxHold,
           (int)S.bpm, (int)outStep, (int)gPos, (int)S.bars, (int)S.key, spOn ? 1 : 0,
           (int)S.vol[0], (int)S.vol[1], (int)S.vol[2], (int)S.vol[3], (int)S.vol[4],
           (int)S.inst[0], (int)S.inst[1], (int)S.inst[2], (int)S.inst[3], (int)S.inst[4], (int)S.inst[5], (int)sBank, (int)sKey,
           (int)S.pan[0], (int)S.pan[1], (int)S.pan[2], (int)S.pan[3], (int)S.pan[4], (int)S.wide, (int)S.fx[0], (int)S.fx[1], (int)S.fx[2], (int)S.fx[3], (int)S.fx[4], (int)S.fx[5], (int)keySrc,
           (int)S.swing, (int)S.scale, gClick ? 1 : 0, iclamp(loopA, 1, S.bars), lbEff, (int)S.tmode[1]);
  Serial.println(b);
}
void remQS() {                                                                      // QS: 全サンプルの名前(1個ずつ出力。行が長くなってもバッファに溜めない)
  Serial.printf("QS ");
  for (int i = 0; i < NSMP; i++) {
    char nm[16]; snprintf(nm, sizeof nm, "%s", SMPNAME[i]); for (char* c = nm; *c; c++) if (*c == ' ') *c = '_';
    Serial.printf("%s%s", i ? "," : "", nm);
  }
  Serial.println("");
}
void remQP() {                                                                      // QP: 本体の8パッドの名前
  remTouch();
  if (cur != GB_IDX) { Serial.println("ERR open GROOVE BOX first"); return; }
  if (rMode) { Serial.println("ERR busy"); return; }
  char b[160], nm[12]; int n = snprintf(b, sizeof b, "QP ");
  for (int p = 0; p < 8; p++) {
    if (padMode == 3) { int si = sBank * 8 + p; snprintf(nm, sizeof nm, "%s", si < NSMP ? SMPNAME[si] : "-"); }
    else if (padIsDrum(p)) snprintf(nm, sizeof nm, "%s", LS[padLane[p]]);
    else noteName(padNote(p), nm);
    for (char* c = nm; *c; c++) if (*c == ' ') *c = '_';
    n += snprintf(b + n, sizeof b - n, "%s%s", p ? "," : "", nm);
  }
  Serial.println(b);
}
