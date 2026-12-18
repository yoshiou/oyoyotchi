#!/usr/bin/env python3
# samples/*.wav を samples.h (C++配列) に変換する。(標準ライブラリだけで動く)
#
# 使い方:   python3 tools/wav2h.py [--report] [--rate 16000] [--max-sec 3] [--budget-kb 1400] [--force]
#                                  [--fade-ms 3] [--no-aa] [--keep-order-prefix] [--samples DIR] [--out FILE]
#   --report            samples.h を書かずに、一覧と容量の見積もりだけ表示する(WAVを足す前の確認用)
#   --rate              既定のレート(Hz)。ファイル名で個別に変えられる(下記)
#   --max-sec           1つの音の最大の長さ(秒)。これを超える分は切る
#   --budget-kb         サンプルに使う容量の目標(KB)。超えると書き込まずに終了する(--force で書く)
#   --fade-ms           各サンプルの終わりを、この時間(ミリ秒)でフェードアウトして、終端のクリックを防ぐ(0で無効)
#   --no-aa             レートを下げるときの折り返し(エイリアシング)除去を使わない(昔の動作)
#   --keep-order-prefix 先頭の「2桁の数字+区切り」を名前から外さない
#
# WAV: モノラル/ステレオ(→モノラルに混ぜる)、8/16/24/32bit整数PCM。浮動小数点WAVは非対応。ピークを正規化する。
#
# ファイル名の決まり:  [NN_]名前[_nノート][_rレート].wav
#   ・先頭の「2桁の数字+ _ - 空白」(例: 01_KICK.wav)は、並び順のためだけの番号で、名前から外す。
#       ファイル名順に S1, S2, ... となり、8個ずつがパッドの1バンク。3桁以上の数字(808_TOM.wav)は名前の一部のまま。
#   ・_n48 のように付けると、その音の基準音程(MIDIノート 0〜127)を指定できる(省略時=60)。例: BASS_n36.wav
#   ・_r22 のように付けると、その音だけレートを変えられる。短縮形(kHz): 8 11 12 16 22 24 32 =
#       8000 11025 12000 16000 22050 24000 32000 Hz。1000以上の数はHzそのまま(_r11025)。上限 32000(本体の出力が32kHzのため)。
#       ハイハット・シンバルは _r22、低音は _r11 にすると、容量を抑えながら音質を保てる。
#   ・_n と _r は、どちらが先でもよい。例: RIDE_r22.wav / BASS_n36_r11.wav / 02_HH_OPEN_r22.wav
#   ・表示名は英数字大文字10文字以内に整形される(_ と - は空白になる)。
#   ・1つの samples.h に入れられるのは最大255音(本体の割り当てが1バイトのため)。
import argparse, math, operator, os, re, struct, sys, wave

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FLASH_MAX = 2093056       # Arduino IDE が表示する「最大」(Pico 2MB・ファイルシステムなし)
CODE_BYTES = 404408       # スケッチ(コード+ライブラリ)の大きさの見積もり。-O3 でビルドした v32 C-2 の実測(1,422,224B)から、サンプル約1MBを引いた値
OUT_SR = 32000            # 本体の出力レート(これより高いレートのサンプルは意味がない)
MIN_RATE = 4000
MAX_SAMPLES = 255
RATE_SHORT = {8: 8000, 11: 11025, 12: 12000, 16: 16000, 22: 22050, 24: 24000, 32: 32000}
ORDER_PREFIX = re.compile(r'^\d{2}[-_ ]+(?=\S)')
TAG = re.compile(r'_([nr])(\d+)$', re.I)


class Err(Exception):
    pass


