#!/usr/bin/env python3
"""Build the Discord Rich Presence Art Assets for AltFlow.

Outputs (both 1024 x 1024 RGBA PNG, the size Discord recommends for Rich Presence):

    discord/altflow_logo.png  - large image, asset key "altflow_logo"
    discord/altflow_icon.png  - small image, asset key "altflow_icon"

Both are derived from the committed AltFlow brand art (altflow.png) and the violet brand
palette, so the Discord card stays consistent with the mod icon and the control panel.
Upload them in the Discord Developer Portal (AltFlow application -> Rich Presence -> Art
Assets) with those exact keys. Asset keys are lowercased by Discord.

    python3 tools/make_discord_assets.py

The script is idempotent and needs only Pillow. It uses no network.
"""
from __future__ import annotations

import pathlib

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCE = ROOT / "altflow.png"
OUT_DIR = ROOT / "discord"
LOGO_OUT = OUT_DIR / "altflow_logo.png"
ICON_OUT = OUT_DIR / "altflow_icon.png"

SIZE = 1024
SS = 4  # supersampling factor for the drawn icon

# Brand palette sampled from altflow.png / logo.png.
INK = (13, 7, 23)
INK_CENTER = (32, 17, 56)
LAVENDER = (217, 183, 253)
VIOLET = (167, 139, 250)
VIOLET_DEEP = (124, 92, 214)

# Bounding box of the bright double-chevron mark inside altflow.png (1600 x 1600).
MARK_BOX = (350, 419, 1272, 1181)


def make_logo() -> None:
    """Large image: the existing AltFlow tile, scaled cleanly to 1024 x 1024."""
    with Image.open(SOURCE) as src:
        img = src.convert("RGBA")
        if img.size != (SIZE, SIZE):
            img = img.resize((SIZE, SIZE), Image.Resampling.LANCZOS)
        img.save(LOGO_OUT, "PNG", optimize=True)


def _vertical_gradient(w: int, h: int, top: tuple[int, int, int], bottom: tuple[int, int, int]) -> Image.Image:
    strip = Image.new("RGB", (1, h))
    pixels = []
    for y in range(h):
        t = y / max(1, h - 1)
        pixels.append(tuple(round(top[i] + (bottom[i] - top[i]) * t) for i in range(3)))
    strip.putdata(pixels)
    return strip.resize((w, h), Image.Resampling.BILINEAR).convert("RGBA")


def _radial_disc(r: int, edge: tuple[int, int, int], center: tuple[int, int, int]) -> Image.Image:
    """Dark disc with a soft radial glow toward the center, drawn at radius r."""
    size = r * 2
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    steps = 96
    for i in range(steps):
        t = i / (steps - 1)  # 0 at the edge, 1 at the center
        radius = r * (1.0 - t * 0.96)
        if radius < 1:
            break
        col = tuple(round(edge[k] + (center[k] - edge[k]) * (t ** 1.35)) for k in range(3))
        draw.ellipse((r - radius, r - radius, r + radius, r + radius), fill=col + (255,))
    return img


def _feather_mask(size: tuple[int, int], margin: int, blur: int) -> Image.Image:
    """White rounded rectangle with soft edges; keeps the cropped mark from showing a box."""
    w, h = size
    mask = Image.new("L", size, 0)
    d = ImageDraw.Draw(mask)
    d.rounded_rectangle(
        (margin, margin, w - margin, h - margin),
        radius=max(8, margin // 2),
        fill=255,
    )
    return mask.filter(ImageFilter.GaussianBlur(blur))


def make_icon() -> None:
    """Small image: circular badge with a violet ring and the bright AltFlow mark.

    The small Rich Presence image is shown at roughly 32 px, so the shape is kept bold:
    a high-contrast ring, a near-black violet disc and the mark large in the middle.
    """
    canvas = SIZE * SS
    cx = cy = canvas // 2
    outer_r = int(canvas * 0.472)  # small even margin around the circle
    ring = int(canvas * 0.036)

    img = Image.new("RGBA", (canvas, canvas), (0, 0, 0, 0))

    # Ring: lavender at the top fading to deep violet at the bottom.
    ring_grad = _vertical_gradient(canvas, canvas, LAVENDER, VIOLET_DEEP)
    ring_mask = Image.new("L", (canvas, canvas), 0)
    ImageDraw.Draw(ring_mask).ellipse((cx - outer_r, cy - outer_r, cx + outer_r, cy + outer_r), fill=255)
    img.paste(ring_grad, (0, 0), ring_mask)

    # Inner disc, slightly smaller than the ring, with a soft violet glow in the middle.
    inner_r = outer_r - ring
    disc = _radial_disc(inner_r, INK, INK_CENTER)
    img.alpha_composite(disc, (cx - inner_r, cy - inner_r))

    # A faint inner rim just inside the ring adds depth without clutter.
    rim = Image.new("RGBA", (canvas, canvas), (0, 0, 0, 0))
    ImageDraw.Draw(rim).ellipse(
        (cx - inner_r + ring // 5, cy - inner_r + ring // 5, cx + inner_r - ring // 5, cy + inner_r - ring // 5),
        outline=(217, 183, 253, 46),
        width=max(2, ring // 6),
    )
    img.alpha_composite(rim)

    # Crop the bright mark (with a little glow margin) and screen-blend it on the disc.
    with Image.open(SOURCE) as src:
        src = src.convert("RGB")
        pad = 70
        box = (MARK_BOX[0] - pad, MARK_BOX[1] - pad, MARK_BOX[2] + pad, MARK_BOX[3] + pad)
        mark = src.crop(box)
    target_w = int(canvas * 0.62)
    target_h = round(mark.height * target_w / mark.width)
    mark = mark.resize((target_w, target_h), Image.Resampling.LANCZOS)
    # Lift the dark background of the crop toward pure black so screen blending adds no box.
    mark = mark.point(lambda v: 0 if v < 26 else min(255, round((v - 26) * 255 / 229)))

    layer = Image.new("RGB", (canvas, canvas), (0, 0, 0))
    layer.paste(mark, (cx - target_w // 2, cy - target_h // 2))
    feather = _feather_mask((target_w, target_h), margin=int(target_w * 0.12), blur=int(target_w * 0.055))
    mark_mask = Image.new("L", (canvas, canvas), 0)
    mark_mask.paste(feather, (cx - target_w // 2, cy - target_h // 2))

    # Screen blend the mark layer over the disc, limited to the disc and the feather mask.
    disc_mask = Image.new("L", (canvas, canvas), 0)
    ImageDraw.Draw(disc_mask).ellipse((cx - inner_r, cy - inner_r, cx + inner_r, cy + inner_r), fill=255)
    screened = ImageChops.screen(img.convert("RGB"), layer).convert("RGBA")
    alpha = ImageChops.multiply(mark_mask, disc_mask)
    img = Image.composite(screened, img, alpha)

    icon = img.resize((SIZE, SIZE), Image.Resampling.LANCZOS)
    icon.save(ICON_OUT, "PNG", optimize=True)


def main() -> None:
    if not SOURCE.is_file():
        raise SystemExit(f"missing brand art: {SOURCE}")
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    make_logo()
    make_icon()
    for path in (LOGO_OUT, ICON_OUT):
        with Image.open(path) as im:
            print(f"{path.relative_to(ROOT)}: {im.size[0]}x{im.size[1]} {im.mode}, {path.stat().st_size} bytes")


if __name__ == "__main__":
    main()
