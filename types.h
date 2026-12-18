#pragma once
#include <Arduino.h>

enum { W_SIN, W_TRI, W_SAW, W_SQR, W_PUL, W_NOS, W_ORG };
enum { ST_A, ST_D, ST_S, ST_R };
enum Layout { LAY_SINGLE, LAY_FACING, LAY_SIDE };
// ボタンbit (PIN16[]の並びと一致)
enum : uint16_t { KU=1, KD=2, KL=4, KR=8, KA=16, KB=32, KX=64, KY=128, KS=256,
                  KSE=512, KMI=1024, KPL=2048, KL1=4096, KR1=8192, KZL=16384, KZR=32768 };

static inline int iclamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }                // 値を範囲に収める(エンジン/UI共通)
#define LYRMAX 136                              // 1曲の歌詞の最大長(モーラ数)
struct VCons { uint8_t dur, av, nz, nzAmp, flags, g1, g2; uint16_t g3; uint8_t asp, emph, br; };   // g3=Hz/10で最大290 / emph=声のある子音のあいだの高域強調(声の源の1次差分の量, 0=なし) / br=声のある子音のあいだの息の雑音(共鳴の形を滑らかに見せる)   // g3はHz/10で最大290(uint8_tでは255までなので16bit)   // 歌声エンジンの子音プロファイル(Arduinoの自動プロトタイプ生成のため型はここに置く)
struct KCell { const char* k; uint8_t code; };                // 歌詞入力のかな表の1マス
struct EdEv { uint8_t s, len, v; };   // EDITツール: 音符(開始ステップ, 長さ, 値)。Arduinoの自動プロトタイプ生成のため型はここに置く
struct Voice { bool on; uint8_t stage, w1, w2, mixB, cut, cutEnv, hp, vib, trk, note, grp, swSh, smp; uint16_t vol;
               uint32_t ph, ph2, inc, inc2, env, sus, aInc, dRate, rRate; int32_t swOff, lp; };
struct Inst { const char* name; const char* genre; uint8_t w1, w2, mixB; int8_t det; uint16_t a, d; uint8_t s; uint16_t r;
              uint8_t cut, cutEnv, vol, vib; };
