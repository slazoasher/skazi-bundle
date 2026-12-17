# Builds a 1024x1024 macOS-style app icon: black rounded tile + SKAZI guitarist "A" (+ optional name).
import sys
from PIL import Image, ImageDraw, ImageFont
A = Image.open(sys.argv[1]); name = sys.argv[3] if len(sys.argv) > 3 else ""
S, inset, r = 1024, 100, 185            # Apple Big Sur icon grid: 824px tile, ~185px corners
tile = Image.new("RGBA", (S, S), (0, 0, 0, 0))
grad = Image.new("RGBA", (S, S))
d = ImageDraw.Draw(grad)
for y in range(S):                       # charcoal top -> black bottom
    v = int(38 - 30 * y / S); d.line([(0, y), (S, y)], (v, v, v, 255))
mask = Image.new("L", (S, S), 0)
ImageDraw.Draw(mask).rounded_rectangle([inset, inset, S - inset, S - inset], r, fill=255)
tile.paste(grad, (0, 0), mask)
ImageDraw.Draw(tile).rounded_rectangle([inset, inset, S - inset, S - inset], r, outline=(200, 0, 0, 255), width=6)
h = 560 if name else 700                 # leave room for the name under the figure
a = A.resize((round(A.width * h / A.height), h), Image.LANCZOS)
top = 150 if name else 162
tile.alpha_composite(a, ((S - a.width) // 2, top))
if name:
    size = 120
    while True:
        f = ImageFont.truetype("C:/Windows/Fonts/impact.ttf", size)
        w = ImageDraw.Draw(tile).textlength(name, font=f)
        if w <= 680 or size <= 40: break
        size -= 4
    ImageDraw.Draw(tile).text((S / 2, 800), name, font=f, fill="white", anchor="mm")
tile.save(sys.argv[2])
