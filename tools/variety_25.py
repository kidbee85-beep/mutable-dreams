"""2.5 development, package A of the sound variety: four Biomes that are bright, rhythmic, percussive or floating, each a different idea.

Append-only data for the existing engines (IDs 308..311): no DSP, patch-format, buffer or tone change; only tone IDs that already exist and no Biome of
the first 308 is touched. The admission guard (cost 12 + 10 for effects + the voice weights, at most 85) leaves 63 for the six voices: these scenes use 60..63 (kick/hat/bass 8,
VA/felt/velvet/breath 10, choir 11, skin 14, FM 18), so none drops to ECO. Codex measures the real cost on the FM-1.
 308 Glass Rain Market   124 BPM G major pentatonic: a bright, quick groove of a glass drop and a pluck over a soft kick and seeds (16, 12 and 11 against each other)
 309 Palm Circle Dusk     96 BPM D dorian: two hand drums (12 and 10) with a knock, ticks and a cork mallet, a dry small room
 310 Sunlit Choir Morning 66 BPM C major: open voices, a dawn key, a hollow flute, a wide bright room
 311 Low Orbit Drift      30 BPM F whole tone: no beat; a low orbit, porcelain notes, a breath and a sub drift past each other in long echoes
"""
from copy import deepcopy
from step_worlds_20 import ALWAYS, FIRST, SECOND, FILL, add_voices, voice

FAMILY = "Day Worlds"
SHORT = "DAY WORLDS"
FIRST_BIOME = 308

def held(notes, velocity=66):
    return [(k, note, velocity - (k % 3) * 3, 100, ALWAYS) for k, note in enumerate(notes) if note]

