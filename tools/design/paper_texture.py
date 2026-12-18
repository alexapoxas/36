# Процедурная бесшовная текстура «китайской бумаги» (сюаньчжи): облачная неравномерность,
# длинные волокна, едва заметные линии сетки-отливки. Выход: RGBA-накладка, тонируется фоном темы.
import sys, numpy as np
from PIL import Image, ImageDraw, ImageFilter
out, N, seed = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
rng = np.random.default_rng(seed)

def noise(beta, n=N):
    f = np.fft.fftfreq(n)
    fx, fy = np.meshgrid(f, f)
    r = np.sqrt(fx**2 + fy**2); r[0, 0] = 1
    spec = (rng.normal(size=(n, n)) + 1j * rng.normal(size=(n, n))) / r**beta
    spec[0, 0] = 0
    spec[r < 3.0 / n] = 0          # без пятен размером с плитку — не видно повтора
    v = np.real(np.fft.ifft2(spec))
    return v / np.abs(v).max()

cloud = noise(1.6) * 0.55 + noise(1.1) * 0.25          # облака волокнистой массы
grain = noise(0.3) * 0.22                              # мелкое зерно
# сетка-отливка: частые горизонтальные линии, слегка «плывущие»
yy, xx = np.mgrid[0:N, 0:N]
wob = noise(2.2) * 3
laid = np.sin(2 * np.pi * (yy + wob) / (N / 96)) * 0.07 * (0.6 + 0.4 * noise(1.5))

S = 3  # волокна рисуем крупнее и уменьшаем — сглаживание
light = Image.new('L', (N * S, N * S), 0)
dark = Image.new('L', (N * S, N * S), 0)
dl, dd = ImageDraw.Draw(light), ImageDraw.Draw(dark)
for i in range(int(N * N / 1300)):
    L = rng.uniform(40, 220)
    x, y = rng.uniform(0, N), rng.uniform(0, N)
    ang = rng.uniform(0, np.pi)
    curv = rng.normal(0, 0.035)
    pts = []
    for k in range(int(L / 3)):
        pts.append((x, y)); ang += curv + rng.normal(0, 0.08)
        x += 3 * np.cos(ang); y += 3 * np.sin(ang)
    w = max(1, int(rng.uniform(0.4, 1.2) * S))
    isdark = rng.random() < 0.12
    val = int(rng.uniform(50, 150) if not isdark else rng.uniform(40, 100))
    d = dd if isdark else dl
    for ox in (-N, 0, N):
        for oy in (-N, 0, N):
            d.line([((px + ox) * S, (py + oy) * S) for px, py in pts], fill=val, width=w, joint='curve')
# пучки волокон — мягкие размытые пятна
clump = Image.new('L', (N * S, N * S), 0); dc = ImageDraw.Draw(clump)
for i in range(int(N * N / 25000)):
    cx, cy, r = rng.uniform(0, N), rng.uniform(0, N), rng.uniform(4, 14)
    for ox in (-N, 0, N):
        for oy in (-N, 0, N):
            dc.ellipse([((cx + ox - r) * S, (cy + oy - r * 0.6) * S), ((cx + ox + r) * S, (cy + oy + r * 0.6) * S)], fill=40)
clump = np.asarray(clump.resize((N, N), Image.LANCZOS).filter(ImageFilter.GaussianBlur(4))).astype(float) / 255
light = np.asarray(light.resize((N, N), Image.LANCZOS).filter(ImageFilter.GaussianBlur(0.4))).astype(float) / 255
dark = np.asarray(dark.resize((N, N), Image.LANCZOS).filter(ImageFilter.GaussianBlur(0.5))).astype(float) / 255

v = cloud * 0.45 + grain + laid + light * 1.0 + clump * 0.8 - dark * 0.6   # >0 светлее фона, <0 темнее
hi = np.array([255, 252, 244]); lo = np.array([92, 70, 46])
a = np.clip(np.abs(v), 0, 1) ** 1.1
col = np.where(v[..., None] > 0, hi, lo)
rgba = np.dstack([col, a * 255]).astype(np.uint8)
Image.fromarray(rgba, 'RGBA').save(out, optimize=True)
print(out, rgba[..., 3].mean())
