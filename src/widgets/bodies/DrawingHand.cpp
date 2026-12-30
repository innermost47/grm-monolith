// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/bodies/DrawingHand.h"
#include <algorithm>
#include "PluginProcessor.h"
#include "core/midi/KeyRangeConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/sympathetic/SitarKeys.hpp"
#include "core/strings/StringSetSolver.h"
#include "core/tuning/Tuning.h"
#include "models/midi/Voicing.hpp"

using namespace instrument;

DrawingHand::DrawingHand(UiContext &context, int m)
	: ui(context), module(m), prefix(ParameterRegistry::modulePrefix(m)), kit(context.processor, m), note(SEQ_DEFAULT_NOTES[m])
{
}

float DrawingHand::knob(const juce::String &suffix) const { return ui.state.getRawParameterValue(prefix + suffix)->load(); }

int DrawingHand::keyOf(double hz) const
{
	const int octaves = knob("keytrack") >= 0.5f ? juce::roundToInt(knob(keyrange::OCTAVE_ID)) - keyrange::OCTAVES : 0;
	return juce::jlimit(MIDI_NOTE_MIN, MIDI_NOTE_MAX, juce::roundToInt(Tuning::noteOf(hz) - knob("pitch")) - octaves * OCTAVE_SEMITONES);
}

void DrawingHand::listen(float hz)
{
	if (hz > 0.0f && !down)
		note = keyOf(hz);
}

// A module that keeps to one string has no other to play.
bool DrawingHand::plays(const ui::TouchLine &line) const
{
	const int kept = juce::roundToInt(knob("string_course"));
	return line.on != ui::TouchLine::On::String || kept == 0 || line.string == kept - 1;
}

int DrawingHand::nearest(const Lines &lines, juce::Point<float> place) const
{
	int found = -1;
	float best = 0.0f;
	for (std::size_t i = 0; i < lines.size(); ++i)
		if (const float far = lines[i].nearestTo(place).getDistanceFrom(place); plays(lines[i]) && (found < 0 || far < best))
		{
			best = far;
			found = static_cast<int>(i);
		}
	return found;
}

void DrawingHand::touch(const Lines &lines, juce::Point<float> place)
{
	down = true;
	last = place;
	const int line = nearest(lines, place);
	if (line < 0) // a throat is not struck anywhere
		return press(note, {});
	const auto &one = lines[static_cast<std::size_t>(line)];
	const float share = one.shareAt(place);
	if (one.on != ui::TouchLine::On::Body)
		last = one.at(share); // it is on it now, and does not cross it as it goes away
	pluck(one, share);
}

void DrawingHand::sweep(const Lines &lines, juce::Point<float> place)
{
	const auto from = std::exchange(last, place);
	std::vector<std::pair<float, const ui::TouchLine *>> crossed; // in the order it meets them
	for (const auto &line : lines)
	{
		if (line.on == ui::TouchLine::On::Body || !plays(line))
			continue;
		const float before = line.side(from), after = line.side(place);
		if (before != 0.0f && before * after <= 0.0f)
			crossed.emplace_back(before / (before - after), &line);
	}
	std::sort(crossed.begin(), crossed.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
	for (const auto &[when, line] : crossed)
		pluck(*line, line->shareAt(from + (place - from) * when));
}

void DrawingHand::pluck(const ui::TouchLine &line, float share)
{
	StepTouch how;
	how.strikeZone = share;
	how.onBody = line.on != ui::TouchLine::On::Drone;
	if (line.on == ui::TouchLine::On::Drone)
	{
		for (int gesture = 0; gesture < sitar::ROW; ++gesture)
			if (sitar::defaultKey(gesture) == chikari::KEYS[line.string])
				press(juce::roundToInt(knob(sitar::id(gesture))), how);
		return;
	}
	if (line.on == ui::TouchLine::On::String)
		return press(keyOf(StringSetSolver::wire(static_cast<StringSet>(juce::roundToInt(knob("string_set"))), line.string).hz), how);
	if (line.flat <= 0.0f)
		return press(note, how);
	const int pad = kit.plays() ? kit.padAt(share) : -1;
	how.strikeZone = kit.zoneAt(pad, share);
	press(pad >= 0 ? instrument::DrumKit::keyOf(pad) : note, how);
}

void DrawingHand::press(int key, const StepTouch &how)
{
	const auto voicing = static_cast<Voicing>(juce::roundToInt(knob("voicing")));
	const bool alone = voicing == Voicing::Mono || voicing == Voicing::MonoLegato;
	HeldKey *finger = nullptr;
	for (auto &one : fingers)
	{
		if (alone || one->note() == key)
			one->lift();
		if (finger == nullptr && one->note() < 0)
			finger = one.get();
	}
	if (finger == nullptr)
		finger = fingers.emplace_back(std::make_unique<HeldKey>(ui, module)).get();
	finger->press(key, SEQ_DEFAULT_VELOCITY, 0.0, how);
}

void DrawingHand::leave()
{
	down = false;
	for (auto &finger : fingers)
		if (finger->note() >= 0)
			finger->letGo(HeldKey::SPEAKS);
}
