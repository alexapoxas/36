# Подложка под иллюстрацию для тёмной темы и мягкая виньетка листа.
import sys, numpy as np
from PIL import Image, ImageFilter
art, outdir = sys.argv[1], sys.argv[2]
a = Image.open(art).split()[3]
W, H = a.size
PAD = 0.12  # поле вокруг рисунка (доля ширины) — пятно гаснет до нуля, без резких краёв
pw = int(W * PAD)
padded = Image.new('L', (W + 2 * pw, H + 2 * pw), 0); padded.paste(a, (pw, pw))
small = padded.resize(((W + 2 * pw) // 4, (H + 2 * pw) // 4), Image.LANCZOS).filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.GaussianBlur(9))
m = np.asarray(small).astype(float) / 255
m = np.clip(m * 1.6, 0, 1)
rgba = np.dstack([np.full(m.shape, 232), np.full(m.shape, 220), np.full(m.shape, 198), m * 255]).astype(np.uint8)
Image.fromarray(rgba, 'RGBA').save(outdir + '/illustration_backing.png', optimize=True)
# виньетка: прозрачный центр, тёплая тень к краям (тонируется прозрачностью в QML)
n = 128
yy, xx = np.mgrid[0:n, 0:n] / (n - 1) * 2 - 1
r = np.sqrt((xx * 0.9) ** 2 + (yy * 0.75) ** 2)
v = np.clip((r - 0.55) / 0.75, 0, 1) ** 1.8
rgba = np.dstack([np.full(v.shape, 70), np.full(v.shape, 50), np.full(v.shape, 30), v * 255]).astype(np.uint8)
Image.fromarray(rgba, 'RGBA').save(outdir + '/vignette.png', optimize=True)
