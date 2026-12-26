#!/usr/bin/env python3
"""Draws docs/dubify/cheatsheet.png: what every key, button and knob does, in the look of
the screen: paper cards, the same two faces, nothing set small. Needs Pillow.
Run from the repository root."""
from PIL import Image, ImageDraw, ImageFont

BANGERS = 'third_party/dubify-fonts/Bangers.ttf'
TITAN = 'third_party/dubify-fonts/TitanOne.ttf'
f = lambda size: ImageFont.truetype(BANGERS, size)
def fit(text, size, width):
    """the face at this size, or as much smaller as it takes to fit the width"""
    while size > 20 and f(size).getlength(text) > width: size -= 2
    return f(size)
WALL = (24, 19, 17); PAPER = (246, 232, 196); INK = (12, 9, 9); RED = (222, 44, 30)
GOLD = (250, 186, 0); GREEN = (28, 156, 74); SPLAT = (96, 84, 64); RED_D = (98, 22, 16)
GOLD_D = (112, 82, 6); GREEN_D = (14, 68, 34)
W, H, M = 2400, 1700, 60
im = Image.new('RGB', (W, H), WALL); d = ImageDraw.Draw(im)

# the wall: a few splashes of paint, as on the screen
for x, y, r, c in ((120, 90, 150, RED_D), (2260, 1600, 190, GREEN_D), (2180, 120, 120, GOLD_D), (140, 1640, 150, GOLD_D)):
    d.ellipse([x - r, y - r * 2 // 3, x + r, y + r * 2 // 3], fill=c)

def comic(x, y, text, font, fill, anchor='la', stroke=6):
    d.text((x, y), text, font=font, fill=fill, anchor=anchor, stroke_width=stroke, stroke_fill=INK)

def card(x, y, w, h, lean=6):
    """a sheet of paper stuck to the wall, a little crooked, inked round the edge"""
    quad = [(x + lean, y), (x + w, y + lean // 2), (x + w - lean, y + h), (x, y + h - lean // 2)]
    d.polygon([(px + 8, py + 10) for px, py in quad], fill=INK)
    d.polygon(quad, fill=PAPER)
    d.line(quad + [quad[0]], fill=INK, width=7, joint='curve')

# ---- the name
comic(M, 24, 'dubify', ImageFont.truetype(TITAN, 190), GOLD, stroke=10)
comic(760, 60, 'CHEAT SHEET', f(120), PAPER)
comic(764, 196, '0.1 BETA  ·  M-VAVE FM-1', f(64), GOLD, stroke=5)

# ---- the screen and how to read it
shot = Image.open('docs/dubify/screen.png').convert('RGB').resize((300, 300), Image.NEAREST)
sx, sy = W - M - 300, 30
d.rectangle([sx - 10, sy - 10, sx + 310, sy + 310], fill=INK)
im.paste(shot, (sx, sy))
for i, (text, col) in enumerate((('RED: BASS', RED), ('GOLD: MIDS', GOLD), ('GREEN: HIGHS', GREEN), ('STRIPES: THE ECHO', PAPER))):
    comic(sx - 40, 34 + i * 74, text, f(64), col, anchor='ra', stroke=5)

# ---- the five knob pages, as the screen shows them, and the rest of the panel
pages = [('HOME', 'PERFORM', ['ECHO SEND', 'ECHO TIME', 'FEEDBACK', 'SPRING SEND']),
         ('FX', 'ECHO', ['TONE', 'WOBBLE', 'LEVEL', 'TO SPRING']),
         ('ENV', 'SPRING', ['DECAY', 'TONE', 'LEVEL', 'PHASER DEPTH']),
         ('LFO', 'MACHINE', ['PITCH', 'RATE', 'DEPTH', 'LEVEL']),
         ('EDIT', 'MIX', ['MACHINE ECHO', 'MACHINE SPRING', 'MUSIC LEVEL', 'DRIVE'])]
cw, ch, gap, cy = 366, 530, 17, 500
comic(M, 346, 'KNOBS 1 TO 4: PRESS A PAGE BUTTON, THE SCREEN SHOWS THE SAME CARD', f(64), PAPER, stroke=5)
for i, (button, title, knobs) in enumerate(pages):
    x = M + i * (cw + gap)
    card(x, cy, cw, ch)
    d.rounded_rectangle([x + 20, cy - 66, x + 20 + 150, cy + 6], radius=14, fill=INK, outline=PAPER, width=4)
    d.text((x + 95, cy - 30), button, font=f(56), fill=PAPER, anchor='mm')
    d.text((x + cw // 2, cy + 14), title, font=f(80), fill=RED, anchor='ma')
    d.rectangle([x + 26, cy + 108, x + cw - 26, cy + 115], fill=INK)
    for k, name in enumerate(knobs):
        y = cy + 124 + k * 100
        d.text((x + 28, y), str(k + 1), font=f(84), fill=RED)
        d.text((x + 84, y + 48), name, font=fit(name, 50, cw - 84 - 26), fill=INK, anchor='lm')

x = M + 5 * (cw + gap)
card(x, cy, cw, ch)
d.text((x + cw // 2, cy + 14), 'PANEL', font=f(80), fill=RED, anchor='ma')
d.rectangle([x + 26, cy + 108, x + cw - 26, cy + 115], fill=INK)
panel = [('MASTER', 'VOLUME'), ('GLO', 'CLEAN: ALL FX OFF'), ('SELECT', 'FILTER'), ('SEL', 'FILTER OFF'), ('SEQ', 'FILTER IN STEPS'),
         ('PRESETS', 'TEMPO'), ('ALGORITHM', '16 STUDIOS'), ('ARP', 'PHASER ON, OFF'), ('PLAY', 'START, STOP'), ('OCT- OCT+', 'SOUNDS 1-8, 9-16')]
for k, (name, what) in enumerate(panel):
    y = cy + 120 + k * 40
    d.text((x + 28, y), name, font=f(40), fill=RED)
    d.text((x + cw - 28, y), what, font=f(40), fill=INK, anchor='ra')

# ---- the keys
kx, kw, ky, kh = M, (W - 2 * M) // 16, 1290, 300
comic(M, 1068, 'THE KEYS', f(64), PAPER, stroke=5)
white = [('KILL', 'LOW', RED), ('KILL', 'MID', GOLD), ('KILL', 'HIGH', GREEN), ('THROW', '', PAPER), ('HOLD', '', PAPER),
         ('ECHO', 'CUT', PAPER), ('PUSH', '', RED), ('CRASH', '', PAPER)]
for i in range(16):
    x = kx + i * kw
    d.rounded_rectangle([x + 5, ky, x + kw - 5, ky + kh], radius=18, fill=PAPER, outline=INK, width=5)
    if i < 8:
        a, b, col = white[i]
        d.rectangle([x + 8, ky + kh - 34, x + kw - 8, ky + kh - 8], fill=col if col != PAPER else SPLAT)
        if b:
            d.text((x + kw // 2, ky + 150), a, font=fit(a, 54, kw - 30), fill=INK, anchor='mm')
            d.text((x + kw // 2, ky + 208), b, font=fit(b, 54, kw - 30), fill=INK, anchor='mm')
        else:
            d.text((x + kw // 2, ky + 190), a, font=fit(a, 54, kw - 30), fill=INK, anchor='mm')
    else:
        d.rectangle([x + 8, ky + kh - 34, x + kw - 8, ky + kh - 8], fill=GOLD)
        d.text((x + kw // 2, ky + 180), str(i - 7), font=f(110), fill=INK, anchor='mm')
black = [(0, 'ONLY', 'LOW', RED), (1, 'ONLY', 'MID', GOLD), (2, 'ONLY', 'HIGH', GREEN), (4, 'NOTE', 'VALUE', PAPER),
         (5, 'TAP', 'TEMPO', PAPER), (7, 'SIREN', '', GOLD), (8, 'DROP', '', GOLD), (9, 'ZAP', '', GOLD),
         (11, 'MOTOR', '', GOLD), (12, 'BOOM', '', GOLD), (14, 'TONE', '', GOLD)]
for slot, a, b, col in black:
    x = kx + (slot + 1) * kw
    d.rounded_rectangle([x - 54, ky - 150, x + 54, ky + 96], radius=16, fill=INK, outline=col, width=5)
    if b:
        d.text((x, ky - 62), a, font=fit(a, 42, 88), fill=col, anchor='mm')
        d.text((x, ky - 14), b, font=fit(b, 42, 88), fill=col, anchor='mm')
    else:
        d.text((x, ky - 38), a, font=fit(a, 42, 88), fill=col, anchor='mm')
ly = ky + kh + 46
comic(kx + kw * 3 // 2, ly, 'KILLS AND HOLD: TAP STAYS, HOLD LETS GO', f(46), PAPER, anchor='lm', stroke=4)
comic(kx + 12 * kw, ly, 'EIGHT SOUNDS OF THE STUDIO · OCT+: EIGHT MORE', f(46), GOLD, anchor='mm', stroke=4)
comic(W - M, 1100, '16 STUDIOS: TURN ALGORITHM', f(56), GOLD, anchor='rm', stroke=5)
im.save('docs/dubify/cheatsheet.png')
