"""2.5 development: eight dark Biomes ("Night Worlds"), each a different musical idea, not a lower filter.

Append-only data for the existing engines: no DSP, buffer or saved-patch format change; no new tones. The models are the cheap ones
(bass, kick, hat, vowel, silk, copper, felt, choir, bowed: admission weight 8-11), so a scene stays well under the admission guard.
What differs between them is the music: scale (phrygian, harmonic minor, double harmonic, harmonic major, pentatonic), metre (a funeral
march, odd lengths 5/7/9/11/13 against each other, a waltz, a dub bar, a train that never changes), who carries the line (voices in fifths,
an organ, a bowed bass, plucked felt, sub and metal) and how much room there is.
"""
from copy import deepcopy
from step_worlds_20 import ALWAYS, FIRST, SECOND, FILL, add_voices, voice

FAMILY = "Night Worlds"
SHORT = "NIGHT WORLDS"
FIRST_BIOME = 300

def held(notes, velocity=66):
    return [(k, note, velocity - (k % 3) * 3, 100, ALWAYS) for k, note in enumerate(notes) if note]

# tone IDs (existing): kicks 1 Deep Pillow, 2 Round Sub, 5 Dub Heart, 9 Thud Room; snares 18 Muted Rim, 28 Rain Stick, 29 Low Rattle;
# hats 34 Dry Leaf, 37 Open Air, 38 Fine Rain, 44 Steam Hat; bass 128 Velvet Foundation, 139 Night Floor, 520 Velvet Sub, 537 Smoked Sub,
# 656 Cellar Sub, 659 Tape Sub Hum; choir 119 Deep Fifth, 120 Minor Moss, 124 Night Voices; vowels 579 Hush Vowel, 580 Chapel Formant,
# 614 Twilit Ooh, 629 Under-Ice Choir; silk 544 Low Voltage Silk, 612 Smoke Silk; copper 549 Low Bronze Gong, 553 Soft Alloy, 555 Muted Thumb Bell;
# bowed 421 Low Bow Cloud, 427 Threaded Harmonics, 492 Cello Beneath Moss, 495 Long Harmonic Bow, 660 Cello Parlour; felt 516 Wool Marimba,
# 567 Felt Drip, 605 Felt Fundamental; aero 434 Long Air Shelter.
# (tempo, root, scale, space, grain size, grain pitch, swing, (FX level, room time <= 850, delay ms 40..350, feedback, noise))   (md_validate: delay 40..350)
SCENES = (
    ("Obsidian Procession", (44, 2, 7, 240, 860, -12, 0, (340, 830, 340, 210, 0)),
     "D phrygian: a slow march. A deep heartbeat, a distant bronze gong, low voices in fifths and a bow that leans on the flat second.", (
        voice(2, 560, 500, 0, 4, [(0, 36, 90, 90, ALWAYS), (2, 36, 70, 80, ALWAYS), (8, 36, 88, 90, ALWAYS), (10, 36, 68, 80, ALWAYS), (13, 36, 52, 70, SECOND)]),
        voice(549, 300, 400, 220, 8, [(0, 38, 80, 100, ALWAYS), (4, 38, 66, 100, SECOND)], 8),
        voice(119, 260, 330, 150, 8, held([50, 50, 51, 51, 50, 50, 53, 51], 66), 8),
        voice(124, 200, 680, 200, 8, held([62, 62, 63, 63, 62, 62, 65, 63], 56), 8),
        voice(421, 220, 520, 130, 8, [(0, 38, 70, 100, ALWAYS), (4, 39, 64, 100, ALWAYS)], 8),
        voice(34, 55, 740, 240, 2, [(5, 60, 30, 30, ALWAYS), (13, 60, 26, 30, SECOND)]),
     )),
    ("Black Water Organ", (38, 0, 9, 260, 900, 0, 0, (360, 840, 340, 200, 0)),
     "C harmonic minor: a chapel drone and a vowel swell over a sub hum, felt drops fall into black water.", (
        voice(655, 280, 400, 130, 8, held([48, 48, 48, 48, 55, 55, 51, 50], 66), 8),
        voice(580, 220, 660, 190, 8, held([60, 60, 63, 63, 59, 59, 67, 62], 58), 8),
        voice(659, 320, 480, 0, 8, held([36, 36, 36, 36, 43, 43, 39, 38], 70), 8),
        voice(567, 190, 300, 260, 2, [(3, 72, 52, 60, ALWAYS), (8, 75, 48, 56, SECOND), (13, 71, 46, 54, FILL), (15, 67, 44, 52, SECOND)]),
        voice(612, 130, 540, 200, 8, held([55, 55, 59, 59, 60, 60, 59, 58], 52), 8),
        voice(37, 55, 760, 280, 4, [(6, 60, 28, 40, ALWAYS), (14, 60, 24, 40, SECOND)]),
     )),
    ("Basalt Seven", (62, 6, 1, 220, 760, 0, 0, (300, 640, 300, 230, 0)),
     "F-sharp minor: five voices in five different lengths (7, 9, 5, 11, 13) pull against a slow bowed floor, so the pattern takes minutes to come back.", (
        voice(9, 420, 500, 0, 2, [(0, 36, 92, 100, ALWAYS), (3, 36, 76, 100, ALWAYS), (5, 36, 70, 100, SECOND)], 7),
        voice(139, 340, 480, 0, 2, [(0, 30, 84, 80, ALWAYS), (2, 30, 66, 70, ALWAYS), (5, 33, 76, 80, ALWAYS), (7, 28, 70, 80, SECOND)], 9),
        voice(555, 330, 700, 130, 2, [(0, 54, 72, 40, ALWAYS), (2, 57, 64, 40, ALWAYS), (3, 61, 66, 40, SECOND)], 5),
        voice(29, 150, 350, 60, 2, [(4, 60, 62, 40, ALWAYS), (9, 60, 54, 40, SECOND)], 11),
        voice(34, 70, 740, 150, 1, [(1, 60, 38, 30, ALWAYS), (5, 60, 30, 30, ALWAYS), (8, 60, 34, 30, SECOND), (11, 60, 28, 30, ALWAYS)], 13),
        voice(421, 280, 560, 120, 8, held([42, 42, 45, 45, 41, 41, 45, 44], 62), 8),
     )),
    ("Coal Lullaby", (50, 9, 1, 230, 800, 0, 40, (300, 760, 300, 190, 0)),
     "A minor in three: a felt lullaby over a plucked bass and a cello, a hushed hum above, rain far away.", (
        voice(605, 260, 400, 190, 4, [(0, 57, 70, 80, ALWAYS), (2, 60, 58, 70, ALWAYS), (4, 64, 62, 80, ALWAYS), (6, 60, 54, 70, ALWAYS), (8, 59, 60, 80, SECOND), (10, 57, 52, 70, ALWAYS)], 12),
        voice(516, 200, 620, 110, 4, [(0, 45, 72, 60, ALWAYS), (3, 52, 56, 60, ALWAYS), (6, 48, 64, 60, ALWAYS), (9, 52, 54, 60, SECOND)], 12),
        voice(660, 230, 360, 110, 8, held([45, 45, 48, 48, 43, 43, 47, 45], 60), 8),
        voice(656, 300, 480, 0, 8, [(0, 33, 70, 100, ALWAYS), (4, 31, 64, 100, ALWAYS)], 8),
        voice(579, 120, 700, 220, 8, held([69, 69, 72, 72, 71, 71, 67, 69], 46), 8),
        voice(38, 55, 760, 220, 1, [(1, 60, 30, 30, ALWAYS), (6, 60, 26, 28, SECOND), (10, 60, 30, 30, ALWAYS)], 12),
     )),
    ("Tar Pit Dub", (84, 4, 4, 200, 700, 0, 20, (400, 560, 330, 540, 0)),
     "E minor pentatonic: one slow dub bar. A heavy heart and a rim, a sub line, metal stabs that throw long echoes and a steam hat on the off-beats.", (
        voice(5, 440, 500, 0, 1, [(0, 40, 92, 100, ALWAYS), (7, 40, 72, 90, ALWAYS), (10, 40, 80, 90, ALWAYS)], 16),
        voice(18, 260, 380, 60, 1, [(8, 60, 82, 50, ALWAYS), (15, 60, 50, 40, FILL)], 16),
        voice(128, 380, 480, 0, 1, [(0, 28, 88, 70, ALWAYS), (3, 28, 70, 55, ALWAYS), (6, 31, 78, 60, ALWAYS), (10, 33, 72, 60, ALWAYS), (12, 28, 76, 60, SECOND)], 16),
        voice(553, 340, 700, 260, 1, [(4, 52, 62, 35, ALWAYS), (12, 55, 58, 35, SECOND)], 16),
        voice(44, 90, 620, 120, 1, [(2, 60, 44, 30, ALWAYS), (6, 60, 40, 30, ALWAYS), (10, 60, 46, 30, ALWAYS), (14, 60, 38, 30, ALWAYS)], 16),
        voice(612, 210, 330, 180, 8, held([52, 52, 55, 55, 50, 50, 55, 52], 50), 8),
     )),
    ("Cathedral Undertow", (36, 7, 10, 280, 900, -12, 0, (420, 850, 350, 230, 0)),
     "G double harmonic minor: no beat at all. A bowed bass, harmonics and an under-ice choir turn in a huge room, a bronze gong now and then.", (
        voice(495, 300, 420, 140, 8, held([43, 43, 43, 43, 44, 44, 43, 43], 64), 8),
        voice(427, 150, 660, 220, 8, held([67, 67, 68, 68, 67, 67, 71, 68], 48), 8),
        voice(629, 220, 520, 180, 8, held([55, 55, 56, 56, 55, 55, 59, 56], 56), 8),
        voice(549, 260, 380, 240, 8, [(0, 31, 80, 100, ALWAYS)], 8),
        voice(434, 90, 740, 280, 8, held([67, 0, 68, 0, 67, 0, 71, 0], 40), 8),
        voice(537, 280, 480, 0, 8, held([31, 31, 31, 31, 32, 32, 31, 31], 66), 8),
     )),
    ("Midnight Freight", (58, 11, 1, 250, 740, 0, 0, (320, 560, 280, 240, 30)),
     "B minor: a train that never changes. A steady chug, rails of steam and noise, metal on the joints and a drone that moves a third.", (
        voice(9, 400, 500, 0, 2, [(0, 35, 90, 90, ALWAYS), (4, 35, 76, 90, ALWAYS), (8, 35, 88, 90, ALWAYS), (12, 35, 74, 90, ALWAYS), (14, 35, 60, 80, SECOND)], 16),
        voice(28, 150, 380, 120, 1, [(2, 60, 56, 40, ALWAYS), (5, 60, 50, 40, ALWAYS), (8, 60, 58, 40, ALWAYS), (11, 60, 50, 40, ALWAYS), (14, 60, 54, 40, ALWAYS)], 16),
        voice(553, 310, 700, 160, 2, [(3, 59, 70, 45, ALWAYS), (11, 62, 66, 45, ALWAYS)], 16),
        voice(537, 300, 480, 0, 4, [(0, 35, 80, 100, ALWAYS), (4, 35, 70, 100, ALWAYS)], 8),
        voice(544, 250, 560, 150, 8, held([47, 47, 47, 47, 50, 50, 45, 45], 56), 8),
        voice(44, 70, 640, 130, 1, [(0, 60, 40, 30, ALWAYS), (2, 60, 36, 30, ALWAYS), (4, 60, 40, 30, ALWAYS), (6, 60, 36, 30, ALWAYS), (8, 60, 40, 30, ALWAYS), (10, 60, 36, 30, ALWAYS), (12, 60, 40, 30, ALWAYS), (14, 60, 36, 30, ALWAYS)], 16),
     )),
    ("Ash Garden Chorale", (42, 3, 11, 250, 840, 0, 0, (340, 800, 340, 200, 0)),
     "E-flat harmonic major: a four-part chorale of voices, a cello under it, two far bells and a soft hum.", (
        voice(579, 260, 320, 190, 8, held([70, 70, 72, 72, 70, 70, 67, 70], 62), 8),
        voice(614, 220, 680, 190, 8, held([67, 67, 67, 67, 66, 66, 67, 67], 58), 8),
        voice(120, 230, 500, 150, 8, held([60, 60, 62, 62, 59, 59, 60, 60], 58), 8),
        voice(492, 260, 440, 110, 8, held([39, 39, 38, 38, 35, 35, 39, 39], 62), 8),
        voice(555, 120, 720, 300, 8, [(6, 87, 50, 40, ALWAYS), (13, 91, 44, 40, SECOND)], 16),
        voice(659, 300, 480, 0, 8, held([27, 27, 27, 27, 26, 26, 27, 27], 62), 8),
     )),
)

def extend_dark_25(tones, biomes, tone_fields, family):
    assert len(biomes) == FIRST_BIOME, "append after the 2.4 library"
    for index, (name, settings, intent, voices) in enumerate(SCENES):
        tempo, root, scale, space, size, pitch, swing, fx = settings
        scene = deepcopy(biomes[64])
        scene.update(id=len(biomes), name=name, family=family, tempo=tempo, seed=0x25D00000 + index * 65537, root=root,
                     scale=scale, macro=[500, 0, 430, space], grain_size=size, grain_pos=(300 + index * 97) % 900,
                     grain_pitch=pitch, feedback=160 + index * 21, reverse=0, swing=swing, locked=1, quality=1,
                     intent=intent, introduced="2.5", sound_family=FAMILY, rule_fx=fx, rule_lengths=[], rule_events=[])
        add_voices(scene, voices, tones, tone_fields, 1)
        biomes.append(scene)
    assert len(biomes) == FIRST_BIOME + len(SCENES)
