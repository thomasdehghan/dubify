#!/usr/bin/env python3
"""Draws docs/dubify/cheatsheet.png: what every key, button and knob does.
Needs Pillow and a DejaVu Sans font. Run from the repository root."""
from PIL import Image, ImageDraw, ImageFont

B = 'third_party/dubify-fonts/Bangers.ttf'
DB = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
f = lambda s: ImageFont.truetype(B, s)
tb = lambda s: ImageFont.truetype(DB, s)
WALL = (24, 19, 17); PAPER = (246, 232, 196); INK = (12, 9, 9); RED = (222, 44, 30)
GOLD = (250, 186, 0); GREEN = (28, 156, 74); GREY = (96, 84, 64)
W, H = 2200, 1560
im = Image.new('RGB', (W, H), WALL); d = ImageDraw.Draw(im)
d.text((60, 22), 'dubify', font=ImageFont.truetype('third_party/dubify-fonts/TitanOne.ttf', 104), fill=GOLD)
d.text((470, 78), 'the panel  ·  version 0.1', font=f(52), fill=PAPER)
d.rounded_rectangle([40, 190, W - 40, H - 150], radius=60, fill=(42, 36, 32), outline=GREY, width=4)

def knob(x, y, name, what, col=PAPER):
    d.ellipse([x - 48, y - 48, x + 48, y + 48], fill=INK, outline=col, width=5)
    d.line([x, y - 40, x, y - 14], fill=col, width=6)
    d.text((x, y - 92), name, font=f(34), fill=PAPER, anchor='mm')
    d.text((x, y + 78), what, font=tb(24), fill=col, anchor='mm')

def btn(x, y, name, what, col=PAPER, w=118):
    d.rounded_rectangle([x - w // 2, y - 44, x + w // 2, y + 44], radius=14, fill=INK, outline=col, width=4)
    d.text((x, y), name, font=f(32), fill=PAPER, anchor='mm')
    for i, l in enumerate(what.split('\n')):
        if l: d.text((x, y + 66 + i * 28), l, font=tb(22), fill=col, anchor='mm')

knob(180, 320, 'MASTER', 'volume'); knob(400, 320, 'SELECT', 'sweep filter', GREEN)
knob(180, 530, 'PRESETS', 'tempo', GOLD); knob(400, 530, 'ALGORITHM', 'kit', RED)
btn(140, 700, 'OCT-', 'second bank,\noctave'); btn(440, 700, 'OCT+', 'second bank,\noctave')
d.text((290, 688), 'both:', font=tb(22), fill=GOLD, anchor='mm')
d.text((290, 716), 'groovebox', font=tb(22), fill=GOLD, anchor='mm')

shot = Image.open('docs/dubify/screen.png').resize((480, 480), Image.NEAREST)
im.paste(shot, (590, 250)); d.rounded_rectangle([582, 242, 1078, 738], radius=20, outline=GREY, width=8)
d.text((834, 770), 'red: bass   gold: mids   green: highs', font=tb(24), fill=PAPER, anchor='mm')
d.text((834, 802), 'rings: the echo, one repeat each', font=tb(24), fill=PAPER, anchor='mm')

for i in range(4): knob(1290 + i * 230, 320, 'KNOB %d' % (i + 1), 'by page', GOLD)
buttons = [('FX', 'echo\npage', GOLD), ('SEL', 'filter\noff', GREEN), ('ENV', 'spring\npage', GOLD),
           ('LFO', 'machine\npage', GOLD), ('EDIT', 'mix\npage', GOLD), ('GLO', '', GREY),
           ('HOME', 'perform\npage', GOLD), ('SAVE', '', GREY), ('ARP', 'phaser', RED),
           ('SEQ', 'Big\nKnob', GREEN), ('PLAY', 'sequencer\nstart, stop', PAPER), ('REC', '', GREY)]
for i, (n, what, c) in enumerate(buttons): btn(1225 + (i % 6) * 152, 510 + (i // 6) * 170, n, what, c)

kx0, kw, ky, kh = 110, 124, 1010, 300
white = ['KILL\nLOW', 'KILL\nMID', 'KILL\nHIGH', 'THROW', 'HOLD', 'ECHO\nCUT', 'PUSH', 'CRASH'] + list('12345678')
wcol = [RED, GOLD, GREEN, PAPER, PAPER, PAPER, RED, PAPER] + [GOLD] * 8
for i, (l, c) in enumerate(zip(white, wcol)):
    x = kx0 + i * kw
    d.rounded_rectangle([x + 6, ky, x + kw - 6, ky + kh], radius=18, fill=PAPER, outline=INK, width=3)
    d.rectangle([x + 6, ky + kh - 26, x + kw - 6, ky + kh - 8], fill=c)
    ls = l.split('\n')
    for j, s in enumerate(ls):
        d.text((x + kw // 2, ky + kh - 70 - (len(ls) - 1 - j) * 36), s, font=f(34 if len(l) > 1 else 60), fill=INK, anchor='mm')
d.text((kx0 + 2 * kw, ky + kh + 34), 'tap: stays   ·   hold: lets go with the key', font=tb(26), fill=PAPER, anchor='mm')
d.text((kx0 + 6 * kw, ky + kh + 34), 'while held', font=tb(26), fill=PAPER, anchor='mm')
d.text((kx0 + 12 * kw, ky + kh + 34), 'the eight sounds of the kit', font=tb(26), fill=GOLD, anchor='mm')
black = [(0, 'ONLY\nLOW', RED), (1, 'ONLY\nMID', GOLD), (2, 'ONLY\nHIGH', GREEN), (4, 'NOTE\nVALUE', PAPER),
         (5, 'TAP\nTEMPO', PAPER), (7, 'SIREN', GOLD), (8, 'DROP', GOLD), (9, 'ZAP', GOLD), (11, 'MOTOR', GOLD),
         (12, 'BOOM', GOLD), (14, 'TONE', GOLD)]
for gap, l, c in black:
    x = kx0 + (gap + 1) * kw
    d.rounded_rectangle([x - 46, ky - 150, x + 46, ky + 60], radius=16, fill=INK, outline=c, width=4)
    ls = l.split('\n')
    for j, s in enumerate(ls):
        d.text((x, ky - 70 + j * 32 - (len(ls) - 1) * 16), s, font=f(27), fill=c, anchor='mm')

px, py = 60, H - 128
d.text((px, py), 'KNOBS 1-4:', font=f(36), fill=GOLD)
pages = ['HOME  echo send · echo time · feedback · spring send', 'FX  tone · wow · echo level · echo to spring',
         'ENV  spring decay · tone · level · phaser', 'LFO  pitch · rate · depth · machine level',
         'EDIT  machine echo · machine spring · deck level']
d.text((px + 190, py + 4), '      '.join(pages[:2]), font=tb(24), fill=PAPER)
d.text((px + 190, py + 40), '      '.join(pages[2:]), font=tb(24), fill=PAPER)
d.text((px, py + 80), 'KITS (ALGORITHM):  SIREN · DROP · ZAP · BANK · MOTOR · REED          '
       'Everything the FM-1 plays, its own tracks and Bluetooth music, runs through the desk.', font=tb(24), fill=PAPER)
im.save('docs/dubify/cheatsheet.png')
