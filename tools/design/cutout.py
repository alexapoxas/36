# Вырезает иллюстрацию из листа: бумажный фон -> прозрачность, края мягко гаснут.
import sys, numpy as np
from PIL import Image, ImageFilter
src, out, x0, y0, x1, y1, fade = sys.argv[1], sys.argv[2], *map(int, sys.argv[3:8])
im = np.asarray(Image.open(src).convert('RGB')).astype(float)[y0:y1, x0:x1]
H, W, _ = im.shape
# цвет бумаги — медиана самых светлых пикселей по краям листа
P = np.array([246, 238, 223], float)
d = np.abs(im - P).max(axis=2)
a = np.clip((d - 6) / 34, 0, 1)
a = np.asarray(Image.fromarray((a * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.2))).astype(float) / 255
a = np.maximum(a, np.clip((d - 6) / 34, 0, 1) * 0.0)
# мягкое затухание к краям прямоугольника
yy, xx = np.mgrid[0:H, 0:W]
edge = np.minimum.reduce([xx, W - 1 - xx, yy, H - 1 - yy]).astype(float)
a *= np.clip(edge / max(fade, 1), 0, 1) ** 1.5
# «размешивание»: C = a*F + (1-a)*P  ->  F
aa = np.maximum(a, 1e-3)[..., None]
F = np.clip((im - (1 - aa) * P) / aa, 0, 255)
F = np.where(a[..., None] < 0.02, P, F)
rgba = np.dstack([F, a * 255]).astype(np.uint8)
Image.fromarray(rgba, 'RGBA').save(out, optimize=True)
print(out, W, H)