def parse_filename(path, keep_prefix=False):
    """ファイル名 → (表示名, 基準ノート, レートまたはNone)"""
    base = os.path.splitext(os.path.basename(path))[0]
    if not keep_prefix:
        base = ORDER_PREFIX.sub('', base, count=1)
    root = rate = None
    while True:
        m = TAG.search(base)
        if not m:
            break
        kind, val = m.group(1).lower(), int(m.group(2))
        if kind == 'n':
            if root is not None:
                raise Err('%s: _n が2回指定されています' % os.path.basename(path))
            if not 0 <= val <= 127:
                raise Err('%s: 基準ノート _n%d は 0〜127 にしてください' % (os.path.basename(path), val))
            root = val
        else:
            if rate is not None:
                raise Err('%s: _r が2回指定されています' % os.path.basename(path))
            if val in RATE_SHORT:
                rate = RATE_SHORT[val]
            elif val >= 1000:
                rate = val
            else:
                raise Err('%s: _r%d は使えません(短縮形は %s。または Hz そのまま 例: _r11025)' % (
                    os.path.basename(path), val, ' '.join(str(k) for k in sorted(RATE_SHORT))))
            if not MIN_RATE <= rate <= OUT_SR:
                raise Err('%s: レート %d Hz は %d〜%d Hz にしてください(本体の出力は %d Hz)' % (
                    os.path.basename(path), rate, MIN_RATE, OUT_SR, OUT_SR))
        base = base[:m.start()]
    name = re.sub(r'[^A-Z0-9 ]', '', base.upper().replace('_', ' ').replace('-', ' '))
    name = re.sub(r' +', ' ', name).strip()[:10].strip() or 'SMP'
    return name, (60 if root is None else root), rate


