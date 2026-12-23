#!/usr/bin/env python3
"""PANTS HD-2D — sound design pass. Mixes voice + SFX (from the user's cartoon core bundle banks)
on exact story beats -> voice/mix_vo_sfx.wav (24 kHz mono 16-bit, same length as the voice).

Bundle root (default): /data/user/0/ai.antigem/files/home/projects/cartoon-core-bundle/01-rules/cartoon-backup/extracted
Run: python3 sfx_mix.py
"""
import json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
BUNDLE = os.environ.get('CORE_BUNDLE', '/data/user/0/ai.antigem/files/home/projects/cartoon-core-bundle/01-rules/cartoon-backup/extracted')
VOICE = os.path.join(HERE, 'voice', 'vo_trimmed.wav')
OUT = os.path.join(HERE, 'voice', 'mix_vo_sfx.wav')
LP = 'lowpoly/library/sfx/'
ES = 'sfx/lib/earshot/'

# (time s, file relative to the bundle, linear gain, options)
# options: dur = trim to seconds (for beds), fi/fo = fade in/out seconds
EV = [
    # ---------------- S1: the trousers explode in the parlour (hook in the first 0.5 s)
    (0.02, ES + 'whoosh/swipe__cloth.ogg', 0.30, {'dur': 0.62, 'fi': 0.04}),
    (0.42, LP + 'explosion/sfx.explosion.03.ogg', 0.52, {}),
    (0.44, LP + 'thud/sfx.thud.01.ogg', 0.42, {}),
    (0.46, ES + 'pop/pro_pop__boop.ogg', 0.32, {}),
    (0.85, LP + 'swish/sfx.swish.03.ogg', 0.20, {}),
    # S3: he walks to the window, S4: tosses it out
    (1.80, LP + 'footstep/sfx.footstep.01.ogg', 0.40, {}),
    (2.10, LP + 'footstep/sfx.footstep.02.ogg', 0.40, {}),
    (2.40, LP + 'footstep/sfx.footstep.03.ogg', 0.40, {}),
    (2.92, ES + 'whoosh/swipe__glide.ogg', 0.34, {}),
    (3.20, LP + 'swish/sfx.swish.01.ogg', 0.24, {}),
    # S5-S6: the wife points, the second pair on the armchair
    (4.02, ES + 'pop/pro_pop__bloop.ogg', 0.30, {}),
    (4.70, ES + 'pop/pro_pop__thup.ogg', 0.40, {}),
    (4.82, ES + 'chime/notify__mid_tine.ogg', 0.24, {}),
    # ---------------- S7-S10: pasture, farmers, the trousers catch fire
    (5.56, ES + 'whoosh/whoosh_fast__tight.ogg', 0.28, {}),
    (5.60, LP + 'wind/sfx.wind.03.ogg', 0.26, {'dur': 4.74, 'fi': 0.4, 'fo': 0.5}),
    (6.00, LP + 'footstep_gravel/sfx.footstep_gravel.04.ogg', 0.28, {}),
    (6.35, LP + 'footstep_gravel/sfx.footstep_gravel.05.ogg', 0.28, {}),
    (6.70, LP + 'footstep_gravel/sfx.footstep_gravel.04.ogg', 0.26, {}),
    (7.02, LP + 'fire/sfx.fire.01.ogg', 0.40, {'dur': 1.40, 'fi': 0.12, 'fo': 0.35}),
    (7.16, LP + 'impact/sfx.impact.02.ogg', 0.38, {}),
    (7.20, ES + 'hit/cut_hit__kick.ogg', 0.40, {}),
    (7.30, ES + 'pop/pro_pop__boop.ogg', 0.28, {}),
    # S9: running away
    (8.38, ES + 'whoosh/swish__zing.ogg', 0.28, {}),
    (8.45, LP + 'footstep_gravel/sfx.footstep_gravel.04.ogg', 0.40, {}),
    (8.66, LP + 'footstep_gravel/sfx.footstep_gravel.05.ogg', 0.40, {}),
    (8.87, LP + 'footstep_gravel/sfx.footstep_gravel.04.ogg', 0.40, {}),
    (9.08, LP + 'footstep_gravel/sfx.footstep_gravel.05.ogg', 0.38, {}),
    (9.28, LP + 'footstep_gravel/sfx.footstep_gravel.02.ogg', 0.36, {}),
    # ---------------- S11-S12: yard, the trousers smoke on the line
    (10.40, ES + 'whoosh/pro_zip__arc.ogg', 0.26, {}),
    (10.44, LP + 'wind/sfx.wind.02.ogg', 0.15, {'dur': 3.00, 'fi': 0.4, 'fo': 0.5}),
    (11.62, LP + 'swish/sfx.swish.02.ogg', 0.20, {}),
    (11.85, LP + 'swish/sfx.swish.03.ogg', 0.17, {}),
    # ---------------- S13-S14: parlour, "what makes ordinary cloth do that?"
    (13.31, ES + 'pop/pro_pop__tink.ogg', 0.24, {}),
    (14.20, ES + 'foley/fit__pop__lip_pop.ogg', 0.28, {}),
    # ---------------- S15-S16: the sun / the evil eye
    (15.52, ES + 'chime/pro_shimmer__m3.ogg', 0.34, {}),
    (15.82, LP + 'chime/sfx.chime.02.ogg', 0.26, {}),
    # ---------------- S17-S18: the ragwort flower
    (17.34, ES + 'chime/logo_sting__soft_bloom.ogg', 0.38, {}),
    (18.60, ES + 'chime/notify__mid_tine.ogg', 0.24, {}),
    # ---------------- S19-S20: dairy, the flower poisons the cows
    (19.90, LP + 'thud/sfx.thud.03.ogg', 0.34, {}),
    (20.46, ES + 'sub_drop/pro_sub_drop__soft.ogg', 0.38, {}),
    # ---------------- S21-S22: pasture full of ragwort, farmers going crazy
    (22.25, ES + 'whoosh/swipe__cloth.ogg', 0.24, {}),
    (23.46, ES + 'pop/pro_pop__boop.ogg', 0.32, {}),
    (23.78, ES + 'pop/pro_pop__bloop.ogg', 0.32, {}),
    (24.10, ES + 'pop/pro_pop__boop.ogg', 0.32, {}),
    # ---------------- S23-S24: the milk churns
    (25.05, LP + 'glass/sfx.glass.01.ogg', 0.30, {}),
    (25.32, LP + 'glass/sfx.glass.03.ogg', 0.28, {}),
    (25.62, LP + 'splash/sfx.splash.01.ogg', 0.28, {'dur': 0.95, 'fo': 0.3}),
    # ---------------- S25-S27: the government office
    (26.66, LP + 'paper_rustle/sfx.paper_rustle.03.ogg', 0.32, {}),
    (27.22, LP + 'stamp/sfx.stamp.01.ogg', 0.40, {}),
    (27.82, LP + 'paper_rustle/sfx.paper_rustle.04.ogg', 0.28, {}),
    (28.20, ES + 'whoosh/swipe__cloth.ogg', 0.24, {}),
    (28.66, ES + 'chime/logo_sting__soft_bloom.ogg', 0.42, {}),
    (28.70, ES + 'pop/pro_pop__thup.ogg', 0.30, {}),
    # ---------------- S28-S34: the sprayed field (morning)
    (29.59, ES + 'whoosh/whoosh_fast__tight.ogg', 0.28, {}),
    (29.62, LP + 'wind/sfx.wind.01.ogg', 0.18, {'dur': 3.60, 'fi': 0.3, 'fo': 0.4}),
    (29.62, LP + 'rain/sfx.rain.01.ogg', 0.13, {'dur': 3.60, 'fi': 0.3, 'fo': 0.4}),
    (30.62, ES + 'pop/pro_pop__boop.ogg', 0.22, {}),
    # ---------------- S31: night falls on the spraying (dusk field)
    (33.28, ES + 'whoosh/swipe__glide.ogg', 0.34, {}),
    (33.30, LP + 'crickets/sfx.crickets.02.ogg', 0.40, {}),
    (33.30, LP + 'night_ambience/sfx.night_ambience.02.ogg', 0.28, {'dur': 1.12, 'fi': 0.1, 'fo': 0.2}),
    # back to the morning field for the spray on the crops / trousers
    (34.42, ES + 'whoosh/pro_zip__arc.ogg', 0.28, {}),
    (34.45, LP + 'rain/sfx.rain.02.ogg', 0.14, {'dur': 3.15, 'fi': 0.3, 'fo': 0.4}),
    (36.55, ES + 'water/drip__drop.ogg', 0.34, {}),
    (36.85, ES + 'water/drip__bloop.ogg', 0.30, {}),
    (37.15, ES + 'water/drip__plink.ogg', 0.28, {}),
    # ---------------- S35-S36: the yard, the spray water evaporates
    (37.68, LP + 'wind/sfx.wind.02.ogg', 0.13, {'dur': 1.72, 'fi': 0.2, 'fo': 0.3}),
    (37.75, ES + 'water/drip__drop.ogg', 0.26, {}),
    (38.30, ES + 'water/drip__bloop.ogg', 0.26, {}),
    (38.85, LP + 'chime/sfx.chime.01.ogg', 0.22, {}),
    # ---------------- S37-S41: the hidden substance sparkles in the cloth
    (39.50, ES + 'chime/pro_shimmer__m1.ogg', 0.26, {}),
    (40.10, ES + 'chime/notify__mid_tine.ogg', 0.22, {}),
    (40.95, ES + 'chime/pro_shimmer__m3.ogg', 0.24, {}),
    (41.60, ES + 'chime/notify__mid_tine.ogg', 0.20, {}),
    (42.40, ES + 'chime/pro_shimmer__m1.ogg', 0.24, {}),
    (43.15, ES + 'pop/pro_pop__tink.ogg', 0.22, {}),
    (44.30, ES + 'chime/notify__mid_tine.ogg', 0.24, {}),
    (45.00, ES + 'chime/pro_shimmer__m3.ogg', 0.22, {}),
    # ---------------- S42-S44: embers, the wait for a spark, the heat builds
    (45.88, LP + 'fire/sfx.fire.01.ogg', 0.38, {'dur': 3.30, 'fi': 0.15, 'fo': 0.05}),
    (46.20, ES + 'glitch/glitch__burst.ogg', 0.20, {}),
    (46.55, ES + 'glitch/glitch__chirp.ogg', 0.20, {}),
    (46.86, LP + 'glitch/sfx.glitch.03.ogg', 0.24, {}),
    (47.00, ES + 'riser/riser__swell.ogg', 0.50, {}),  # 2.20 s -> ends on the boom 49.20
    (47.02, LP + 'heartbeat/sfx.heartbeat.02.ogg', 0.32, {'dur': 2.18, 'fi': 0.1, 'fo': 0.2}),
    (48.12, ES + 'whoosh/swipe__cloth.ogg', 0.22, {}),
    # ---------------- S45: BOOM (49.14-49.91)
    (49.20, LP + 'explosion/sfx.explosion.02.ogg', 1.00, {}),
    (49.20, LP + 'boom/sfx.boom.04.ogg', 0.80, {'dur': 1.00, 'fo': 0.5}),
    (49.22, ES + 'sub_drop/sub_drop__punch.ogg', 0.80, {}),
    (49.22, ES + 'hit/cut_hit__punch.ogg', 0.60, {}),
    (49.42, LP + 'paper_shred/sfx.paper_shred.01.ogg', 0.28, {}),
    # ---------------- S46-S47: the farmer runs, the others laugh
    (49.93, ES + 'whoosh/whoosh_fast__tight.ogg', 0.30, {}),
    (50.00, LP + 'footstep_gravel/sfx.footstep_gravel.05.ogg', 0.42, {}),
    (50.18, LP + 'footstep_gravel/sfx.footstep_gravel.04.ogg', 0.42, {}),
    (50.36, LP + 'footstep_gravel/sfx.footstep_gravel.05.ogg', 0.42, {}),
    (50.54, LP + 'footstep_gravel/sfx.footstep_gravel.04.ogg', 0.42, {}),
    (50.72, ES + 'pop/pro_pop__bloop.ogg', 0.30, {}),
    (51.05, ES + 'pop/pro_pop__boop.ogg', 0.30, {}),
    (51.35, ES + 'pop/pro_pop__tink.ogg', 0.26, {}),
    # ---------------- S48-S49: time passes, the farmers understand
    (51.66, ES + 'whoosh/swipe__cloth.ogg', 0.24, {}),
    (51.70, LP + 'wind/sfx.wind.03.ogg', 0.22, {'dur': 1.85, 'fi': 0.4, 'fo': 0.4}),
    (52.62, ES + 'chime/notify__mid_wood.ogg', 0.28, {}),
    (53.05, ES + 'foley/knock__wood.ogg', 0.26, {}),
    # ---------------- S50-S52: the village store, the empty shelf, the ragwort in the window
    (53.58, ES + 'whoosh/swipe__glide.ogg', 0.28, {}),
    (53.62, LP + 'bell/sfx.bell.01.ogg', 0.32, {}),
    (54.20, LP + 'swish/sfx.swish.02.ogg', 0.20, {}),
    (54.62, ES + 'pop/pro_pop__thup.ogg', 0.38, {}),
    (54.78, ES + 'chime/notify__mid_tine.ogg', 0.22, {}),
    (55.10, ES + 'chime/logo_sting__soft_bloom.ogg', 0.38, {}),
    (55.70, ES + 'chime/pro_shimmer__m3.ogg', 0.26, {}),
    # ---------------- S53-S56: the pasture is still yellow (ending)
    (56.78, ES + 'whoosh/swipe__cloth.ogg', 0.24, {}),
    (56.82, LP + 'wind/sfx.wind.03.ogg', 0.24, {'dur': 3.70, 'fi': 0.4, 'fo': 0.8}),
    (56.90, ES + 'chime/pro_shimmer__m1.ogg', 0.26, {}),
    (57.60, ES + 'chime/notify__mid_tine.ogg', 0.24, {}),
    (58.75, ES + 'chime/pro_shimmer__m3.ogg', 0.28, {}),
    (59.38, ES + 'chime/notify__mid_tine.ogg', 0.24, {}),
    (59.78, ES + 'chime/logo_sting__soft_bloom.ogg', 0.40, {}),
]