struct Dr   { uint8_t w; uint16_t f0, f1; uint8_t sw; uint16_t dec; uint8_t nz, cut, hp, vol, grp; };
// 曲データ (EEPROM保存対象) : パターン方式  最大16小節
//  chord[bar] = 品質<<4 | ルート音(0-11)   sel[track][bar] = bit0-2:そのトラックが使うパターン番号 / bit3-7:小節ごとの移調(符号付き5bit, -12..+12半音。BASS/CHORD/LEADのみ。旧データは0)
//  dr = ドラム4パターン(2bit詰め 8レーン x 16ステップ)  bs = ベース4パターン(1=根音 2=3度 3=5度 4=8度 5=7度 6=低根音 128=タイ)
//  cr = コード刻み4パターン(1=発音 128=タイ)  ld = リード8パターン(MIDIノート 128=タイ)
struct Song { uint8_t magic, bars; uint16_t bpm; uint8_t key, scale, swing, style;
              uint8_t inst[6];   // 0:DRUM kit 1:BASS 2:CHORD 3:LEAD 4:PAD kit 5:PAD keys
              uint8_t tmode[3];  // 0:MONO 1:CHORD 2:ARP
              uint8_t vol[6];    // DRUM BASS CHORD LEAD PAD MASTER (0-8)
              uint8_t fx[6];     // DIST CRUSH FILTER DELAY DLYTIME REVERB
              uint8_t chord[16]; uint8_t sel[4][16]; uint8_t dr[4][32]; uint8_t bs[4][16]; uint8_t cr[4][16]; uint8_t ld[8][16];
              // ---- v2で追加 (末尾に追加しているので、旧オフセットは不変) ----
              uint8_t dsmp[8];   // DRUMの8レーン: 0=内蔵ドラム / n=サンプルn(1始まり)
              uint8_t tsmp[3];   // BASS/CHORD/LEAD: 0=シンセ / n=サンプルn(音程に合わせて移調して鳴らす)
              // ---- v6で追加(歌声): LEADトラックを歌わせる ----
              uint8_t voc[16];   // 声の設定: [0]=ON [1]=GENDER [2]=BRIGHT [3]=BREATH [4]=VIB DEPTH [5]=VIB RATE [6]=GLIDE [7]=ATTACK [8]=RELEASE [9]=CONSONANT [10]=ROUGH [11]=OCTAVE(0-4, 2=±0) [12]=VOLUME [13]=プリセット番号 [14,15]=予約
              uint8_t lyrN;      // 歌詞の長さ(音の数)
              uint8_t lyr[LYRMAX]; // 歌詞: LEADの音符1つにつき1音(モーラ)。コード= 子音番号*5+母音(0あ 1い 2う 3え 4お) / 250=ー 251=っ 252=、 253=ん
              // ---- v28で追加(ステレオ・パン): 0=センターなので、旧データ/デモ/NEWは全部センターのまま(=今までのモノ出力とビット一致) ----
              int8_t pan[5];     // DRUM BASS CHORD LEAD PAD のパン: -2(L2) -1(L1) 0(C) +1(R1) +2(R2)。歌声はLEADに従う。効果音/クリックは常にセンター
              uint8_t wide;      // FXの広がり: 0=OFF(FXはモノ) 1=DLYがピンポン 2=DLYとREVも左右に広がる
};
// スタイル(パターンのプリセット): A=メイン B=バリエーション。C(ブレイク)とD(フィル)は自動生成
struct StyleDef { const char* name; const char* genre; uint8_t bpm, swing, kit, bassI, chordI, tm; };   // 1スタイル=ジャンル内の1タイプ。パターンは PSECS[]
struct PSec { uint8_t dr[32]; uint8_t bs[8]; uint8_t cr[4]; };                       // 1小節ぶんのプリセット: dr=Song.dr[パターン]と同じ並び / bs=4bit/ステップ(0休 1-6度 7タイ) / cr=2bit/ステップ(0休 1打 2タイ)
struct PProg { const char* name; uint8_t cat, scale, len; uint8_t ch[16]; };                  // コード進行プリセット: ch[]=(種類<<4)|トニックからの半音数(適用時にキーを足す) len=小節数(1-16)
struct PFig { const char* name; uint8_t cat, len; uint8_t d[2][16]; };                                      // LEADフィギュア(コードトーン): d[] 0=休み 1=タイ 2..13=2+(オクターブ+1)*4+音(0根音 1三度 2五度 3トップ)
struct PBFig { const char* name; uint8_t cat; uint8_t d[16]; };                                    // BASSフィギュア: d[] = BASSパターンのバイトそのもの(0休み 128タイ 1根音 2三度 3五度 4八度 5トップ 6低根音)
struct PLead { const char* name; uint8_t cat, len; uint8_t d[4][16]; };                         // LEADフレーズ: d[小節][ステップ] 0=休符 1=タイ 13..33=スケール度数+20(適用時に曲のキー/スケールに合わせる) len=1/2/4小節
enum { SEC_INTRO, SEC_MAIN, SEC_VAR, SEC_FILL1, SEC_FILL2, SEC_BREAK, SEC_END };   // 区間(presets.h の SECN[] と同じ順)
struct SongDef { const char* name; const char* genre; uint8_t bpm, swing, key, scale; uint8_t inst[6];
                 uint8_t tm; int8_t cOff; uint8_t prog[4]; bool fill; uint8_t fx[6];
                 const char* dr[8]; const char* bass; const char* chord; const char* lead[4]; };
struct Prt { bool on; uint8_t disp; int16_t x, y; };

// 画面ごとのモード(タイトル / GROOVE BOX / 隠し機能)
struct En   { bool on; uint8_t t, ph; int16_t x, y, by; int8_t hp; };
struct Bl   { bool on; int16_t x, y; int8_t vx, vy; };
struct Fx   { uint8_t t; int16_t x, y; };
struct Star { int16_t x; uint8_t y, s; };
struct Game { const char* name; const char* tag; const char* desc; Layout lay;
              void (*init)(); void (*upd)(); void (*drw)(); };

// 落ちゲー用 (1プレイヤー分の状態)
struct Pz { uint8_t g[72], m[72]; int8_t px, py, rot, tx, trot; uint8_t c1, c2, phase, wins, chainShow; bool gd, planned;
            uint16_t t, fallT, fcnt, lockT, dasT, aiT, seqI; int pend, chain, atk, lastN; };
