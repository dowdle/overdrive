#!/usr/bin/env python3
"""tools/sheet.py OUT.png PICTURE... : pictures side by side, three in a row, twice as large"""
import sys
from PIL import Image
f = sys.argv[2:]; c = min(3, len(f)); o = Image.new('RGB', (c * 644, (len(f) + c - 1) // c * 484), (90, 90, 90))
for i, n in enumerate(f): o.paste(Image.open(n).convert('RGB').resize((640, 480), 0), (i % c * 644, i // c * 484))
o.save(sys.argv[1])
