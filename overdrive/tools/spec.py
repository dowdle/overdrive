#!/usr/bin/env python3
"""tools/spec.py RECORDING OUT.png: loudness by quarter seconds, and the spectrum over the time (0 to 4 kHz); below it sounds/roar.wav."""
import sys, wave, numpy as np; from PIL import Image
w = wave.open(sys.argv[1]); sr = w.getframerate(); a = np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, 2).astype(float).mean(1); q = sr // 4
print(sr, round(len(a) / sr, 1), 's, peak', int(abs(a).max()), 'at the limit', int((abs(a) > 32700).sum())); print([int(np.sqrt((a[i:i + q] ** 2).mean())) for i in range(0, len(a) - q, q)])
def spec(x, sr, wd=1000, top=4000, H=1024): st = max(1, (len(x) - H) // wd); s = np.array([np.abs(np.fft.rfft(x[i * st:i * st + H] * np.hanning(H))) for i in range(wd)]).T[:int(top / sr * H)][::-1]; s = 20 * np.log10(s + 1); return Image.fromarray((np.clip((s - s.max() + 65) / 65, 0, 1) * 255).astype('uint8')).resize((wd, 300))
r = wave.open('sounds/roar.wav'); x = np.frombuffer(r.readframes(r.getnframes()), '<i2').astype(float); o = Image.new('L', (1000, 610)); o.paste(spec(a, sr), (0, 0)); o.paste(spec(x, 11025), (0, 310)); o.save(sys.argv[2])
