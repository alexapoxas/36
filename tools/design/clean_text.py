import sys, numpy as np
from PIL import Image
src, out = sys.argv[1], sys.argv[2]
im = np.asarray(Image.open(src).convert('RGB')).astype(float)
lum = im @ [0.299, 0.587, 0.114]
H, W = lum.shape
yy, xx = np.mgrid[0:H, 0:W]
t = np.linspace(0, 2 * np.pi, 120, endpoint=False)
def fit(cx, cy):
    best = None
    for dx in np.arange(-6, 6.5, 1):
        for dy in np.arange(-6, 6.5, 1):
            for rx in np.arange(10, 22, 0.5):
                for ry in np.arange(8, 18, 0.5):
                    px = np.clip((cx + dx + rx * np.cos(t)).round().astype(int), 0, W - 1)
                    py = np.clip((cy + dy + ry * np.sin(t)).round().astype(int), 0, H - 1)
                    v = np.percentile(lum[py, px], 80)  # кольцо тёмное почти всюду
                    if best is None or v < best[0]: best = (v, cx + dx, cy + dy, rx, ry)
    return best
rep = {}
for name, (cx, cy) in {'36': (193, 645), '35': (466, 565), '34': (278, 843), '01': (503, 846)}.items():
    v, cx2, cy2, rx, ry = fit(cx, cy)
    inner = ((xx - cx2) / (rx - 2.6)) ** 2 + ((yy - cy2) / (ry - 2.6)) ** 2 <= 1
    sample = inner & (lum > np.percentile(lum[inner], 75))
    im[inner] = np.median(im[sample], axis=0)
    rep[name] = dict(cx=float(cx2), cy=float(cy2), rx=float(rx), ry=float(ry), v=round(float(v)))
mcx, mcy = 379, 1011.5
box = (np.abs(xx - mcx) <= 13) & (np.abs(yy - mcy) <= 11.5)
im[box] = np.median(im[box & (lum < 120)], axis=0)
Image.fromarray(np.clip(im, 0, 255).astype(np.uint8)).save(out)
print(rep)
