Put your own WAV files in this folder, then run:   python3 tools/wav2h.py
(file-name rules and options: see the comment at the top of tools/wav2h.py / docs/MANUAL.en.md section 14.12)

自分の WAV をこのフォルダに置いて、python3 tools/wav2h.py を実行すると samples.h が作り直されます。
(ファイル名の決まりとオプションは tools/wav2h.py の冒頭、docs/MANUAL.md の 14.12 を参照)

The 8 default sounds that ship in samples.h were made with:   python3 tools/make_demo_wavs.py   (writes the WAVs here)  then   python3 tools/wav2h.py
samples.h に入っている標準の 8 音は、上の 2 つのコマンドで作ったものです(WAV はこのフォルダに作られます)。
