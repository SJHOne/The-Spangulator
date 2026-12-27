"""Gathers the rendered pictures into art/images, which is built into the plugin. Usage: pack.py rendered_folder"""
import sys, os
from PIL import Image
src = sys.argv[1]; dst = os.path.join(os.path.dirname(os.path.abspath(__file__)), "images"); os.makedirs(dst, exist_ok=True)
for n in ("window", "down"):                              # twice the size of the window as designed
    i = Image.open(os.path.join(src, n + ".png")).convert("RGBA"); b = Image.new("RGBA", i.size, (0, 0, 0, 255)); b.alpha_composite(i); b.convert("RGB").save(os.path.join(dst, n + ".jpg"), quality=91)
