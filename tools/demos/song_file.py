# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 Anthony Charretier
"""Writes a demo song (assets/demos/*.grmdemo): an instrument of a factory preset for each module, what changes on it, the
room, and one phrase for each track. Read by src/core/projects/DemoSongs.cpp."""
import os
import sys
import xml.etree.ElementTree as ET

ROOT = os.path.join(os.path.dirname(__file__), "..", "..")
OUT_DIR = os.path.join(ROOT, "assets", "demos")
sys.path.insert(0, os.path.join(ROOT, "tools", "presets"))
from preset_file import read  # noqa: E402

PLACE = ("pan", "distance", "out_mix")  # of a module in its preset: they do not go with its sound (ModuleSounds::carries)
HALL = {"coup_room": 12.0, "coup_walls": 3, "coup_floor": 3, "coup_ceiling": 3, "coup_furnish": 0.35}
THREADS = {"coup_1_2": 0.5}  # the first two instruments answer each other a little
PITCH_SPAN = 48.0  # semitones of the Tune knob, from one end to the other (PARAM_PITCH_MIN, PARAM_PITCH_MAX)
KNOBS = {"tune": "pitch", "breath": "force"}


class Track:
    """What one module plays, in quarter notes."""

    def __init__(self, drone=False, chords=False):
        """`chords`: the notes that overlap ring together, as under a keyboard; otherwise they slide into each other."""
        self.notes, self.curves, self.drone, self.chords, self.at = [], {}, drone, chords, 0.0

    def note(self, start, length, key, velocity):
        self.notes.append((start, length, key, max(0.05, min(1.0, velocity))))

    def play(self, length, key, velocity, held=1.0):
        """The next note; `held`: the part of its time it sounds, above 1 it slides into the next one."""
        if key is not None:
            self.note(self.at, length * held, key, velocity)
        self.at += length

    def curve(self, knob, points):
        """Points (time, travel of the knob from 0 to 1[, bend])."""
        self.curves.setdefault(KNOBS.get(knob, knob), []).extend(points)

    def tune(self, points):
        """Points (time, semitones[, bend])."""
        self.curve("tune", [(t, 0.5 + st / PITCH_SPAN, *bend) for t, st, *bend in points])

    def pull(self, start, reach, by, last=0.0):
        """A string pulled aside, or let go: it starts `by` semitones away and arrives after `reach`."""
        self.tune([(start - 0.002, last), (start, by), (start + reach, 0.0, 0.0)])

    def switch(self, knob, start, length):
        if KNOBS.get(knob, knob) not in self.curves:  # a curve keeps its first value before it
            self.curve(knob, [(0.0, 0.0)])
        self.curve(knob, [(start, 1.0), (start + length, 0.0)])


def place(preset, module):
    if not preset or preset.startswith("strings:"):
        return {}
    modules, shared = read(preset)
    found = {key: float(modules[module][key]) for key in PLACE if key in modules[module]}
    # The master level of a preset holds for all it plays: here each instrument brings its own.
    return {**found, "gain": float(modules[module].get("gain", 0.0)) + float(shared.get("coup_level", 0.0))}


def write(rank, name, tells, look, source, bpm, length, modules, room):
    """`modules`: None, or (preset, its module, {knob: value}, Track); "strings:1" in place of a preset is the instrument built from
    that string set (StringSet), "" a body of its own. `look`: what is worth opening. `length`: quarters."""
    song = ET.Element("DEMO", rank=str(rank), name=name, tells=tells, look=look, source=source)
    room_xml = ET.SubElement(song, "ROOM")
    for key, value in sorted({**THREADS, **room}.items()):
        ET.SubElement(room_xml, "PARAM", id=key, value=repr(float(value)))
    sequencer = ET.Element("SEQUENCER", bpm=str(float(bpm)), edited="0")
    pattern = ET.SubElement(sequencer, "PATTERN", index="0", meter="0", tempo=str(float(bpm)), timingEdited="1")
    for i, module in enumerate(modules):
        if module is None:
            continue
        preset, rank_there, knobs, track = module
        xml = ET.SubElement(song, "MODULE", index=str(i), preset=preset, module=str(rank_there))
        base = place(preset, rank_there)
        knobs = {**base, **knobs, "gain": base.get("gain", 0.0) + knobs.get("gain", 0.0)}
        for key, value in knobs.items():
            ET.SubElement(xml, "PARAM", id=key, value=repr(float(value)))
        if track is None:
            continue
        lane = ET.SubElement(pattern, "TRACK", index=str(i))
        phrase = ET.SubElement(lane, "PHRASE", on="1", moves="0", length=repr(float(length)), loop="1", to=repr(float(length)), **{"from": "0.0"})
        if track.drone:
            phrase.set("drone", "1")
        if track.chords:
            phrase.set("chords", "1")
        for start, held, key, velocity in sorted(track.notes):
            ET.SubElement(phrase, "NOTE", at=f"{start:.4f}", length=f"{min(held, length - start):.4f}", note=str(key), vel=f"{velocity:.3f}")
        for knob, points in track.curves.items():
            kept = sorted(points, key=lambda p: p[0])
            text = ";".join(f"{t:.4f} {v:.5f}" + (f" {bend[0]:.3f}" if bend and bend[0] else "") for t, v, *bend in kept if 0.0 <= t <= length)
            ET.SubElement(phrase, "CURVE", knob=knob).text = text
    song.append(sequencer)
    ET.indent(song, " ")
    os.makedirs(OUT_DIR, exist_ok=True)
    ET.ElementTree(song).write(os.path.join(OUT_DIR, name + ".grmdemo"), encoding="utf-8", xml_declaration=True)
    print(f"{name}: {length * 60.0 / bpm:.0f} s, {sum(len(m[3].notes) for m in modules if m and m[3])} notes")
