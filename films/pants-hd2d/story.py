#!/usr/bin/env python3
"""PANTS HD-2D director: 56-shot storyboard -> camera.json + film.json.

Reads voice/words.json (158 tokens) and the 34 transcript lines to cut every shot on a word boundary.
Each shot: zone (set), camera (keys set up from aim point / half width / fov / height + a move),
cast present (position + walk path + clips + face), and the Godot FX cues live in godot-pants/zones_pants.gd.

USAGE: python3 story.py            (writes camera.json and film.json next to this file)
"""
import json, math, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TRANSCRIPT = '/data/user/0/ai.antigem/files/home/.antigem/uploads/a1ad77defd8c4a79/Hady Raie N96bdtbmf Transcript.txt'
END = 60.96
FPS = 30
ASPECT = 9.0 / 16.0

# ---------------------------------------------------------------- voice + lines
words = json.load(open(os.path.join(HERE, 'voice', 'words.json')))['words']
txt = open(TRANSCRIPT, encoding='utf-8').read()
lines = [m.group(1).strip() for m in re.finditer(r'\d+:\d+\.\d+ --> \d+:\d+\.\d+\]\s*(.+)', txt)]
assert len(lines) == 34 and len(words) == 158, (len(lines), len(words))
LWORD = []  # (first_word_index, last_word_index) per line, 0-based inclusive
k = 0
for ln in lines:
    n = len(ln.split())
    LWORD.append((k, k + n - 1))
    k += n
assert k == 158
# sanity: the tokens belong to their lines
for li, ln in enumerate(lines):
    toks = ln.split()
    for j, t in enumerate(toks):
        if words[LWORD[li][0] + j]['word'] != t:
            print('WARN line', li + 1, 'token', j, t, '!=', words[LWORD[li][0] + j]['word'], file=sys.stderr)


def wtime(i):
    return words[i]['start']


# line -> who speaks it (for the cartoon lips) and the split words per shot
SPEAKER = {
    1: 'richard_house', 2: 'richard_house', 3: 'wife_house', 4: 'richard_past', 5: 'richard_past',
    6: 'richard_yard', 7: 'richard_house', 8: 'richard_past', 9: 'richard_past', 10: 'richard_dairy',
    11: 'richard_past', 12: 'richard_past', 13: 'richard_dairy', 14: 'clerk_office', 15: 'clerk_office',
    16: 'sprayer_field', 17: 'sprayer_field', 18: 'richard_field', 19: 'sprayer_field', 20: 'richard_field',
    21: 'richard_yard', 22: 'richard_house', 23: 'richard_house', 24: 'richard_house', 25: 'richard_house',
    26: 'richard_house', 27: 'richard_house', 28: 'richard_past', 29: 'richard_past', 30: 'richard_past',
    31: 'richard_store', 32: 'richard_store', 33: 'richard_past', 34: 'neighbour_past',
}

# ---------------------------------------------------------------- cast
CAST = {
    'richard_house':   ('cast/richard.json', 240),
    'wife_house':      ('cast/wife.json', 240),
    'richard_yard':    ('cast/richard.json', 270),
    'richard_past':    ('cast/richard.json', 300),
    'neighbour_past':  ('cast/neighbour.json', 300),
    'farmer_a':        ('cast/sprayer.json', 300),
    'richard_dairy':   ('cast/richard.json', 330),
    'neighbour_dairy': ('cast/neighbour.json', 330),
    'clerk_office':    ('cast/clerk.json', 360),
    'richard_office':  ('cast/richard.json', 360),
    'neighbour_office': ('cast/neighbour.json', 360),
    'sprayer_field':   ('cast/sprayer.json', 390),
    'richard_field':   ('cast/richard.json', 390),
    'sprayer_dusk':    ('cast/sprayer.json', 450),
    'richard_dusk':    ('cast/richard.json', 450),
    'richard_store':   ('cast/richard.json', 420),
    'clerk_store':     ('cast/clerk.json', 420),
}


# ---------------------------------------------------------------- helpers for the shot table
def K(**kw):
    return kw


def clip(name, dt, params=None, hold=None, out=8):
    c = {'name': name, 'dt': dt, 'params': params or {}, 'out': out}
    if hold is not None:
        c['hold'] = hold
    return c


def walk(path, dt=0.0, pace=2.2, gait='walk', face=None, exact=False):
    """path: list of (dx, z) relative to the zone centre, starting where the actor stands in this shot."""
    return {'path': path, 'dt': dt, 'pace': pace, 'gait': gait, 'face': face, 'exact': exact}


def A(cid, dx, z, ry=0, face=None, clips=None, walk_=None, look=None):
    return {'id': cid, 'dx': dx, 'z': z, 'ry': ry, 'face': face, 'clips': clips or [], 'walk': walk_, 'look': look}


# face = (eyes, brow, mouth)
WF = ('wide', 'up', 'o')        # shock
OPEN = ('open', 'down', 'flat')
WORRY = ('open', 'worried', 'frown')
CALM = ('half', 'down', 'smirk')
GLAD = ('arc', 'up', 'smile')
GRIN = ('arc', 'up', 'crescent')
ANGRY = ('angry', 'knit', 'grid')
SIDE = ('half', 'up', 'flat')