def measure(path):
    out = subprocess.run(['ffmpeg', '-hide_banner', '-i', path, '-af', 'ebur128=peak=true', '-f', 'null', '-'],
                         capture_output=True, text=True).stderr
    I = re.findall(r'I:\s+(-?[\d.]+) LUFS', out)
    P = re.findall(r'Peak:\s+(-?[\d.]+) dBFS', out)
    return float(I[-1]), float(P[-1])


def render(master=1.0, voice_gain=0.82):
    missing = [f for _, f, _, _ in EV if not os.path.exists(os.path.join(BUNDLE, f))]
    if missing:
        print('MISSING', missing[:5]); sys.exit(1)
    cmd = ['ffmpeg', '-y', '-hide_banner', '-loglevel', 'error', '-i', VOICE]
    for _, f, _, _ in EV:
        cmd += ['-i', os.path.join(BUNDLE, f)]
    parts = []
    parts.append('[0:a]aformat=sample_fmts=fltp:sample_rates=24000:channel_layouts=mono,volume=%.4f[v0]' % voice_gain)
    labels = ['[v0]']
    for i, (t, f, g, o) in enumerate(EV):
        ch = '[%d:a]aformat=sample_fmts=fltp:sample_rates=24000:channel_layouts=mono' % (i + 1)
        if o.get('dur'):
            d = float(o['dur'])
            ch += ',atrim=0:%.3f,asetpts=PTS-STARTPTS' % d
            if o.get('fi'):
                ch += ',afade=t=in:st=0:d=%.3f' % float(o['fi'])
            if o.get('fo'):
                ch += ',afade=t=out:st=%.3f:d=%.3f' % (max(0.0, d - float(o['fo'])), float(o['fo']))
        ch += ',volume=%.4f' % (g * master)
        ch += ',adelay=%d:all=1' % int(round(t * 1000))
        parts.append(ch + '[e%d]' % i)
        labels.append('[e%d]' % i)
    parts.append('%samix=inputs=%d:normalize=0:dropout_transition=0:duration=first,alimiter=limit=0.86:attack=2:release=40:level=false,aresample=24000[mix]' % (''.join(labels), len(labels)))
    script = os.path.join(HERE, 'voice', '_sfx_filter.txt')
    open(script, 'w').write(';\n'.join(parts))
    cmd += ['-filter_complex', open(script).read(), '-map', '[mix]', '-c:a', 'pcm_s16le', '-ar', '24000', '-ac', '1', OUT]
    subprocess.run(cmd, check=True)
    os.remove(script)


if __name__ == '__main__':
    render(master=1.0, voice_gain=0.90)
    I, P = measure(OUT)
    print('mix: I=%.1f LUFS, true peak=%.1f dBFS' % (I, P))
    d = subprocess.run(['ffprobe', '-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', OUT], capture_output=True, text=True).stdout.strip()
    print('OUT', OUT, 'dur', d, 'events', len(EV))
