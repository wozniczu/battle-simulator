"""Generates the application icon: a shield in both army colours with crossed swords.

Usage: python tools/make_icon.py   (writes assets/textures/icon.png and apps/gui/resources/icon.ico)
"""
from pathlib import Path

from PIL import Image, ImageDraw

S = 1024  # drawn large, then downsampled for smooth edges
ROOT = Path(__file__).resolve().parent.parent

GOLD = (214, 172, 58, 255)
GOLD_DARK = (120, 86, 22, 255)
OUTLINE = (40, 24, 12, 255)
BLUE = (46, 84, 170, 255)
RED = (172, 44, 40, 255)
STEEL = (222, 226, 232, 255)
STEEL_DARK = (130, 138, 150, 255)


def shield_polygon(cx, top, w, h, n=60):
    """Heater shield: flat top, straight sides, curved point at the bottom."""
    pts = [(cx - w / 2, top), (cx + w / 2, top), (cx + w / 2, top + h * 0.45)]
    for i in range(1, n):  # right curve to the tip
        t = i / n
        pts.append((cx + w / 2 * (1 - t) ** 1.6, top + h * 0.45 + h * 0.55 * t ** 0.9))
    pts.append((cx, top + h))
    for i in range(n - 1, 0, -1):
        t = i / n
        pts.append((cx - w / 2 * (1 - t) ** 1.6, top + h * 0.45 + h * 0.55 * t ** 0.9))
    pts.append((cx - w / 2, top + h * 0.45))
    return pts


def sword(draw, angle_deg):
    import math

    a = math.radians(angle_deg)
    ux, uy = math.cos(a), math.sin(a)  # along the blade (towards the tip)
    px, py = -uy, ux  # perpendicular
    cx, cy = S / 2, S * 0.52

    def p(along, across):
        return (cx + ux * along + px * across, cy + uy * along + py * across)

    blade = [p(-170, -26), p(330, -26), p(400, 0), p(330, 26), p(-170, 26)]
    draw.polygon(blade, fill=STEEL, outline=OUTLINE, width=14)
    draw.line([p(-150, 0), p(320, 0)], fill=STEEL_DARK, width=10)
    guard = [p(-170, -105), p(-135, -105), p(-135, 105), p(-170, 105)]
    draw.polygon(guard, fill=GOLD, outline=OUTLINE, width=12)
    grip = [p(-330, -20), p(-170, -20), p(-170, 20), p(-330, 20)]
    draw.polygon(grip, fill=(92, 56, 28, 255), outline=OUTLINE, width=12)
    r = 46
    kx, ky = p(-360, 0)
    draw.ellipse([kx - r, ky - r, kx + r, ky + r], fill=GOLD, outline=OUTLINE, width=12)


def main():
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)

    outer = shield_polygon(S / 2, 90, 760, 860)
    d.polygon(outer, fill=GOLD, outline=OUTLINE, width=22)
    inner = shield_polygon(S / 2, 140, 660, 760)
    # Left half blue, right half red: the two armies.
    mask = Image.new("L", (S, S), 0)
    ImageDraw.Draw(mask).polygon(inner, fill=255)
    halves = Image.new("RGBA", (S, S), BLUE)
    ImageDraw.Draw(halves).rectangle([S / 2, 0, S, S], fill=RED)
    img.paste(halves, (0, 0), mask)
    d.polygon(inner, outline=GOLD_DARK, width=10)

    sword(d, -45)
    sword(d, -135)

    out_png = ROOT / "assets" / "textures" / "icon.png"
    img.resize((256, 256), Image.LANCZOS).save(out_png)
    out_ico = ROOT / "apps" / "gui" / "resources" / "icon.ico"
    img.save(out_ico, sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
    print("wrote", out_png, "and", out_ico)


if __name__ == "__main__":
    main()
