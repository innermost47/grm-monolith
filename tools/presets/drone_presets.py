# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Factory presets of the instruments that hold drones: the first module plays the melody, the second holds the notes under it.

Usage: python tools/presets/drone_presets.py
Everything written here is a knob of the module. The drones are on its Drones page: their keys, their notes, and when they enter.
"""
from preset_file import HALL, write
from reed_presets import fingers, pipe, reed, vibrato

FROM_KEYS, WITH_PLAYING = 0, 1
FIRST_KEY = 36  # C2, out of the way of the melody
WHITE = [0, 2, 4, 5]


def drones(*notes, start=WITH_PLAYING, after=2.0, strength=70.0):
    """The notes held under the melody, each on a white key from C2. A parameter counts a pitch from 1: 0 is none."""
    held = {"drones": 1, "drone_start": start, "drone_after": after, "drone_strength": strength}
    for i, note in enumerate(notes):
        held[f"drone{i + 1}_key"] = FIRST_KEY + WHITE[i] + 1
        held[f"drone{i + 1}_note"] = note + 1
    return held


# The drone of a bagpipe: a cylinder with a single reed and no hole. Bore after the drones of a Highland pipe, 10.8 and 13.8 mm at the top (MIMEd,
# University of Edinburgh, 50279). Its reed is cut stiff and barely open, for it never changes its note (estimate).
def bourdon(lowest, bore=0.0060, **changes):
    return reed("Clarinet", **{**pipe(lowest, bore), "reed_hz": 1700.0, "reed_opening": 0.45, "reed_holes": 5000.0, "reed_attack": 45.0, "voicing": 0, "distance": 1.8, "pan": -0.2, **changes})


# A bag blows them all, without a tongue: a chanter never stops, and its fingers do the rest.
BAG = {"breathing": 0}  # endless: the bag gives the air while the piper breathes
CHANTER = {"reed_attack": 25.0, **fingers(8)}

PRESETS = {
    # One plays, the other breathes in a circle and holds the tonic: the dam.
    "Duduk": [reed("Duduk", **fingers(90), **vibrato(12, 5.0, 700)), reed("Duduk", **fingers(90), voicing=0, distance=2.0, pan=-0.25, **drones(57, after=3.0, strength=45.0))],
    "Cave Duduk": [reed("Duduk", **pipe(41, 0.0095), reed_hz=240.0, reed_air=0.45, reed_attack=110.0, reed_holes=700.0, **fingers(240), **vibrato(18, 3.4, 1100)),
                   reed("Duduk", **pipe(33, 0.0120), reed_hz=200.0, reed_ring=1.0, reed_air=0.3, reed_attack=300.0, reed_holes=500.0, voicing=0, distance=3.0, **drones(33, after=6.0, strength=50.0))],
    # A chanter of 359 mm (The Met, 501474), whose lowest note is under the tonic; two tenors an octave below it, a bass two octaves below. The reed
    # is the stiffest of all, and the loudest (estimate). Written in A, though the pipes of today sound a semitone above.
    "Highland Bagpipe": [reed("Shehnai", **pipe(67, 0.0100, 0.0026), reed_hz=2600.0, reed_opening=0.75, reed_air=0.03, reed_holes=2200.0, **BAG, **CHANTER),
                         bourdon(45, **BAG, **drones(57, 45, after=0.8, strength=80.0))],
    # Played indoors, from a bellows: a chanter of 368 mm, a throat of 4 mm, and three drones in D, the highest on its lowest note.
    "Uilleann Pipes": [reed("Oboe", **pipe(62, 0.0058, 0.0020), reed_hz=2400.0, reed_opening=0.55, reed_holes=1800.0, **BAG, **{**CHANTER, "blow_slide": 25}, **vibrato(10, 5.5, 350)),
                       bourdon(38, 0.0065, **BAG, **drones(62, 50, 38, after=1.2, strength=55.0))],
    # Three canes in one mouth that breathes in a circle: one holds, two play (Sardinia).
    "Launeddas": [reed("Clarinet", **pipe(60, 0.0055), reed_hz=1900.0, reed_ring=1.0, reed_opening=0.55, reed_air=0.08, reed_holes=2000.0, voicing=0, **CHANTER),
                  bourdon(43, 0.0060, **drones(43, after=1.0, strength=65.0))],
    # A second shehnai holds the tonic, from the first note of the raga to the last: the sur.
    "Shehnai and Sur": [reed("Shehnai", **fingers(130), **vibrato(14, 5.8, 350)), reed("Shehnai", voicing=0, distance=2.2, pan=0.25, **drones(60, after=4.0, strength=40.0))],
}


if __name__ == "__main__":
    for name, modules in PRESETS.items():
        write(name, modules, HALL)
    print(len(PRESETS), "presets written")
