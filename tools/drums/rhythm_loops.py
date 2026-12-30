# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Rhythm loops of the factory percussion, to judge them in a musical context.

Writes <preset>.wav, the phrase repeated for at least 30 s, and <preset>.mid, one turn to loop in a DAW or the plugin.

The Arabic rhythms (maqsum, saidi, malfuf) and the tabla thekas (teental, keherwa) are the common textbook ones. The
djembe, daf and bell parts, the variations and the fills are written in the style of each instrument, not transcribed.

Usage: python tools/drums/rhythm_loops.py <new or existing folder> [preset...]
Build GrmMonolithTests first. An existing WAV is never overwritten.
"""
import os
import random
import struct
import subprocess
import sys
from dataclasses import dataclass, field

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RENDERER = os.path.join(ROOT, "build", "tests", "GrmMonolithTests_artefacts", "Release", "GrmMonolithTests.exe")
SHORTEST_SECONDS, TAIL_SECONDS, START_SECONDS = 30.0, 2.5, 0.1
TICKS = 480
JITTER_SECONDS, JITTER_VELOCITY = 0.004, 0.04
DOWNBEAT, BEAT, OFFBEAT, WEAK = 0.95, 0.86, 0.75, 0.64
ONCE_PER_NOTE = 8  # of CADENCES in src/core/drums/ShakeConstants.hpp


@dataclass
class Note:
    beat: float
    length: float
    key: int
    velocity: float


@dataclass
class Loop:
    """A bar is a string of beats; the characters of a beat share it equally, '-' is a rest."""

    tempo: float
    keys: dict
    bars: list
    ghosts: str = ""  # strokes played softer
    lengths: dict = field(default_factory=dict)  # beats; the others last one step
    overrides: str = ""

    @property
    def beats(self):
        return sum(len(bar.split()) for bar in self.bars)

    def turn(self, rng):
        """The phrase once: it swells from its first bar to its last, and no two strokes are the same."""
        notes, start = [], 0
        for index, bar in enumerate(self.bars):
            swell = 0.72 + 0.28 * index / max(1, len(self.bars) - 1)
            for beat, group in enumerate(bar.split()):
                for step, stroke in enumerate(group):
                    if stroke == "-":
                        continue
                    place = step / len(group)
                    accent = DOWNBEAT if beat + step == 0 else BEAT if step == 0 else OFFBEAT if place == 0.5 else WEAK
                    velocity = accent * swell * (0.6 if stroke in self.ghosts else 1.0) + rng.gauss(0.0, JITTER_VELOCITY)
                    late = rng.gauss(0.0, JITTER_SECONDS) * self.tempo / 60.0
                    length = self.lengths.get(stroke, 0.9 / len(group))
                    notes.append(Note(max(0.0, start + beat + place + late), length, self.keys[stroke], min(1.0, max(0.08, velocity))))
            start += len(bar.split())
        return notes


DJEMBE = {"B": 48, "b": 49, "T": 50, "t": 51, "M": 53, "S": 52, "s": 54, "C": 55, "c": 56, "P": 57, "f": 59}
DARBOUKA = {"D": 48, "m": 49, "T": 50, "t": 51, "K": 52, "k": 54, "S": 53, "P": 55, "r": 56, "o": 58, "n": 57, "R": 59}
DAF = {"D": 48, "m": 49, "T": 50, "t": 51, "K": 52, "k": 54, "P": 53, "G": 55, "r": 56, "o": 58, "d": 57, "n": 59}
# A Dha, I Dhin, U Dhun, N Na, i Tin, u Tun, T Te, t Ti, G Ge, g Ge sliding up, K Ke
TABLA = {"A": 57, "I": 58, "U": 59, "N": 50, "i": 52, "u": 53, "T": 54, "t": 55, "G": 48, "g": 49, "K": 51}
TEENTAL = ["A I I A", "A I I A", "A i i N", "N I I A"]
KEHERWA = "AG Nt NK IN"

LOOPS = {
    "Djembe": Loop(112, DJEMBE, [
        "B--S --Tt B--S --Tt", "B--S --Tt B-bS --Tt", "B--S -bTt B-S- -fTt", "BfSf sfTt BfSf TtS-",
        "B--S --Tt B--S --Tt", "P-fP --Tt P--C -cTt", "B-Ss -bTt B-Ss -bTt", "SsSs TtTt B-S- SsB-"], "f"),
    "Darbouka": Loop(104, DARBOUKA, [
        "D-T- --T- D--- T---", "D-Tk tkT- D-tk T-tk", "D-Tk tkT- Dktk Tktk", "D-T- tkTk D-S- T-tk",  # maqsum
        "D-T- --D- D--- T---", "D-Tk tkD- Dktk T-tk",  # saidi
        "D--T --T- D--T --T-", "D-ro roT- SkTk R-T-"], "tkro"),  # malfuf, fill
    "Daf": Loop(92, DAF, [
        "D-tk T-tk D-D- T-tk", "D-tk T-tk DkD- T-K-", "D--- T-T- D-D- T---", "D-tk TkT- D-Dk TkTk",
        "D-G- T-G- D-D- T-G-", "D-ro T-ro D-D- T-ro", "DktK tkTk DktK tkTk", "D-D- T-T- roro D---"], "tkro"),
    "Tabla": Loop(132, TABLA, TEENTAL + TEENTAL[:3] + ["N I IA TtKT"] + [
        "AA tT AA iN", "NN tT AA IN", "AG Nt NK IN", KEHERWA, "AG Nt NK gN", "AG TtKT NK IN",
        "AtTA tTA- AtTA tTA-", "AtTA tTU- g- A-"], "TtK"),
    "Tambourine": Loop(108, {"C": 48, "x": 59, "X": 59}, [
        "X-x- C-x- X-x- C-x-", "X-xx C-x- X-xx C-x-", "Xxxx Cxxx Xxxx Cxxx", "X--x C-x- -xX- C-CC"], "x",
        overrides=f"m1_shake_sync={ONCE_PER_NOTE}"),
    "Sleigh Bells": Loop(120, {"X": 60, "x": 60}, [
        "X x X x", "X- xx X- xx", "Xx Xx Xx Xx", "Xxxx X-x- Xxxx X---"], "x", overrides=f"m1_shake_sync={ONCE_PER_NOTE}"),
    "Ghungroo": Loop(96, {"X": 60, "x": 62}, [
        "X x X x", "X- xX x- Xx", "Xx Xx Xx Xx", "XxXx X-x- XxXx X---"], "x",
        overrides=f"m1_shake_sync={ONCE_PER_NOTE},m2_shake_sync={ONCE_PER_NOTE}"),
    "Manjira": Loop(92, {"O": 60, "c": 60}, [
        "O cc O cc", "O -c cc cc", "O cc O cc", "Oc cO cc O"], "c", {"O": 0.8, "c": 0.1}),
}


def write_midi(path, loop, notes):
    events = []
    for note in notes:
        on = round(note.beat * TICKS)
        events += [(on, 1, note.key, round(127 * note.velocity)), (max(on + 1, round((note.beat + note.length) * TICKS)), 0, note.key, 0)]

    def variable(value):
        digits = [value & 0x7F]
        while value := value >> 7:
            digits.append(value & 0x7F | 0x80)
        return bytes(reversed(digits))

    track, now = b"\0\xff\x51\x03" + round(60e6 / loop.tempo).to_bytes(3, "big"), 0
    for tick, on, key, velocity in sorted(events):
        track += variable(tick - now) + bytes([0x90 if on else 0x80, key, velocity])
        now = tick
    track += variable(max(0, loop.beats * TICKS - now)) + b"\xff\x2f\0"
    with open(path, "wb") as f:
        f.write(b"MThd" + struct.pack(">IHHH", 6, 0, 1, TICKS) + b"MTrk" + struct.pack(">I", len(track)) + track)


def render(preset, loop, folder):
    rng = random.Random(preset)
    second = 60.0 / loop.tempo
    turns = -int(-SHORTEST_SECONDS // (loop.beats * second))
    played = [loop.turn(rng) for _ in range(turns)]
    write_midi(os.path.join(folder, preset + ".mid"), loop, played[0])
    events = []
    for index, notes in enumerate(played):
        for note in notes:
            start = START_SECONDS + (index * loop.beats + note.beat) * second
            events += [(start, f"on {note.key} {note.velocity:.2f}"), (start + note.length * second, f"off {note.key}")]
    seconds = turns * loop.beats * second + TAIL_SECONDS
    command = [RENDERER, "--render", preset, "--out", os.path.join(folder, preset + ".wav"), "--seconds", f"{seconds:.2f}",
               "--events", ";".join(f"{time:.3f} {event}" for time, event in sorted(events))]
    if loop.overrides:
        command += ["--set", loop.overrides]
    subprocess.run(command, check=True)


if __name__ == "__main__":
    os.makedirs(sys.argv[1], exist_ok=True)
    for name in sys.argv[2:] or LOOPS:
        render(name, LOOPS[name], sys.argv[1])