# ---------------------------------------------------------------- the 56 shots
# cam: tx (aim x), ty (aim y), fov, cy (camera height), hw (half width at depth za), za (aim plane depth)
#      k0 / k1 overrides: dscale (distance factor), dx (side shift), dy, tdx (aim x shift), tdy (aim y shift), df (fov add),
#      roll, shake
SHOTS = [
    # ---------------- L1: بنطلون انفجر جوه البيت
    dict(line=1, w=(0, 1), zone=240,
         cam=dict(tx=240.05, ty=2.8, fov=36, cy=3.0, hw=2.35, za=0.6, k0=K(dscale=1.14, df=1.5), k1=K(dscale=1.0)),
         cast=[A('richard_house', -0.62, 0.6, 8, face=WF, clips=[clip('shock_pop', 0.28, {'body': True, 'eyes': 'wide'}, out=4), clip('react', 0.40, {'kind': 'recoil', 'hold': 14}, out=6)]),
               A('wife_house', 0.12, 0.8, -10, face=WF, clips=[clip('shock_pop', 0.32, {'body': True, 'eyes': 'wide'}, out=4), clip('react', 0.46, {'kind': 'recoil', 'hold': 14}, out=6)])]),
    # L1: انفجر جوه البيت - insert on the trousers + flash
    dict(line=1, w=(2, 3), zone=240,
         cam=dict(tx=240.65, ty=3.35, fov=33, cy=2.8, hw=1.55, za=-4.3, k0=K(dscale=1.10), k1=K(dscale=0.92, roll=-1.5), shake=1.2),
         cast=[]),
    # ---------------- L2: وصاحبه بكل هدوء رماه من الشباك
    dict(line=2, w=(4, 6), zone=240,
         cam=dict(tx=240.2, ty=2.85, fov=36, cy=3.0, hw=2.4, za=0.6, k0=K(dscale=1.1, tdx=-0.3), k1=K(dscale=1.0, tdx=1.0)),
         cast=[A('richard_house', -0.6, 0.6, 20, face=OPEN,
                 walk_=walk([(-0.6, 0.6), (0.4, 0.5), (1.45, 0.35)], dt=0.02, pace=2.6)),
               A('wife_house', 0.15, 0.95, -14, face=SIDE, clips=[clip('head_turn', 0.12, {'yaw': 38}, out=6)])]),
    # L2: رماه من الشباك
    dict(line=2, w=(7, 9), zone=240,
         cam=dict(tx=241.55, ty=2.85, fov=34, cy=3.05, hw=1.9, za=0.4, k0=K(dscale=1.1), k1=K(dscale=1.0)),
         cast=[A('richard_house', 1.85, 0.3, -48, face=CALM,
                 clips=[clip('shrug', 0.10, {'hold': 8}, hold=0.25, out=6), clip('wave', 0.55, {'side': 'R', 'hold': 3, 'down': True}, out=6)]),
               A('wife_house', 0.55, 0.95, -18, face=('open', 'up', 'flat'),
                 clips=[clip('akimbo', 0.15, {'side': 'both'}, out=6)])]),
    # ---------------- L3: والمصيبة إنه ما كانش لوحده
    dict(line=3, w=(10, 12), zone=240,
         cam=dict(tx=240.62, ty=2.85, fov=32, cy=3.0, hw=1.35, za=0.9, k0=K(dx=-0.5, dscale=1.06), k1=K(dx=0.5, dscale=1.0)),
         cast=[A('wife_house', 0.62, 0.9, -16, face=('wide', 'up', 'o'),
                 clips=[clip('point', 0.06, {'side': 'L'}, hold=0.5, out=6)])]),
    # L3: what else is on the chair
    dict(line=3, w=(13, 14), zone=240,
         cam=dict(tx=240.3, ty=2.7, fov=38, cy=3.2, hw=2.9, za=0.6, k0=K(dscale=0.94, dx=-0.3), k1=K(dscale=1.06, dx=0.3)),
         cast=[A('richard_house', -0.7, 0.65, 26, face=WF,
                 clips=[clip('shock_pop', 0.20, {'body': True, 'eyes': 'wide'}, out=4), clip('react', 0.30, {'kind': 'recoil', 'hold': 16}, out=6)]),
               A('wife_house', 0.7, 0.85, -26, face=WF, clips=[clip('akimbo', 0.20, {'side': 'both'}, out=6)])]),
    # ---------------- L4: فلاحين تانيين هدومهم بقت تولع فيهم فجأة
    dict(line=4, w=(15, 17), zone=300,
         cam=dict(tx=299.7, ty=2.6, fov=40, cy=2.7, hw=3.0, za=0.5, k0=K(dscale=1.08, tdx=-0.2), k1=K(dscale=1.0, tdx=0.5)),
         cast=[A('richard_past', -1.7, 0.2, 0, face=OPEN, walk_=walk([(-1.7, 0.2), (-1.3, 0.0), (-0.4, -0.1)], dt=0.02, pace=2.1)),
               A('neighbour_past', -0.4, 0.4, 0, face=OPEN, walk_=walk([(-0.4, 0.4), (0.0, 0.2), (0.9, 0.1)], dt=0.02, pace=2.0)),
               A('farmer_a', 0.6, 0.5, 0, face=OPEN, walk_=walk([(0.6, 0.5), (1.0, 0.4), (1.7, 0.35)], dt=0.02, pace=2.2))]),
    # L4: suddenly it catches fire
    dict(line=4, w=(18, 21), zone=300,
         cam=dict(tx=300.1, ty=2.75, fov=33, cy=2.9, hw=1.8, za=0.45, k0=K(dscale=1.12), k1=K(dscale=0.96), shake=1.6),
         cast=[A('farmer_a', 0.85, 0.5, 22, face=('wide', 'up', 'wide'),
                 clips=[clip('shock_jump', 0.42, {'height': 0.32, 'arms': True}, hold=0.05, out=5), clip('react', 0.56, {'kind': 'recoil', 'hold': 18}, out=6)]),
               A('richard_past', -0.95, 0.15, 24, face=WF,
                 clips=[clip('shock_pop', 0.50, {'body': True, 'eyes': 'wide'}, out=4), clip('react', 0.62, {'kind': 'recoil', 'hold': 16}, out=6)])]),
    # ---------------- L5: ناس بنطلوناتها ولعت وهي لابساها
    dict(line=5, w=(22, 24), zone=300,
         cam=dict(tx=300.1, ty=2.5, fov=38, cy=2.9, hw=2.4, za=0.5, k0=K(dscale=1.05, tdx=-0.5), k1=K(dscale=1.0, tdx=1.1), shake=1.0),
         cast=[A('farmer_a', -0.7, 0.5, 0, face=('wide', 'up', 'wide'),
                 walk_=walk([(-0.7, 0.5), (0.2, 0.45), (1.0, 0.4), (2.0, 0.4)], dt=0.0, pace=3.4, gait='run'))]),
    # L5: the others react
    dict(line=5, w=(25, 26), zone=300,
         cam=dict(tx=299.45, ty=2.8, fov=34, cy=3.0, hw=1.7, za=0.5, k0=K(dscale=1.08), k1=K(dscale=1.0), shake=0.8),
         cast=[A('richard_past', -0.5, 0.5, 12, face=('open', 'worried', 'flat'),
                 clips=[clip('hand_to_temple', 0.05, {'side': 'R', 'hold': 16, 'down': True}, out=4), clip('shrug', 0.62, {'hold': 6}, out=6)]),
               A('neighbour_past', 0.5, 0.55, -12, face=SIDE, clips=[clip('shrug', 0.28, {'hold': 8}, out=6)])]),
    # ---------------- L6: وبنطلون بدأ يدخن وهو متعلق على حبل الغسيل
    dict(line=6, w=(27, 30), zone=270,
         cam=dict(tx=269.3, ty=2.9, fov=38, cy=3.0, hw=2.8, za=0.4, k0=K(dscale=1.12), k1=K(dscale=1.0)),
         cast=[A('richard_yard', -1.5, 0.25, 28, face=('open', 'up', 'flat'),
                 clips=[clip('point', 0.12, {'side': 'R', 'dir': [0.6, 0.5, 0.1]}, hold=0.55, out=6)])]),
    # L6: close on the smoking trousers
    dict(line=6, w=(31, 34), zone=270,
         cam=dict(tx=267.95, ty=2.95, fov=33, cy=2.7, hw=1.4, za=-1.8, k0=K(dscale=1.12), k1=K(dscale=0.93), shake=0.6),
         cast=[]),
    # ---------------- L7: طب إيه اللي يخلي قماش عادي يعمل كده
    dict(line=7, w=(35, 38), zone=240,
         cam=dict(tx=239.42, ty=2.9, fov=32, cy=3.1, hw=1.45, za=0.6, k0=K(dx=-0.45, dscale=1.05), k1=K(dx=0.45, dscale=1.0)),
         cast=[A('richard_house', -0.55, 0.6, 12, face=('open', 'worried', 'frown'),
                 clips=[clip('hand_to_temple', 0.05, {'side': 'R', 'hold': 18, 'down': True}, out=4), clip('shrug', 0.55, {'hold': 8}, out=6)])]),
    # L7: turns to the wife
    dict(line=7, w=(39, 42), zone=240,
         cam=dict(tx=240.32, ty=2.85, fov=34, cy=3.05, hw=1.95, za=0.7, k0=K(dscale=1.1), k1=K(dscale=1.0)),
         cast=[A('richard_house', -0.55, 0.65, 26, face=('open', 'up', 'flat'),
                 clips=[clip('shrug', 0.05, {'hold': 8}, out=6), clip('talk_hands', 0.40, {'dur': 0.85, 'side': 'R'}, out=6)]),
               A('wife_house', 0.7, 0.82, -24, face=SIDE, clips=[clip('akimbo', 0.12, {'side': 'both'}, out=6), clip('head_turn', 0.40, {'yaw': -30}, out=6)])]),
    # ---------------- L8: الشمس؟ ولا عين وصابتهم؟
    dict(line=8, w=(43, 44), zone=300,
         cam=dict(tx=299.2, ty=4.4, fov=44, cy=0.85, hw=3.0, za=0.5, k0=K(tdy=0.75, dscale=1.02), k1=K(tdy=-0.75, dscale=1.0), shake=0.4),
         cast=[]),
    dict(line=8, w=(45, 46), zone=300,
         cam=dict(tx=299.5, ty=2.9, fov=33, cy=3.05, hw=1.55, za=0.55, k0=K(dscale=1.1), k1=K(dscale=1.0), shake=1.2),
         cast=[A('richard_past', -0.5, 0.55, 14, face=('open', 'worried', 'frown'),
                 clips=[clip('head_turn', 0.25, {'yaw': -42}, out=6), clip('react', 0.62, {'kind': 'slump', 'hold': 14}, out=6)]),
               A('neighbour_past', 0.5, 0.6, -14, face=('half', 'worried', 'flat'), clips=[clip('akimbo', 0.15, {'side': 'both'}, out=6)])]),
    # ---------------- L9: الحكاية بدأت بزهرة صفرا شكلها بريء جدًا
    dict(line=9, w=(47, 50), zone=300,
         cam=dict(tx=299.55, ty=0.9, fov=31, cy=0.85, hw=0.9, za=2.1, k0=K(dscale=1.06), k1=K(dscale=0.86)),
         cast=[]),
    # L9: looks closely
    dict(line=9, w=(51, 53), zone=300,
         cam=dict(tx=299.05, ty=1.85, fov=32, cy=1.75, hw=1.5, za=1.45, k0=K(dscale=1.08), k1=K(dscale=0.97)),
         cast=[A('richard_past', -1.0, 1.45, 26, face=('open', 'up', 'smile'),
                 clips=[clip('lean_over', 0.08, {'deg': 24}, hold=0.45, out=6)])]),
    # ---------------- L10: بس الزهرة دي كانت بتسمم البقر
    dict(line=10, w=(54, 56), zone=330,
         cam=dict(tx=329.55, ty=2.05, fov=36, cy=2.75, hw=2.45, za=0.5, k0=K(dscale=1.08), k1=K(dscale=1.0)),
         cast=[A('richard_dairy', 0.9, 0.35, -28, face=('wide', 'worried', 'o'), clips=[clip('akimbo', 0.12, {'side': 'both'}, out=6)])]),
    # L10: worried two-shot
    dict(line=10, w=(57, 59), zone=330,
         cam=dict(tx=329.9, ty=2.9, fov=34, cy=3.05, hw=1.75, za=0.6, k0=K(dscale=1.12), k1=K(dscale=1.0)),
         cast=[A('richard_dairy', -0.45, 0.55, 18, face=WORRY, clips=[clip('react', 0.30, {'kind': 'slump', 'hold': 16}, out=6)]),
               A('neighbour_dairy', 0.5, 0.6, -18, face=('half', 'worried', 'flat'), clips=[clip('hand_to_temple', 0.20, {'side': 'R', 'hold': 20, 'down': True}, out=4)])]),
    # ---------------- L11: المراعي اتملت منها
    dict(line=11, w=(60, 62), zone=300,
         cam=dict(tx=300.0, ty=2.4, fov=42, cy=2.6, hw=3.4, za=0.5, k0=K(dscale=1.0), k1=K(dscale=1.0, dy=1.8, tdy=-1.0)),
         cast=[A('richard_past', -1.2, -0.9, 8, face=('open', 'up', 'flat'), clips=[clip('akimbo', 0.1, {'side': 'both'}, out=6)]),
               A('neighbour_past', 0.5, -0.8, -8, face=('open', 'up', 'flat'), clips=[clip('akimbo', 0.1, {'side': 'both'}, out=6)])]),
    # ---------------- L12: والفلاحين بقوا هيتجننوا
    dict(line=12, w=(63, 65), zone=300,
         cam=dict(tx=299.85, ty=2.8, fov=34, cy=3.0, hw=1.8, za=0.6, k0=K(dscale=1.1), k1=K(dscale=0.97), shake=1.4),
         cast=[A('richard_past', -0.5, 0.55, 10, face=('wide', 'worried', 'o'),
                 clips=[clip('shock_pop', 0.08, {'body': True, 'eyes': 'wide'}, out=4), clip('hand_to_temple', 0.14, {'side': 'R', 'hold': 14, 'down': True}, out=4), clip('akimbo', 0.80, {'side': 'both'}, out=6)]),
               A('neighbour_past', 0.55, 0.6, -10, face=('wide', 'up', 'o'),
                 clips=[clip('shock_pop', 0.10, {'body': True, 'eyes': 'wide'}, out=4), clip('akimbo', 0.16, {'side': 'both'}, out=6)])]),
    # ---------------- L13: ما هو أكل عيشهم كله من اللبن
    dict(line=13, w=(66, 69), zone=330,
         cam=dict(tx=330.6, ty=1.6, fov=32, cy=1.5, hw=1.7, za=-1.5, k0=K(dx=-0.45, dscale=1.04), k1=K(dx=0.35, dscale=1.0)),
         cast=[A('richard_dairy', 1.4, -1.25, -20, face=('sad', 'worried', 'flat'), clips=[clip('akimbo', 0.1, {'side': 'both'}, out=6)])]),
    # L13: the churns mean everything
    dict(line=13, w=(70, 72), zone=330,
         cam=dict(tx=330.05, ty=2.7, fov=33, cy=3.0, hw=1.55, za=0.45, k0=K(dscale=1.12), k1=K(dscale=1.0)),
         cast=[A('richard_dairy', -0.55, 0.5, 14, face=('sad', 'worried', 'frown'),
                 clips=[clip('hand_to_temple', 0.05, {'side': 'R', 'hold': 18, 'down': True}, out=4), clip('react', 0.52, {'kind': 'slump', 'hold': 20}, out=6)]),
               A('neighbour_dairy', 0.55, 0.6, -14, face=SIDE, clips=[clip('akimbo', 0.1, {'side': 'both'}, out=6)])]),
    # ---------------- L14: فالحكومة قالت لهم: ولا يهمكوا
    dict(line=14, w=(73, 75), zone=360,
         cam=dict(tx=360.0, ty=2.95, fov=36, cy=3.2, hw=2.2, za=0.6, k0=K(dscale=1.1), k1=K(dscale=1.0)),
         cast=[A('richard_office', -0.75, 0.55, 120, face=OPEN),
               A('neighbour_office', 0.7, 0.6, -120, face=OPEN),
               A('clerk_office', 0.0, -3.15, 0, face=('smug', 'up', 'smile'),
                 clips=[clip('talk_hands', 0.08, {'dur': 0.8, 'side': 'R'}, out=6), clip('point', 0.42, {'side': 'L', 'dir': [-0.5, 0.3, 0.2]}, hold=0.4, out=6)])]),
    # L14: dismissive wave
    dict(line=14, w=(76, 77), zone=360,
         cam=dict(tx=360.0, ty=2.9, fov=32, cy=3.0, hw=1.28, za=-3.15, k0=K(dscale=1.15), k1=K(dscale=0.98), shake=0.5),
         cast=[A('clerk_office', 0.0, -3.15, 0, face=('smug', 'up', 'smile'),
                 clips=[clip('wave', 0.05, {'side': 'R', 'hold': 2, 'down': True}, out=6), clip('shrug', 0.38, {'hold': 6}, out=6)])]),
    # ---------------- L15: عندنا الحل
    dict(line=15, w=(78, 79), zone=360,
         cam=dict(tx=360.0, ty=2.8, fov=32, cy=2.5, hw=1.35, za=-3.15, k0=K(dscale=1.1), k1=K(dscale=0.95)),
         cast=[A('clerk_office', 0.0, -3.15, 0, face=('smug', 'up', 'smile'),
                 clips=[clip('raise_prop', 0.05, {'side': 'R', 'to': 'up', 'frames': 6}, hold=0.45, out=6), clip('talk_hands', 0.40, {'dur': 0.5, 'side': 'L'}, out=6)])]),
    # ---------------- L16: رشوا المبيد ده
    dict(line=16, w=(80, 82), zone=390,
         cam=dict(tx=390.2, ty=2.4, fov=38, cy=2.9, hw=2.7, za=0.6, k0=K(dscale=1.1, dx=-0.3), k1=K(dscale=1.0, dx=0.4)),
         cast=[A('sprayer_field', -0.6, 0.4, 25, face=('open', 'down', 'flat'),
                 clips=[clip('talk_hands', 0.05, {'dur': 0.85, 'side': 'R'}, out=6), clip('point', 0.52, {'side': 'R', 'dir': [0.8, 0.1, 0.2]}, hold=0.35, out=6)]),
               A('richard_field', -1.5, 0.5, 20, face=('open', 'up', 'flat'), clips=[clip('akimbo', 0.1, {'side': 'both'}, out=6)])]),
    # ---------------- L17: والزهرة هتختفي
    dict(line=17, w=(83, 84), zone=390,
         cam=dict(tx=389.7, ty=2.2, fov=35, cy=2.6, hw=2.0, za=0.6, k0=K(tdy=-0.1), k1=K(tdy=-1.3), shake=0.5),
         cast=[]),
    # ---------------- L18: وفعلاً رشوا بذمة وضمير من الصبح لليل
    dict(line=18, w=(85, 88), zone=390,
         cam=dict(tx=390.0, ty=2.6, fov=39, cy=2.9, hw=2.9, za=0.5, k0=K(dscale=1.04, tdx=-0.4), k1=K(dscale=1.0, tdx=0.4)),
         cast=[A('sprayer_field', -1.4, 0.5, 30, face=('open', 'up', 'flat'),
                 walk_=walk([(-2.1, 0.5), (-1.4, 0.5), (0.2, 0.45)], dt=0.02, pace=1.9),
                 clips=[clip('talk_hands', 0.30, {'dur': 0.7, 'side': 'R'}, out=6)]),
               A('richard_field', 0.9, 0.7, -25, face=('open', 'down', 'flat'),
                 walk_=walk([(0.2, 0.72), (1.45, 0.7)], dt=0.02, pace=1.8))]),
    # L18: night falls on the spraying
    dict(line=18, w=(89, 91), zone=450,
         cam=dict(tx=450.2, ty=2.6, fov=38, cy=2.8, hw=2.8, za=0.5, k0=K(dscale=1.05, tdx=-0.3), k1=K(dscale=1.0, tdx=0.5)),
         cast=[A('richard_dusk', -0.6, 0.5, 15, face=('open', 'up', 'flat'),
                 clips=[clip('talk_hands', 0.08, {'dur': 0.9, 'side': 'R'}, out=6)]),
               A('sprayer_dusk', 0.25, 0.6, -15, face=('open', 'down', 'flat'),
                 walk_=walk([(-0.15, 0.6), (0.45, 0.55)], dt=0.02, pace=1.8),
                 clips=[clip('point', 0.35, {'side': 'R', 'dir': [0.7, 0.2, 0.1]}, hold=0.5, out=6)])]),
    # ---------------- L19: والرزاز كان بينزل على الزرع
    dict(line=19, w=(92, 94), zone=390,
         cam=dict(tx=389.8, ty=1.2, fov=33, cy=1.0, hw=1.8, za=0.8, k0=K(dx=-0.5, dscale=1.04), k1=K(dx=0.5, dscale=1.0)),
         cast=[]),
    dict(line=19, w=(95, 96), zone=390,
         cam=dict(tx=390.6, ty=0.9, fov=31, cy=0.7, hw=1.2, za=1.2, k0=K(tdy=-0.15, dscale=1.05), k1=K(tdy=0.8, dscale=0.95)),
         cast=[]),
    # ---------------- L20: وعلى البناطيل
    dict(line=20, w=(97, 98), zone=390,
         cam=dict(tx=390.4, ty=1.6, fov=32, cy=1.3, hw=1.5, za=0.6, k0=K(dscale=1.1), k1=K(dscale=1.0), shake=0.5),
         cast=[A('richard_field', 0.4, 0.5, -20, face=WORRY,
                 clips=[clip('lean_over', 0.08, {'deg': 16}, hold=0.4, out=6), clip('react', 0.58, {'kind': 'jolt', 'hold': 10}, out=6)])]),
    # ---------------- L21: المية اللي في المبيد كانت بتتبخر
    dict(line=21, w=(99, 101), zone=270,
         cam=dict(tx=267.95, ty=2.85, fov=33, cy=2.7, hw=1.4, za=-1.8, k0=K(dscale=1.12), k1=K(dscale=0.94), shake=0.4),
         cast=[]),
    dict(line=21, w=(102, 104), zone=270,
         cam=dict(tx=269.3, ty=2.9, fov=34, cy=3.05, hw=1.95, za=0.4, k0=K(dscale=1.1), k1=K(dscale=1.0)),
         cast=[A('richard_yard', 0.2, 0.4, -12, face=('open', 'up', 'flat'),
                 clips=[clip('hand_to_temple', 0.05, {'side': 'R', 'hold': 16, 'down': True}, out=4)])]),
    # ---------------- L22: وتسيب وراها مادة مستخبية جوه خيوط القماش
    dict(line=22, w=(105, 108), zone=240,
         cam=dict(tx=239.15, ty=2.2, fov=34, cy=2.8, hw=2.2, za=-0.6, k0=K(dx=-0.45, dscale=1.04), k1=K(dx=0.45, dscale=1.0)),
         cast=[A('richard_house', -0.2, 0.9, 15, face=WORRY, clips=[clip('lean_over', 0.1, {'deg': 18}, hold=0.5, out=6)]),
               A('wife_house', 0.55, 1.0, -20, face=('wide', 'up', 'frown'), clips=[clip('akimbo', 0.12, {'side': 'both'}, out=6)])]),
    # L22: macro on the cloth
    dict(line=22, w=(109, 111), zone=240,
         cam=dict(tx=238.85, ty=1.62, fov=30, cy=2.05, hw=0.88, za=-2.0, k0=K(dscale=1.12), k1=K(dscale=0.92), shake=0.3),
         cast=[]),
    # ---------------- L23: المادة دي بتدي أكسجين للنار
    dict(line=23, w=(112, 114), zone=240,
         cam=dict(tx=238.85, ty=1.95, fov=30, cy=2.15, hw=1.02, za=-2.0, k0=K(tdy=-0.4, dscale=1.04), k1=K(tdy=0.55, dscale=1.0)),
         cast=[]),
    dict(line=23, w=(115, 116), zone=240,
         cam=dict(tx=239.6, ty=2.7, fov=33, cy=3.0, hw=1.6, za=0.8, k0=K(dscale=1.1), k1=K(dscale=1.0)),
         cast=[A('richard_house', -0.45, 0.8, 18, face=WF, clips=[clip('point', 0.05, {'side': 'L', 'dir': [-0.6, 0.1, 0.1]}, hold=0.4, out=6)]),
               A('wife_house', 0.5, 0.85, -18, face=WF, clips=[clip('akimbo', 0.12, {'side': 'both'}, out=6)])]),
    # ---------------- L24: يعني البنطلون بقى كبريت
    dict(line=24, w=(117, 120), zone=240,
         cam=dict(tx=238.85, ty=1.62, fov=31, cy=2.05, hw=0.96, za=-2.0, k0=K(dscale=1.15), k1=K(dscale=0.88)),
         cast=[]),
    # ---------------- L25: مستني شرارة
    dict(line=25, w=(121, 122), zone=240,
         cam=dict(tx=236.5, ty=1.3, fov=31, cy=1.3, hw=0.9, za=-3.3, k0=K(tdy=0.35, dscale=1.15), k1=K(tdy=-0.55, dscale=0.95)),
         cast=[]),
    # ---------------- L26: شوية حرارة من الدفاية أو حتى خبطة جامدة
    dict(line=26, w=(123, 126), zone=240,
         cam=dict(tx=238.95, ty=2.5, fov=34, cy=2.9, hw=2.4, za=0.6, k0=K(tdx=-0.25, dscale=1.04), k1=K(tdx=0.35, dscale=1.0)),
         cast=[A('richard_house', -1.25, 0.6, -35, face=('open', 'worried', 'frown'),
                 clips=[clip('hand_to_temple', 0.1, {'side': 'R', 'hold': 16, 'down': True}, out=4)]),
               A('wife_house', 0.7, 0.8, -25, face=('open', 'up', 'flat'),
                 walk_=walk([(1.3, 0.8), (0.7, 0.8)], dt=0.02, pace=1.7),
                 clips=[clip('akimbo', 0.55, {'side': 'both'}, out=6)])]),
    # L26: the heat
    dict(line=26, w=(127, 130), zone=240,
         cam=dict(tx=238.6, ty=2.6, fov=36, cy=3.0, hw=2.3, za=0.7, k0=K(dscale=1.14), k1=K(dscale=0.95, shake=1.6)),
         cast=[A('richard_house', -1.2, 0.65, -30, face=WF, clips=[clip('lean_over', 0.1, {'deg': 14}, hold=0.5, out=6)]),
               A('wife_house', 0.1, 0.9, -20, face=WF,
                 clips=[clip('akimbo', 0.1, {'side': 'both'}, out=6), clip('react', 0.78, {'kind': 'recoil', 'hold': 10}, out=4)])]),
    # ---------------- L27: وبوم
    dict(line=27, w=(131, 131), zone=240,
         cam=dict(tx=239.4, ty=2.6, fov=38, cy=3.0, hw=2.4, za=0.7, k0=K(dscale=1.08, roll=-2.5), k1=K(dscale=0.94, roll=2.5), shake=3.0),
         cast=[A('richard_house', -0.75, 0.7, 0, face=('wide', 'up', 'wide'),
                 clips=[clip('shock_jump', 0.04, {'height': 0.4, 'arms': True}, hold=0.1, out=6), clip('shock_pop', 0.04, {'body': True, 'eyes': 'wide'}, out=4)]),
               A('wife_house', 0.6, 0.85, -8, face=('wide', 'up', 'wide'),
                 clips=[clip('shock_jump', 0.07, {'height': 0.34, 'arms': True}, hold=0.1, out=6), clip('shock_pop', 0.07, {'body': True, 'eyes': 'wide'}, out=4)])]),
    # ---------------- L28: والفلاح يجري من غير بنطلون
    dict(line=28, w=(132, 134), zone=300,
         cam=dict(tx=300.1, ty=2.4, fov=38, cy=2.7, hw=2.2, za=0.4, k0=K(tdx=-0.4, dscale=1.04), k1=K(tdx=1.6, dscale=1.0), shake=1.2),
         cast=[A('farmer_a', -1.2, 0.4, 0, face=('wide', 'up', 'wide'),
                 walk_=walk([(-1.2, 0.4), (0.1, 0.45), (1.4, 0.4), (2.8, 0.35)], dt=0.0, pace=3.8, gait='run'))]),
    dict(line=28, w=(135, 136), zone=300,
         cam=dict(tx=299.6, ty=2.9, fov=34, cy=3.0, hw=1.65, za=0.5, k0=K(dscale=1.06), k1=K(dscale=1.0), shake=0.8),
         cast=[A('richard_past', -0.45, 0.5, 18, face=GRIN, clips=[clip('shrug', 0.05, {'hold': 6}, out=6), clip('akimbo', 0.5, {'side': 'both'}, out=6)]),
               A('neighbour_past', 0.5, 0.55, -18, face=GRIN, clips=[clip('akimbo', 0.08, {'side': 'both'}, out=6)])]),
    # ---------------- L29: ومع الوقت
    dict(line=29, w=(137, 138), zone=300,
         cam=dict(tx=300.2, ty=2.5, fov=40, cy=2.8, hw=3.2, za=0.5, k0=K(dx=-0.8, dscale=1.0), k1=K(dx=0.8, dscale=1.0)),
         cast=[]),
    # ---------------- L30: الفلاحين فهموا
    dict(line=30, w=(139, 140), zone=300,
         cam=dict(tx=299.9, ty=2.9, fov=34, cy=3.05, hw=1.75, za=0.55, k0=K(dscale=1.1), k1=K(dscale=1.0)),
         cast=[A('richard_past', -0.45, 0.55, 22, face=('open', 'up', 'smile'),
                 clips=[clip('hand_to_temple', 0.0, {'side': 'R', 'hold': 12, 'down': True}, out=4), clip('akimbo', 0.55, {'side': 'both'}, out=6)]),
               A('neighbour_past', 0.5, 0.6, -22, face=('open', 'down', 'smile'), clips=[clip('shrug', 0.35, {'hold': 8}, out=6)])]),
    # ---------------- L31: والمبيد اختفى من حياتهم
    dict(line=31, w=(141, 142), zone=420,
         cam=dict(tx=419.7, ty=2.7, fov=38, cy=3.0, hw=2.9, za=0.5, k0=K(tdx=-0.4, dscale=1.04), k1=K(tdx=0.4, dscale=1.0)),
         cast=[A('richard_store', -0.75, 0.5, 24, face=('open', 'up', 'smile'),
                 clips=[clip('point', 0.05, {'side': 'R', 'dir': [0.9, 0.2, 0.2]}, hold=0.5, out=6)]),
               A('clerk_store', 1.15, -2.25, -20, face=('smug', 'up', 'smile'), clips=[clip('akimbo', 0.1, {'side': 'both'}, out=6)])]),
    # L31: the shelf with no weedkiller
    dict(line=31, w=(143, 144), zone=420,
         cam=dict(tx=416.75, ty=3.15, fov=33, cy=3.15, hw=1.4, za=-4.0, k0=K(dx=-0.45, dscale=1.04), k1=K(dx=0.45, dscale=1.0)),
         cast=[]),
    # ---------------- L32: طب والزهرة الصفرا؟
    dict(line=32, w=(145, 147), zone=420,
         cam=dict(tx=422.45, ty=3.2, fov=33, cy=3.05, hw=1.5, za=0.4, k0=K(dscale=1.12), k1=K(dscale=0.9)),
         cast=[A('richard_store', 1.6, 0.5, -35, face=('wide', 'up', 'o'),
                 clips=[clip('point', 0.25, {'side': 'R', 'dir': [0.8, 0.3, 0.1]}, hold=0.5, out=6)]),
               A('clerk_store', 3.25, -0.35, -35, face=('smug', 'up', 'smile'), clips=[clip('hand_to_temple', 0.3, {'side': 'R', 'hold': 16, 'down': True}, out=4)])]),
    # ---------------- L33: لسه مالية المراعي لحد النهارده
    dict(line=33, w=(148, 150), zone=300,
         cam=dict(tx=300.0, ty=2.4, fov=42, cy=2.4, hw=3.4, za=0.5, k0=K(dscale=1.0), k1=K(dscale=1.0, dy=1.8, tdy=-0.8)),
         cast=[]),
    dict(line=33, w=(151, 152), zone=300,
         cam=dict(tx=299.6, ty=1.2, fov=33, cy=1.3, hw=1.6, za=1.6, k0=K(dx=-0.5, dscale=1.0), k1=K(dx=0.5, dscale=1.0)),
         cast=[]),
    # ---------------- L34: وشكلها لسه فاكرة اليوم اللي...
    dict(line=34, w=(153, 155), zone=300,
         cam=dict(tx=299.5, ty=0.86, fov=29, cy=0.95, hw=0.74, za=2.0, k0=K(dscale=1.12), k1=K(dscale=0.9)),
         cast=[]),
    dict(line=34, w=(156, 157), zone=300,
         cam=dict(tx=300.15, ty=2.35, fov=40, cy=2.5, hw=2.55, za=0.5, k0=K(dscale=0.86, tdy=-0.35), k1=K(dscale=1.08, tdy=0.25)),
         cast=[A('richard_past', -0.38, -0.1, 8, face=('open', 'up', 'smile'), clips=[clip('akimbo', 0.2, {'side': 'both'}, out=6)]),
               A('neighbour_past', 0.55, 0.05, -10, face=('open', 'up', 'smile'), clips=[clip('akimbo', 0.3, {'side': 'both'}, out=6)])]),
]


