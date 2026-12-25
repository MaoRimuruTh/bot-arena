#!/usr/bin/env python3
"""Packs one rendered picture for js/title.js: the picture as webp, plus a grey 3x2 atlas of six small maps
   depth | water | glow  /  head sway | wing beat | boat        usage: pack.py W H raw png out-prefix"""
import sys, numpy as np, cv2
W, H, raw, png, out = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3], sys.argv[4], sys.argv[5]
z = np.fromfile(raw + ".z", np.float32).reshape(H, W); m = np.fromfile(raw + ".m", np.float32).reshape(H, W, 5); k = max(W, H) / 1920
w, h = (480, 270) if W > H else (270, 480)
def grow(a, r): r = max(1, int(r * k)); return cv2.dilate(a, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (2 * r + 1, 2 * r + 1)))
def blur(a, s): return cv2.GaussianBlur(a, (0, 0), s * k)
d = 40 / (40 + np.minimum(z, 1e6)); d[z > 9e3] = 0
water, head, wing, boat, glow = (m[..., i] for i in range(5))
maps = [blur(grow(d, 5), 3), blur(water, 2), np.clip(blur(glow, 5) * .9 + blur(glow, 26) * 1.1, 0, 1), blur(grow(head, 34), 20), blur(grow(wing, 26), 18), blur(grow(boat, 12), 7)]
s = [np.clip(cv2.resize(a.astype(np.float32), (w, h), interpolation=cv2.INTER_AREA), 0, 1) for a in maps]
cv2.imwrite(out + "-m.webp", (np.vstack([np.hstack(s[:3]), np.hstack(s[3:])]) * 255 + .5).astype(np.uint8), [cv2.IMWRITE_WEBP_QUALITY, 92])
cv2.imwrite(out + ".webp", cv2.imread(png), [cv2.IMWRITE_WEBP_QUALITY, 84])
