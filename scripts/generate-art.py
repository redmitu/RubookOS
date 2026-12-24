#!/usr/bin/env python3
"""Generate original RubookOS visual assets with PIL (ruby diamond on a CRT)."""
import math
import os
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, "assets")
os.makedirs(ASSETS, exist_ok=True)

FONT_BOLD = "/usr/share/fonts/julietaula-montserrat-fonts/Montserrat-Bold.otf"
FONT_BLACK = "/usr/share/fonts/julietaula-montserrat-fonts/Montserrat-Black.otf"
FONT_LIGHT = "/usr/share/fonts/julietaula-montserrat-fonts/Montserrat-Light.otf"


def font(path, size):
    return ImageFont.truetype(path, size)


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def vertical_gradient(size, top, bottom):
    w, h = size
    img = Image.new("RGB", (w, h))
    px = img.load()
    for y in range(h):
        c = lerp(top, bottom, y / max(1, h - 1))
        for x in range(w):
            px[x, y] = c
    return img


def radial_glow(size, center, radius, color, strength=1.0):
    w, h = size
    layer = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    cx, cy = center
    for r in range(int(radius), 0, -max(2, int(radius / 40))):
        t = 1 - r / radius
        alpha = int(255 * strength * (t ** 2) * 0.35)
        d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(*color, alpha))
    return layer.filter(ImageFilter.GaussianBlur(radius * 0.12))