# ---------------------------------------------------------------- timing
def shot_times():
    out = []
    for i, s in enumerate(SHOTS):
        out.append((wtime(s['w'][0]), None))
    ts = [t for t, _ in out] + [END]
    return [(ts[i], ts[i + 1]) for i in range(len(SHOTS))]


# ---------------------------------------------------------------- camera math
def cam_dist(fov, hw):
    return hw / (math.tan(math.radians(fov) / 2.0) * ASPECT)


def cam_key(zx, shot, c, t, ov):
    fov = c['fov'] + ov.get('df', 0.0)
    d = cam_dist(c['fov'], c['hw']) * ov.get('dscale', 1.0)
    cx = c['tx'] + ov.get('dx', 0.0)
    cy = c['cy'] + ov.get('dy', 0.0)
    tx = c['tx'] + ov.get('tdx', 0.0)
    ty = c['ty'] + ov.get('tdy', 0.0)
    return {'t': round(t, 3), 'pos': [round(cx, 3), round(cy, 3), round(c['za'] + d, 3)],
            'target': [round(tx, 3), round(ty, 3), round(c['za'], 3)], 'fov': round(fov, 2),
            'roll': round(ov.get('roll', c.get('roll', 0.0)), 2), 'shake': round(ov.get('shake', c.get('shake', 0.0)), 2)}


