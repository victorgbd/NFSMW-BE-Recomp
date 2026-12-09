# The package's tiles and splash screen (uwp/Assets), drawn here: no game art goes into the package.
# A dark olive field with the launcher's accent stripes and "MW" in block letters. Pure Python (zlib), no Pillow.
#   python -I uwp/make_assets.py
import pathlib
import struct
import zlib

OUT = pathlib.Path(__file__).resolve().parent / "Assets"
BG = (20, 22, 10)
ACCENT = (200, 212, 77)
DIM = (60, 64, 26)

# 5x7 block letters
GLYPHS = {
    "M": ["10001", "11011", "10101", "10101", "10001", "10001", "10001"],
    "W": ["10001", "10001", "10001", "10101", "10101", "11011", "10001"],
}


def png(path, w, h, pixel):
    rows = bytearray()
    for y in range(h):
        rows.append(0)
        for x in range(w):
            rows.extend(pixel(x, y))
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    data = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
    data += chunk(b"IDAT", zlib.compress(bytes(rows), 9)) + chunk(b"IEND", b"")
    path.write_bytes(data)


def draw(w, h, text_height_share=0.42, stripes=True):
    text = "MW"
    cell = max(1, int(h * text_height_share / 7))
    tw = (len(text) * 6 - 1) * cell
    ox, oy = (w - tw) // 2, (h - 7 * cell) // 2

    def pixel(x, y):
        # the text
        tx, ty = x - ox, y - oy
        if 0 <= tx < tw and 0 <= ty < 7 * cell:
            i, cx = divmod(tx // cell, 6)
            if cx < 5 and GLYPHS[text[i]][ty // cell][cx] == "1":
                return ACCENT
        # two stripes along the bottom, a road's lines
        if stripes:
            band = h * 0.80
            if band <= y < band + max(1, h // 40) or band + h // 20 <= y < band + h // 20 + max(1, h // 80):
                return ACCENT if y < band + h // 40 else DIM
        return BG

    return pixel


def main():
    OUT.mkdir(exist_ok=True)
    for name, w, h in [("StoreLogo", 50, 50), ("Square44x44Logo", 44, 44), ("Square150x150Logo", 150, 150),
                       ("Wide310x150Logo", 310, 150), ("SplashScreen", 620, 300)]:
        png(OUT / f"{name}.png", w, h, draw(w, h, 0.30 if name == "SplashScreen" else 0.42, name != "Square44x44Logo"))
    print(f"assets in {OUT}")


if __name__ == "__main__":
    main()
