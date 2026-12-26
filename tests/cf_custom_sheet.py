#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The screens tests/cf_custom_test.c wrote (DIR/*.ppm) on one page, named: cf_custom_sheet.py DIR OUT.png"""
import sys
from pathlib import Path

from PIL import Image, ImageDraw

shots = sorted(Path(sys.argv[1]).glob("*.ppm"))
if not shots:
    sys.exit("no pictures")
cols, cell, label = 6, 240, 16
rows = (len(shots) + cols - 1) // cols
sheet = Image.new("RGB", (cols * (cell + 8) + 8, rows * (cell + label + 8) + 8), (40, 40, 44))
draw = ImageDraw.Draw(sheet)
for i, path in enumerate(shots):
    x, y = 8 + i % cols * (cell + 8), 8 + i // cols * (cell + label + 8)
    draw.text((x, y), path.stem, fill=(230, 230, 230))
    sheet.paste(Image.open(path), (x, y + label))
sheet.save(sys.argv[2])
print(len(shots), "pictures")