# ---------------------------------------------------------------- build film.json + camera.json
def build():
    times = shot_times()
    cast = {}
    acts = {}
    for cid, (spec, zone) in CAST.items():
        cast[cid] = {'spec': spec, 'at': [zone, 0.5], 'ry': 0}
        acts[cid] = {'root': {'x': zone, 'z': 0.5, 'ry': 0}, 'face': [], 'clips': [], 'walk': [], 'place': []}

    shots_out = []
    cam_shots = []

    for i, s in enumerate(SHOTS):
        t0, t1 = times[i]
        zx = float(s['zone'])
        c = s['cam']
        k0 = cam_key(zx, s, c, t0, c.get('k0', {}))
        k1 = cam_key(zx, s, c, t1, c.get('k1', {}))
        keys = [k0, k1]
        shots_out.append({'t0': round(t0, 3), 't1': round(t1, 3), 'camera': {'move': 'path', 'keys': keys}})
        cam_shots.append({'t0': round(t0, 3), 't1': round(t1, 3), 'keys': keys})

        listed = {a['id']: a for a in s['cast']}
        # every actor of this zone not in the shot is parked out of frame; listed ones are placed at their spot
        for cid, (spec, zone) in CAST.items():
            if zone != s['zone']:
                continue
            a = acts[cid]
            if cid not in listed:
                a['place'].append({'t': round(t0, 3), 'at': [round(zx + 16.0, 2), 0.5], 'ry': 0})
                continue
            d = listed[cid]
            x = round(zx + d['dx'], 3)
            z = round(d['z'], 3)
            a['place'].append({'t': round(t0, 3), 'at': [x, z], 'ry': d['ry']})
            if d['face']:
                a['face'].append({'t': round(t0, 3), 'eyes': d['face'][0], 'brow': d['face'][1], 'mouth': d['face'][2]})
            if d['look']:
                pass
            w = d['walk']
            if w:
                wt = round(t0 + w['dt'], 3)
                path = [[round(zx + px, 3), pz] for px, pz in w['path']]
                # start the path exactly where the place put him
                if abs(path[0][0] - x) > 1e-6 or abs(path[0][1] - z) > 1e-6:
                    path = [[x, z]] + path
                entry = {'t0': wt, 'path': path, 'speed': w['pace'], 'gait': w['gait']}
                if w['exact']:
                    entry['speedExact'] = True
                a['walk'].append(entry)
                if w.get('face') is not None:
                    pass
            for cl in d['clips']:
                ce = {'name': cl['name'], 't0': round(t0 + cl['dt'], 3), 'params': cl['params'], 'out': cl['out']}
                if cl.get('hold') is not None:
                    ce['hold'] = cl['hold']
                a['clips'].append(ce)

    duration = END
    film = {
        '_doc': 'PANTS HD-2D: The Exploding Trousers (NZ 1931). 56 shots, 8 Godot sets, 17 cast slots (5 designs), '
                'word captions, same uploaded voice.',
        'fps': FPS, 'size': [1080, 1920], 'duration': duration, 'endHold': False, 'tail': 0, 'language': 'ar',
        'drift': False, 'gaze': False, 'endFrame': False, 'lowCams': False,
        'cast': cast,
        'voice': {'file': 'voice/vo_trimmed.wav', 'words': 'voice/words.json',
                  'lines': [{'who': SPEAKER[i + 1], 'text': lines[i]} for i in range(34)]},
        'acts': acts,
        'shots': shots_out,
        'captions': False,
    }
    cam = {'fps': FPS, 'duration': duration, 'frames': int(round(duration * FPS)), 'shots': cam_shots}
    return film, cam, times


