#!/usr/bin/env python3
# デモ用の合成サンプルを samples/ に作る (自分のWAVに差し替える前の動作確認用)
import math, random, struct, wave, os
SR = 22050; OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'samples')
os.makedirs(OUT, exist_ok=True)
def save(name, xs):
    pk = max(1e-9, max(abs(x) for x in xs)); path = os.path.join(OUT, name + '.wav')
    with wave.open(path, 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes(b''.join(struct.pack('<h', int(max(-1, min(1, x / pk * 0.9)) * 32767)) for x in xs))
def gen(dur, f):
    return [f(i / SR, i) for i in range(int(dur * SR))]
random.seed(1)
save('ZAP', gen(0.25, lambda t, i: math.sin(2 * math.pi * (200 + 1800 * math.exp(-t * 18)) * t) * math.exp(-t * 9)))
ph = [0.0]
def boom(t, i):
    f = 35 + 60 * math.exp(-t * 14); ph[0] += 2 * math.pi * f / SR
    return math.sin(ph[0]) * math.exp(-t * 4.5) + (random.random() - 0.5) * 0.3 * math.exp(-t * 40)
save('BOOM', gen(0.7, boom))
lp = [0.0]
def snap(t, i):
    n = random.random() - 0.5; y = n - lp[0]; lp[0] += 0.5 * (n - lp[0]); return y * math.exp(-t * 35)
save('SNAP', gen(0.15, snap))
save('HIT', gen(0.3, lambda t, i: (random.random() - 0.5) * math.exp(-t * 30) + math.sin(2 * math.pi * 180 * t) * math.exp(-t * 14)))
save('CHIME_n60', gen(1.0, lambda t, i: sum(a * math.sin(2 * math.pi * 261.63 * m * t) * math.exp(-t * d) for m, a, d in ((1, 1, 3), (2.76, 0.5, 5), (5.4, 0.25, 8), (8.9, 0.12, 12)))))
N = int(SR / 261.63); buf = [random.random() - 0.5 for _ in range(N)]; ks = []
for i in range(int(0.9 * SR)):
    j = i % N; v = buf[j]; buf[j] = 0.5 * (buf[j] + buf[(j + 1) % N]) * 0.998; ks.append(v)
save('PLUCK_n60', ks)
save('VOX_n60', gen(0.7, lambda t, i: sum(a * math.sin(2 * math.pi * 261.63 * k * t) for k, a in ((1, 1), (2, 0.7), (3, 0.9), (4, 0.4), (5, 0.3), (6, 0.15))) * min(1, t * 20) * max(0, 1 - t / 0.7) ** 0.5 * (1 + 0.04 * math.sin(2 * math.pi * 5.5 * t))))
save('LASER', gen(0.4, lambda t, i: (1 if math.sin(2 * math.pi * (1500 * math.exp(-t * 6) + 300) * t) > 0 else -1) * math.exp(-t * 7)))
print('wrote 8 demo wavs to', OUT)