def draw_crt_ruby(size=1024, transparent=False):
    """Draw the ruby diamond inside a retro CRT monitor at 2x supersampling."""
    S = 2
    W, H = size * S, size * S
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    if not transparent:
        # Midnight navy rounded card with a subtle ruby rim.
        bg = vertical_gradient((W, H), (16, 23, 52), (8, 12, 30))
        mask = Image.new("L", (W, H), 0)
        ImageDraw.Draw(mask).rounded_rectangle((0, 0, W - 1, H - 1), radius=int(size * 0.16 * S), fill=255)
        img.paste(bg, (0, 0), mask)
        glow = radial_glow((W, H), (W // 2, int(H * 0.44)), int(W * 0.42), (190, 20, 70), 0.5)
        img = Image.alpha_composite(img, glow)
        rim = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        ImageDraw.Draw(rim).rounded_rectangle(
            (int(W * 0.015), int(H * 0.015), W - int(W * 0.015), H - int(H * 0.015)),
            radius=int(size * 0.15 * S), outline=(225, 45, 95, 110), width=4 * S)
        img = Image.alpha_composite(img, rim)

    d = ImageDraw.Draw(img)
    u = lambda v: int(v * W)

    # --- CRT monitor stand ---
    d.polygon([(u(0.44), u(0.72)), (u(0.56), u(0.72)), (u(0.60), u(0.82)), (u(0.40), u(0.82))],
              fill=(150, 141, 126, 255))
    d.rounded_rectangle((u(0.34), u(0.81), u(0.66), u(0.855)), radius=u(0.018),
                        fill=(198, 189, 172, 255), outline=(110, 102, 90, 255), width=2 * S)

    # --- CRT outer case (warm beige with soft 3D shading) ---
    case = (u(0.13), u(0.13), u(0.87), u(0.74))
    beige = vertical_gradient((W, H), (232, 224, 205), (176, 166, 148))
    case_mask = Image.new("L", (W, H), 0)
    ImageDraw.Draw(case_mask).rounded_rectangle(case, radius=u(0.065), fill=255)
    img.paste(beige, (0, 0), case_mask)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle(case, radius=u(0.065), outline=(104, 96, 84, 255), width=3 * S)
    # Top highlight strip
    d.rounded_rectangle((u(0.15), u(0.145), u(0.85), u(0.175)), radius=u(0.02),
                        fill=(247, 241, 227, 130))

    # --- Recessed dark bezel ---
    bezel = (u(0.175), u(0.175), u(0.825), u(0.645))
    d.rounded_rectangle(bezel, radius=u(0.045), fill=(54, 56, 66, 255),
                        outline=(96, 94, 102, 255), width=2 * S)

    # --- Screen glass ---
    screen = (u(0.205), u(0.205), u(0.795), u(0.615))
    scr = vertical_gradient((W, H), (14, 22, 44), (7, 11, 24))
    scr_mask = Image.new("L", (W, H), 0)
    ImageDraw.Draw(scr_mask).rounded_rectangle(screen, radius=u(0.032), fill=255)
    img.paste(scr, (0, 0), scr_mask)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle(screen, radius=u(0.032), outline=(92, 112, 150, 170), width=2 * S)

    # Ruby glow inside screen
    cx, cy = u(0.5), u(0.41)
    ruby_glow = radial_glow((W, H), (cx, cy), u(0.26), (255, 40, 95), 1.35)
    screen_clip = Image.new("L", (W, H), 0)
    ImageDraw.Draw(screen_clip).rounded_rectangle(screen, radius=u(0.032), fill=255)
    ruby_glow.putalpha(Image.composite(ruby_glow.getchannel("A"), Image.new("L", (W, H), 0), screen_clip))
    img = Image.alpha_composite(img, ruby_glow)
    d = ImageDraw.Draw(img)

    # --- Faceted ruby diamond ---
    p = lambda dx, dy: (u(0.5 + dx), u(0.41 + dy))
    table = [p(-0.13, -0.19), p(0.13, -0.19), p(0.19, -0.055), p(-0.19, -0.055)]
    left_crown = [p(-0.13, -0.19), p(-0.19, -0.055), p(-0.275, -0.055)]
    right_crown = [p(0.13, -0.19), p(0.275, -0.055), p(0.19, -0.055)]
    left_pav = [p(-0.275, -0.055), p(-0.19, -0.055), p(0, 0.185)]
    center_pav = [p(-0.19, -0.055), p(0.19, -0.055), p(0, 0.185)]
    right_pav = [p(0.19, -0.055), p(0.275, -0.055), p(0, 0.185)]

    d.polygon(left_crown, fill=(155, 10, 48, 255))
    d.polygon(right_crown, fill=(205, 22, 66, 255))
    d.polygon(left_pav, fill=(132, 6, 40, 255))
    d.polygon(center_pav, fill=(224, 26, 74, 255))
    d.polygon(right_pav, fill=(166, 12, 50, 255))
    d.polygon(table, fill=(255, 82, 122, 255))
    # Inner table sheen
    d.polygon([p(-0.13, -0.19), p(0.13, -0.19), p(0.08, -0.13), p(-0.10, -0.13)],
              fill=(255, 160, 180, 190))
    # Crisp facet edges
    edge = (255, 175, 195, 190)
    for poly in (table, left_crown, right_crown, left_pav, center_pav, right_pav):
        d.line(poly + [poly[0]], fill=edge, width=2 * S, joint="curve")

    # Sparkle stars
    def sparkle(pt, r):
        x, y = pt
        d.line((x - r, y, x + r, y), fill=(255, 245, 248, 235), width=2 * S)
        d.line((x, y - r, x, y + r), fill=(255, 245, 248, 235), width=2 * S)
        d.ellipse((x - r // 4, y - r // 4, x + r // 4, y + r // 4), fill=(255, 255, 255, 255))

    sparkle(p(-0.075, -0.15), u(0.035))
    sparkle(p(0.11, -0.02), u(0.022))

    # --- CRT scanlines + glass reflection clipped to screen ---
    overlay = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    od = ImageDraw.Draw(overlay)
    for y in range(screen[1], screen[3], 5 * S):
        od.line((screen[0], y, screen[2], y), fill=(0, 0, 0, 55), width=2 * S)
    od.polygon([(u(0.21), u(0.21)), (u(0.34), u(0.21)), (u(0.25), u(0.61)), (u(0.21), u(0.61))],
               fill=(255, 255, 255, 18))
    overlay.putalpha(Image.composite(overlay.getchannel("A"), Image.new("L", (W, H), 0), scr_mask))
    img = Image.alpha_composite(img, overlay)
    d = ImageDraw.Draw(img)

    # --- Chin controls: power LED + ventilation slots ---
    d.ellipse((u(0.745), u(0.675), u(0.772), u(0.702)), fill=(65, 235, 150, 255),
              outline=(30, 120, 80, 255), width=2 * S)
    led_glow = radial_glow((W, H), (u(0.758), u(0.688)), u(0.05), (65, 235, 150), 0.7)
    img = Image.alpha_composite(img, led_glow)
    d = ImageDraw.Draw(img)
    for i in range(4):
        x = u(0.20 + i * 0.022)
        d.rounded_rectangle((x, u(0.68), x + u(0.012), u(0.705)), radius=u(0.005),
                            fill=(120, 112, 98, 255))
    d.text((u(0.35), u(0.677)), "RUBOOKOS", font=font(FONT_BOLD, int(u(0.024))),
           fill=(112, 104, 92, 255))

    return img.resize((size, size), Image.Resampling.LANCZOS)


def make_banner(width=1600, height=520, social=False):
    """Compose a GitHub header/social card using the ruby-CRT logo."""
    W, H = width, height
    img = vertical_gradient((W, H), (15, 21, 48), (9, 12, 28)).convert("RGBA")
    img = Image.alpha_composite(img, radial_glow((W, H), (int(W * 0.78), int(H * 0.45)),
                                                 int(W * 0.28), (195, 25, 75), 0.55))
    img = Image.alpha_composite(img, radial_glow((W, H), (int(W * 0.15), int(H * 0.85)),
                                                 int(W * 0.22), (40, 90, 200), 0.35))
    d = ImageDraw.Draw(img)

    # Subtle glass tile grid (Fluent-inspired)
    for x in range(0, W, 64):
        d.line((x, 0, x, H), fill=(255, 255, 255, 10), width=1)
    for y in range(0, H, 64):
        d.line((0, y, W, y), fill=(255, 255, 255, 10), width=1)

    logo_size = int(H * (0.76 if not social else 0.72))
    logo = draw_crt_ruby(logo_size, transparent=True)
    lx = int(W * (0.78 if not social else 0.76)) - logo_size // 2
    ly = (H - logo_size) // 2
    img.alpha_composite(logo, (lx, ly))

    d = ImageDraw.Draw(img)
    tx = int(W * 0.07)
    title_size = int(H * (0.25 if not social else 0.22))
    d.text((tx, int(H * 0.20)), "RubookOS", font=font(FONT_BLACK, title_size),
           fill=(255, 255, 255, 255))
    # Ruby accent underline
    d.rounded_rectangle((tx, int(H * 0.20) + title_size + int(H * 0.03),
                         tx + int(W * 0.14), int(H * 0.20) + title_size + int(H * 0.045)),
                        radius=4, fill=(238, 45, 95, 255))

    tag = "An original operating system built from scratch"
    d.text((tx, int(H * 0.57)), tag, font=font(FONT_LIGHT, int(H * 0.072)),
           fill=(208, 218, 240, 255))
    sub = "v0.1.5  •  GRUB Multiboot2  •  i386 kernel  •  PC speaker alert tones  •  GPL-3.0"
    d.text((tx, int(H * 0.74)), sub, font=font(FONT_BOLD, int(H * 0.044)),
           fill=(255, 138, 168, 255))
    return img.convert("RGB")


logo = draw_crt_ruby(1024, transparent=False)
logo.save(os.path.join(ASSETS, "logo.png"), optimize=True)
print("saved assets/logo.png", logo.size)

banner = make_banner(1600, 520)
banner.save(os.path.join(ASSETS, "banner.png"), optimize=True)
print("saved assets/banner.png", banner.size)

social = make_banner(1280, 640, social=True)
social.save(os.path.join(ASSETS, "social-preview.png"), optimize=True)
print("saved assets/social-preview.png", social.size)