# ---------------------------------------------------------------- framing check (projection)
def check(film, cam, times, verbose=True):
    hard = 0
    soft = 0
    for i, s in enumerate(SHOTS):
        t0, t1 = times[i]
        keys = cam['shots'][i]['keys']
        for a in s['cast']:
            zx = float(s['zone'])
            samples = [(a['dx'], a['z'], keys[0], 'k0')]
            samples.append((a['dx'], a['z'], keys[1], 'k1'))
            if a['walk']:
                p0 = a['walk']['path'][0]; p1 = a['walk']['path'][-1]
                samples = [(p0[0], p0[1], keys[0], 'walk-start@k0'), (p1[0], p1[1], keys[1], 'walk-end@k1')]
            for (dx, z, key, tag) in samples:
                X = zx + dx
                P = key['pos']; T = key['target']; fov = key['fov']
                f = [T[j] - P[j] for j in range(3)]
                n = math.sqrt(sum(v * v for v in f)); f = [v / n for v in f]
                r = [-f[2], 0.0, f[0]]
                rn = math.sqrt(sum(v * v for v in r)) or 1.0
                r = [v / rn for v in r]
                up = [r[1] * f[2] - r[2] * f[1], r[2] * f[0] - r[0] * f[2], r[0] * f[1] - r[1] * f[0]]
                th = math.tan(math.radians(fov) / 2.0)

                def ndc(Xw, Yw, Zw):
                    v = [Xw - P[0], Yw - P[1], Zw - P[2]]
                    d = sum(v[j] * f[j] for j in range(3))
                    if d <= 0.1:
                        return None
                    return (sum(v[j] * r[j] for j in range(3)) / d / (th * ASPECT),
                            sum(v[j] * up[j] for j in range(3)) / d / th)
                feet = ndc(X, 0.0, z); head = ndc(X, 4.0, z); mid = ndc(X, 2.0, z)
                if feet is None or head is None:
                    print(f'  shot {i + 1:2d} {a["id"]:<16} {tag} BEHIND CAMERA (dx={dx:+.2f} z={z:.2f})')
                    hard += 1
                    continue
                bad = []
                if abs(mid[0]) > 0.92:
                    bad.append('side')
                if head[1] > 1.02:
                    bad.append('head-top')
                if mid[1] < -0.88:
                    bad.append('too-low')
                if head[1] < 0.15 and mid[1] < -0.2:
                    bad.append('head-below')
                if bad:
                    hard += 1
                    print(f'  !! shot {i + 1:2d} {a["id"]:<16} {tag} mid=({mid[0]:+.2f},{mid[1]:+.2f}) feet_y={feet[1]:+.2f} head_y={head[1]:+.2f}  {",".join(bad)}')
                elif feet[1] < -0.98:
                    soft += 1
                    if verbose:
                        print(f'  ok-cut shot {i + 1:2d} {a["id"]:<16} {tag} feet_y={feet[1]:+.2f} head_y={head[1]:+.2f}')
    return hard, soft


if __name__ == '__main__':
    film, cam, times = build()
    assert len(SHOTS) == 56, len(SHOTS)
    # every voice line is covered by shots, in order
    covered = []
    for s in SHOTS:
        covered += list(range(s['w'][0], s['w'][1] + 1))
    assert covered == list(range(158)), [x for x in range(158) if x not in covered][:10]
    print('shots:', len(SHOTS), 'duration:', cam['duration'], 'frames:', cam['frames'])
    for i, (t0, t1) in enumerate(times):
        print(f'{i + 1:2d} {t0:6.2f}-{t1:6.2f} z{s["zone"] if False else SHOTS[i]["zone"]}  L{SHOTS[i]["line"]:>2}  ' + ' '.join(a['id'] for a in SHOTS[i]['cast']))
    hard, soft = check(film, cam, times, verbose='-q' not in sys.argv)
    print('framing hard problems:', hard, ' soft (feet cut, medium/close):', soft)
    if '--write' in sys.argv:
        json.dump(cam, open(os.path.join(HERE, 'camera.json'), 'w'), ensure_ascii=False, indent=1)
        json.dump(film, open(os.path.join(HERE, 'film.json'), 'w'), ensure_ascii=False, indent=1)
        print('written camera.json + film.json')
