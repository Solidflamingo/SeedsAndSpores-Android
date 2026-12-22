"""Prepare the palette texture after a Blender nursery export."""
from pathlib import Path
from PIL import Image, ImageDraw

folder = Path(__file__).resolve().parents[2] / "Exports" / "Nursery"
colors = (folder / "palette.txt").read_text().split()
if not 1 <= len(colors) <= 256:
    raise ValueError("Expected at most 256 color swatches")
palette = Image.new("RGB", (256, 256))
paint = ImageDraw.Draw(palette)
for i, color in enumerate(colors):
    x, y = i % 16 * 16, i // 16 * 16
    paint.rectangle((x, y, x + 15, y + 15), fill="#" + color)
palette.save(folder / "T_KernelPalette.png")

