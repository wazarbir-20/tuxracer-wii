"""Build the Homebrew Channel icon (128x48) from the game's menu_title.rgb (SGI)."""
import struct, sys
from PIL import Image
src, out = sys.argv[1], sys.argv[2]
d = open(src, "rb").read()
magic, rle, bpc, dim, w, h, z = struct.unpack(">HBBHHHH", d[:12])
chans = []
if rle:
    n = h * z
    starts = struct.unpack(">%dI" % n, d[512:512 + 4 * n])
    for c in range(z):
        rows = []
        for y in range(h):
            p = starts[c * h + y]; row = bytearray()
            while True:
                b = d[p]; p += 1; cnt = b & 0x7f
                if not cnt: break
                if b & 0x80: row += d[p:p + cnt]; p += cnt
                else: row += bytes([d[p]]) * cnt; p += 1
            rows.append(bytes(row))
        chans.append(b"".join(reversed(rows)))
else:
    for c in range(z):
        plane = d[512 + c * w * h: 512 + (c + 1) * w * h]
        chans.append(b"".join(reversed([plane[y * w:(y + 1) * w] for y in range(h)])))
img = Image.merge("RGBA" if z == 4 else "RGB", [Image.frombytes("L", (w, h), ch) for ch in chans])
img = img.crop(img.getbbox() if z == 4 else (0, 0, w, h))
img.thumbnail((128, 48), Image.LANCZOS)
canvas = Image.new("RGBA", (128, 48), (0, 0, 0, 0))
canvas.paste(img, ((128 - img.width) // 2, (48 - img.height) // 2))
canvas.save(out)
print(img.size)
