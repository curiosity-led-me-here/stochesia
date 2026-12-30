#!/usr/bin/env python3
"""Optional contact sheet/GIF from the offscreen API test's native PNG frames.

Requires Pillow; does not alter art or gameplay. Run after run_animation_tests.sh.
"""
import argparse
from pathlib import Path
from PIL import Image, ImageDraw

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('frames', type=Path)
args = parser.parse_args()
rows = [('death', [0, 8, 16, 24]), ('heal', [32, 40, 56, 80]),
        ('warp', [44, 68, 128, 160]), ('miss', [8, 16, 28, 32]),
        ('terrain', [0, 4, 8, 16])]
sheet = Image.new('RGB', (4*200, len(rows)*156), '#111827')
draw = ImageDraw.Draw(sheet)
for y, (effect, ticks) in enumerate(rows):
    for x, tick in enumerate(ticks):
        frame = Image.open(args.frames / f'{effect}_{tick}.png').convert('RGB')
        left = 296 if effect == 'warp' and tick >= 105 else 104
        top = 160 if effect == 'warp' and tick >= 105 else 128
        sheet.paste(frame.crop((left, top, left+192, top+128)), (x*200+4, y*156+24))
        draw.text((x*200+6, y*156+5), f'{effect} / tick {tick}', fill='white')
sheet.save(args.frames / 'review.png')
for effect in ('death', 'heal', 'warp', 'miss', 'entrance'):
    files = sorted(args.frames.glob(f'{effect}_*.png'), key=lambda p: int(p.stem.split('_')[-1]))
    frames = [Image.open(p).crop((24, 24, 504, 344)).convert('RGB') for p in files]
    ticks = [int(p.stem.split('_')[-1]) for p in files]
    durations = [max(10, round((b-a)*1000/60)) for a,b in zip(ticks, ticks[1:])] + [400]
    frames[0].save(args.frames / f'{effect}.gif', save_all=True, append_images=frames[1:],
                   duration=durations, loop=0, disposal=2)
print(args.frames / 'review.png')