# tone IDs (existing, none used by a factory Biome before): kick 3 Moss Kick, 4 Soft Knock; hat 39 Soft Metal, 42 Tiny Bell, 43 Loose Seeds, 47 Short Hiss;
# FM 51 Glass Drop, 56 Low Orbit; VA 69 Hollow Flute, 71 Muted Pluck; choir 113 Major Dawn, 117 Sunlit Voices, 123 Wide Horizon; bass 135 Sub Bloom,
# 141 Amber Bass; skin 414 Palmwood Skin, 530 Palm Tumba; felt 518 Cork Mallet, 519 Porcelain Notes; velvet 238 Velvet Keys Dawn; breath 259 Breath Honey.
# (tempo, root, scale, space, grain size, grain pitch, swing, (FX level, room time <= 850, delay ms 40..350, feedback, noise))
SCENES = (
    ("Glass Rain Market", (124, 7, 5, 220, 640, 0, 18, (260, 420, 180, 260, 0)),
     "G major pentatonic: a bright, quick groove. A glass drop and a muted pluck run in 16 and 12 against a soft kick, seeds, a tiny bell and a round bass in 11.", (
        voice(3, 520, 500, 0, 1, [(0, 36, 92, 70, ALWAYS), (4, 36, 80, 70, ALWAYS), (8, 36, 88, 70, ALWAYS), (12, 36, 84, 70, ALWAYS), (14, 36, 56, 60, SECOND)], 16),
        voice(43, 150, 700, 60, 1, [(2, 60, 46, 30, ALWAYS), (5, 60, 40, 30, ALWAYS), (7, 60, 50, 30, ALWAYS), (10, 60, 42, 30, ALWAYS), (13, 60, 48, 30, ALWAYS), (15, 60, 38, 30, SECOND)], 16),
        voice(42, 120, 300, 80, 1, [(4, 60, 62, 40, ALWAYS), (12, 60, 66, 40, ALWAYS), (15, 60, 40, 40, FILL)], 16),
        voice(51, 300, 380, 120, 1, [(0, 79, 70, 50, ALWAYS), (3, 83, 64, 50, ALWAYS), (6, 86, 68, 50, ALWAYS), (8, 81, 62, 50, ALWAYS), (11, 88, 66, 50, ALWAYS), (14, 83, 60, 50, SECOND)], 16),
        voice(71, 260, 640, 140, 1, [(1, 67, 66, 50, ALWAYS), (4, 71, 60, 50, ALWAYS), (7, 74, 64, 50, ALWAYS), (9, 69, 58, 50, SECOND)], 12),
        voice(141, 300, 460, 0, 1, [(0, 43, 80, 60, ALWAYS), (6, 50, 70, 60, ALWAYS), (10, 48, 74, 60, ALWAYS)], 11),
     )),
    ("Palm Circle Dusk", (96, 2, 3, 190, 560, 0, 0, (200, 280, 140, 200, 0)),
     "D dorian: two hand drums in lengths of 12 and 10 turn around a soft knock, a metal tick, seeds and a cork mallet in a small dry room.", (
        voice(414, 380, 400, 0, 1, [(0, 48, 90, 80, ALWAYS), (3, 50, 70, 70, ALWAYS), (6, 48, 78, 80, ALWAYS), (9, 53, 66, 70, SECOND)], 12),
        voice(530, 340, 600, 0, 1, [(2, 55, 84, 80, ALWAYS), (5, 55, 68, 70, ALWAYS), (8, 52, 74, 70, ALWAYS)], 10),
        voice(4, 360, 480, 0, 1, [(0, 38, 84, 80, ALWAYS), (6, 38, 70, 70, ALWAYS), (11, 41, 76, 70, ALWAYS)], 14),
        voice(39, 170, 300, 60, 1, [(1, 60, 50, 30, ALWAYS), (4, 60, 44, 30, ALWAYS), (7, 60, 48, 30, SECOND)], 9),
        voice(43, 130, 720, 60, 1, [(3, 60, 40, 30, ALWAYS), (7, 60, 36, 30, ALWAYS), (11, 60, 42, 30, ALWAYS), (14, 60, 34, 30, SECOND)], 16),
        voice(518, 230, 520, 90, 2, [(0, 74, 66, 70, ALWAYS), (3, 69, 58, 70, ALWAYS), (6, 72, 62, 70, ALWAYS), (11, 67, 56, 70, SECOND)], 16),
     )),
    ("Sunlit Choir Morning", (66, 0, 2, 250, 820, 0, 0, (380, 800, 330, 220, 0)),
     "C major: open voices in thirds, a dawn key, a hollow flute and a tiny bell on top, in a wide bright room.", (
        voice(113, 260, 320, 190, 8, held([60, 0, 64, 0, 62, 0, 67, 0], 62), 8),
        voice(117, 220, 680, 190, 8, held([67, 0, 72, 0, 71, 0, 74, 0], 56), 8),
        voice(123, 240, 500, 150, 8, held([55, 0, 59, 0, 57, 0, 55, 0], 58), 8),
        voice(69, 190, 400, 120, 4, [(0, 72, 60, 60, ALWAYS), (4, 76, 54, 60, ALWAYS), (8, 74, 58, 60, SECOND), (11, 79, 52, 60, ALWAYS), (14, 76, 50, 60, FILL)], 16),
        voice(238, 200, 560, 110, 4, [(0, 60, 62, 80, ALWAYS), (6, 64, 56, 80, ALWAYS), (10, 67, 58, 80, SECOND), (13, 62, 52, 80, ALWAYS)], 16),
        voice(42, 90, 740, 240, 4, [(5, 60, 36, 30, ALWAYS), (12, 60, 32, 30, SECOND)], 16),
     )),
    ("Low Orbit Drift", (30, 5, 6, 240, 880, 0, 0, (420, 760, 350, 500, 0)),
     "F whole tone: no beat. A breath that never stops, a low orbit and a sub every eight seconds, porcelain notes and two tiny ticks drift over it, with long echoes.", (
        voice(56, 300, 420, 150, 8, [(0, 53, 70, 100, ALWAYS), (2, 57, 62, 100, ALWAYS), (4, 55, 66, 100, ALWAYS), (6, 59, 60, 100, SECOND)], 8),
        voice(519, 220, 640, 200, 4, [(0, 77, 62, 60, ALWAYS), (3, 81, 56, 60, SECOND), (6, 79, 58, 60, ALWAYS), (9, 83, 54, 60, ALWAYS)], 11),
        voice(259, 400, 520, 180, 8, held([65, 63, 61, 59, 61, 63, 65, 67], 50), 8),
        voice(135, 300, 480, 0, 8, [(1, 29, 76, 100, ALWAYS), (3, 33, 68, 100, ALWAYS), (5, 31, 72, 100, ALWAYS), (7, 35, 66, 100, ALWAYS)], 8),
        voice(42, 60, 740, 240, 4, [(3, 60, 30, 30, ALWAYS), (10, 60, 26, 30, SECOND)], 15),
        voice(47, 50, 260, 200, 4, [(6, 60, 26, 30, ALWAYS), (12, 60, 24, 30, SECOND)], 13),
     )),
)

def extend_variety_25(tones, biomes, tone_fields, family):
    assert len(biomes) == FIRST_BIOME, "append after the 2.5 Night Worlds"
    for index, (name, settings, intent, voices) in enumerate(SCENES):
        tempo, root, scale, space, size, pitch, swing, fx = settings
        scene = deepcopy(biomes[64])
        scene.update(id=len(biomes), name=name, family=family, tempo=tempo, seed=0x25E00000 + index * 65537, root=root,
                     scale=scale, macro=[500, 0, 430, space], grain_size=size, grain_pos=(260 + index * 113) % 900,
                     grain_pitch=pitch, feedback=150 + index * 23, reverse=0, swing=swing, locked=1, quality=1,
                     intent=intent, introduced="2.5", sound_family=FAMILY, rule_fx=fx, rule_lengths=[], rule_events=[])
        add_voices(scene, voices, tones, tone_fields, 1.4)   # these scenes are sparse: +2.9 dB of voice level so the trim table needs less
        biomes.append(scene)
    assert len(biomes) == FIRST_BIOME + len(SCENES)