def read_wav(path):
    try:
        with wave.open(path, 'rb') as w:
            ch, sw, sr, n = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()
            raw = w.readframes(n)
    except wave.Error as e:
        raise Err('%s: 読めません(%s)。浮動小数点・圧縮WAVは非対応です' % (os.path.basename(path), e))
    if sw == 1:
        vals = [(b - 128) / 128.0 for b in raw]
    elif sw == 2:
        vals = [v / 32768.0 for v in struct.unpack('<%dh' % (len(raw) // 2), raw)]
    elif sw == 3:
        vals = [int.from_bytes(raw[i:i + 3], 'little', signed=True) / 8388608.0 for i in range(0, len(raw) - 2, 3)]
    elif sw == 4:
        vals = [v / 2147483648.0 for v in struct.unpack('<%di' % (len(raw) // 4), raw)]
    else:
        raise Err('%s: 非対応のWAV形式です' % os.path.basename(path))
    mono = [sum(vals[i:i + ch]) / ch for i in range(0, len(vals) - ch + 1, ch)]
    return mono, sr


def resample_linear(mono, sr, rate):
    L = max(2, int(len(mono) * rate / sr)); rs = []
    last = len(mono) - 1
    for i in range(L):
        p = i * sr / rate; j = int(p); fr = p - j
        x0 = mono[min(j, last)]; x1 = mono[min(j + 1, last)]
        rs.append(x0 + (x1 - x0) * fr)
    return rs


def resample_down(mono, sr, rate):
    """レートを下げる: 窓付きsincのローパス(出力のナイキストの90%まで通す)をかけながら間引く。
    出力の位置を 1/PHASES 刻みの位相に丸めて、位相ごとに重みを前もって計算する(速くするため)。"""
    PHASES = 256
    ratio = sr / rate                       # 入力サンプル数 / 出力1サンプル
    fc = 0.45 / ratio                       # カットオフ(入力サンプルあたりのサイクル数)= 出力ナイキストの90%
    H = int(math.ceil(6 / (2 * fc)))        # 片側のタップ数(sincの約6ローブ分)
    W = 6 / (2 * fc)
    table = []
    for ph in range(PHASES):
        off = ph / PHASES                   # 出力位置 = ip + off
        row = []
        for k in range(2 * H):
            j = k - H + 1                   # ip からの入力位置の差
            t = j - off
            x = 2 * fc * t
            s = 1.0 if x == 0 else math.sin(math.pi * x) / (math.pi * x)
            w = 0.5 * (1 + math.cos(math.pi * t / W)) if abs(t) < W else 0.0
            row.append(2 * fc * s * w)
        tot = sum(row)
        table.append([v / tot for v in row])   # 直流の利得を1にそろえる
    n = len(mono); pad = 2 * H
    sig = [0.0] * pad + list(mono) + [0.0] * pad
    L = max(2, int(n * rate / sr)); out = []
    mul = operator.mul
    for i in range(L):
        p = i * ratio; ip = int(p); ph = int((p - ip) * PHASES + 0.5)
        if ph >= PHASES:
            ip += 1; ph = 0
        start = pad + ip - H + 1
        out.append(sum(map(mul, table[ph], sig[start:start + 2 * H])))
    return out


def convert(mono, sr, rate, anti_alias):
    if sr == rate:
        return list(mono)
    if sr > rate and anti_alias:
        return resample_down(mono, sr, rate)
    return resample_linear(mono, sr, rate)


def to_pcm(xs, rate, fade_ms):
    xs = list(xs)
    nf = min(int(rate * fade_ms / 1000.0), len(xs) // 2)
    for k in range(nf):                     # 終わりをフェードアウト(最後のサンプルは 1/nf まで下がる)
        xs[len(xs) - nf + k] *= (nf - k) / nf
    pk = max(1e-9, max(abs(x) for x in xs))
    return [int(max(-1, min(1, x / pk * 0.95)) * 32767) for x in xs], pk


def collect(args):
    sdir = args.samples
    if not os.path.isdir(sdir):
        raise Err('サンプルのフォルダがありません: %s' % sdir)
    files = sorted((f for f in os.listdir(sdir) if f.lower().endswith('.wav')), key=lambda s: (s.lower(), s))
    if not files:
        raise Err('%s にWAVがありません。tools/make_demo_wavs.py でデモを作れます' % sdir)
    if len(files) > MAX_SAMPLES:
        raise Err('WAVが %d 個あります。入れられるのは最大 %d 個です(本体の割り当てが1バイトのため)' % (len(files), MAX_SAMPLES))
    items = []
    for f in files:
        path = os.path.join(sdir, f)
        name, root, rate = parse_filename(path, args.keep_order_prefix)
        rate = args.rate if rate is None else rate
        mono, sr = read_wav(path)
        if len(mono) < 2:
            raise Err('%s: 中身が空(2サンプル未満)です' % f)
        cut = int(args.max_sec * sr)
        truncated = len(mono) > cut
        mono = mono[:cut]
        pcm, pk = to_pcm(convert(mono, sr, rate, not args.no_aa), rate, args.fade_ms)
        items.append(dict(file=f, name=name, root=root, rate=rate, src_rate=sr, pcm=pcm, truncated=truncated, silent=pk < 1e-6))
    return items


def note_name(n):
    return '%s%d' % (['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'][n % 12], n // 12 - 1)


def report(items, budget_kb):
    lines = []; total = 0; bank_total = 0
    lines.append('%-4s %-9s %-10s %-9s %-5s %-6s %8s   %s' % ('No.', 'PAD', 'NAME', 'RATE', 'ROOT', 'SEC', 'KB', 'FILE'))
    for i, it in enumerate(items):
        if i % 8 == 0:
            if i:
                lines.append('     バンク %d 小計 %.1f KB' % (i // 8, bank_total / 1024.0))
            bank_total = 0; lines.append('--- バンク %d (パッド S%d〜S%d) ---' % (i // 8 + 1, i + 1, min(i + 8, len(items))))
        b = len(it['pcm']) * 2; total += b; bank_total += b
        flag = ''
        if it['truncated']:
            flag += ' [長さを切った]'
        if it['silent']:
            flag += ' [無音?]'
        if it['src_rate'] < it['rate']:
            flag += ' [元より高いレート]'
        lines.append('%-4d %-9s %-10s %-9s %-5s %-6.2f %8.1f   %s%s' % (
            i + 1, 'S%d-%d' % (i // 8 + 1, i % 8 + 1), it['name'], '%d Hz' % it['rate'], note_name(it['root']),
            len(it['pcm']) / float(it['rate']), b / 1024.0, it['file'], flag))
    n = len(items)
    lines.append('     バンク %d 小計 %.1f KB' % ((n - 1) // 8 + 1, bank_total / 1024.0))
    avail = FLASH_MAX - CODE_BYTES
    lines.append('')
    lines.append('サンプル合計: %d 音 / %.1f KB (%d バイト)' % (n, total / 1024.0, total))
    lines.append('フラッシュの目安: 最大 %d B - コード約 %d B(-O3) = サンプルに使える上限 約 %.0f KB' % (FLASH_MAX, CODE_BYTES, avail / 1024.0))
    pct = 100.0 * total / (budget_kb * 1024.0)
    lines.append('予算 %d KB に対して %.0f%% を使用(残り %.0f KB。将来の機能追加のために、上限との間を空けておく)' % (budget_kb, pct, budget_kb - total / 1024.0))
    status = 0
    if total > avail:
        lines.append('!! 上限を超えています。フラッシュに入りません(ビルドできません)。')
        status = 2
    elif total > budget_kb * 1024:
        lines.append('!! 予算を超えています。短くする・レートを下げる(_r11 など)・音を減らす、のどれかをしてください。')
        status = 1
    elif pct >= 90:
        lines.append('注意: 予算の90%以上です。これ以上足すなら、先に容量を見直してください。')
    return lines, total, status


def make_header(items):
    data = []; offs = []; lens = []
    for it in items:
        offs.append(len(data)); lens.append(len(it['pcm'])); data += it['pcm']
    h = ['// 自動生成: tools/wav2h.py  (%d samples, %d words = %.1f KB)' % (len(items), len(data), len(data) * 2 / 1024.0),
         '#pragma once', '#include <Arduino.h>', '#define NSMP %d' % len(items), '#define NBANK ((NSMP + 7) / 8)',
         'const char* const SMPNAME[NSMP] = {' + ','.join('"%s"' % it['name'] for it in items) + '};',
         'const uint32_t SMPOFF[NSMP] = {' + ','.join(map(str, offs)) + '};',
         'const uint32_t SMPLEN[NSMP] = {' + ','.join(map(str, lens)) + '};',
         'const uint16_t SMPRATE[NSMP] = {' + ','.join(str(it['rate']) for it in items) + '};',
         'const uint8_t SMPROOT[NSMP] = {' + ','.join(str(it['root']) for it in items) + '};',
         'const int16_t SMPDATA[%d] = {' % len(data)]
    for i in range(0, len(data), 24):
        h.append(','.join(map(str, data[i:i + 24])) + ',')
    h.append('};')
    return '\n'.join(h) + '\n'


def main(argv=None):
    ap = argparse.ArgumentParser(description='samples/*.wav -> samples.h')
    ap.add_argument('--rate', type=int, default=16000)
    ap.add_argument('--max-sec', type=float, default=3.0)
    ap.add_argument('--budget-kb', type=int, default=1400)
    ap.add_argument('--fade-ms', type=float, default=3.0)
    ap.add_argument('--no-aa', action='store_true')
    ap.add_argument('--keep-order-prefix', action='store_true')
    ap.add_argument('--report', action='store_true')
    ap.add_argument('--force', action='store_true')
    ap.add_argument('--samples', default=os.path.join(ROOT, 'samples'))
    ap.add_argument('--out', default=os.path.join(ROOT, 'samples.h'))
    a = ap.parse_args(argv)
    try:
        if not MIN_RATE <= a.rate <= OUT_SR:
            raise Err('--rate は %d〜%d にしてください' % (MIN_RATE, OUT_SR))
        items = collect(a)
        names = {}
        for it in items:
            names.setdefault(it['name'], []).append(it['file'])
        lines, total, status = report(items, a.budget_kb)
        print('\n'.join(lines))
        for nm, fs in names.items():
            if len(fs) > 1:
                print('注意: 表示名 "%s" が重複しています: %s' % (nm, ', '.join(fs)))
        if a.report:
            return 0 if status == 0 else 1
        if status and not (a.force and status == 1):
            print('samples.h は書き込みませんでした。(予算を超えた場合だけ --force で書き込めます)')
            return 1
        with open(a.out, 'w') as f:
            f.write(make_header(items))
        print('-> %s に書き込みました (%d 音, %.0f KB)' % (a.out, len(items), total / 1024.0))
        print('次: Arduino IDE で Tools → Optimize を -O3 にしてビルド。足したあとは、最悪ケースの曲(歌声ON・CHRD=CHORD)でノイズが出ないか聴いて確認。')
        return 0
    except Err as e:
        print('エラー: %s' % e, file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.exit(main())
