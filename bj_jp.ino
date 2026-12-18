// ====================================================================
//  日本語(12x12ビットマップフォント jpfont.h)の描画。歌詞・SAMPLE 名など、画面の日本語表示に使う。
//  台詞や歌詞の文字を追加・変更したら tools/genfont.py で jpfont.h を作り直す。
// ====================================================================
#include "jpfont.h"

int jpIdx(uint16_t cp) { int lo = 0, hi = JPN - 1; while (lo <= hi) { int m = (lo + hi) / 2; if (JPCP[m] == cp) return m; if (JPCP[m] < cp) lo = m + 1; else hi = m - 1; } return -1; }
int jp(Adafruit_GFX& d, int x, int y, const char* s, uint16_t col) {      // UTF-8文字列を描画 ('\n'で改行)
  int x0 = x;
  while (*s) {
    uint32_t cp; uint8_t c = *s++;
    if (c < 0x80) cp = c; else if ((c & 0xE0) == 0xC0) { cp = ((c & 0x1F) << 6) | (s[0] & 0x3F); s += 1; }
    else { cp = ((c & 0x0F) << 12) | ((s[0] & 0x3F) << 6) | (s[1] & 0x3F); s += 2; }
    if (cp == '\n') { x = x0; y += 13; continue; }
    int k = jpIdx(cp); if (k >= 0) d.drawBitmap(x, y, JPBM[k], 12, 12, col);
    x += (cp < 0x80) ? 6 : 12;
  }
  return x;
}
