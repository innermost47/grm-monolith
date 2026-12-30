// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "support/stage/EditorHarness.hpp"
#include "widgets/sequencer/steps/StepEditor.h"
#include <cmath>
#include <cstdio>

// The curves of the steps through real mouse gestures, in the window that also picks a step's note.
int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("curve-test"));
	GrmMonolithPluginEditor editor(*processor);
	flushChanges();
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};

	auto &data = processor->getSequencerData();
	for (int s = 0; s < instrument::SEQ_STEPS; ++s)
		data.steps(0)[static_cast<size_t>(s)].gate.store(s % 4 != 3);
	auto *track = named<TrackLane>(editor, "m1_track");
	if (!track)
		return 1;
	// The note of the third step of the first track.
	const auto note = track->noteBounds(2).getCentre();
	dragMouse(*track, note, note);
	flushChanges();
	auto *window = findVisible<StepEditor>(editor, [](const auto &) { return true; });
	auto *lanes = named<StepCurveLanes>(editor, "Step curves");
	auto *knob = named<juce::ComboBox>(editor, "Step curve 1");
	check(window && lanes && knob && findVisible<NoteGridPicker>(*window, [](const auto &) { return true; }), "a step's note opens its window, with the curves below");
	if (!window || !lanes || !knob)
		return 1;

	const float width = static_cast<float>(lanes->getWidth()), row = static_cast<float>(lanes->getHeight()) / StepCurveLanes::LANES;
	const float left = width * 0.3f + 4.0f, bar = (width - left) / instrument::SEQ_STEPS;
	const auto at = [&](int lane, int step, float height)
	{ return juce::Point<float>(left + (static_cast<float>(step) + 0.5f) * bar, row * static_cast<float>(lane + 1) - (row - 4.0f) * height); };
	constexpr int FREE = StepCurveLanes::OWN; // the first curve with a menu
	const auto &third = data.steps(0)[2];
	const auto share = [&](int step) { return data.steps(0)[static_cast<size_t>(step)].curves[0].load(); };

	check(knob->getSelectedId() == instrument::StepCurves::DAMPER + 1, "the first free curve is on the damper");
	dragMouse(*lanes, at(FREE + 1, 0, 0.5f), at(FREE + 1, 4, 0.5f));
	check(third.curves[1].load() == 1.0f, "a curve without a knob cannot be drawn");
	dragMouse(*lanes, at(StepCurveLanes::Strike, 2, 0.8f), at(StepCurveLanes::Strike, 2, 0.8f));
	dragMouse(*lanes, at(StepCurveLanes::Hardness, 2, 0.3f), at(StepCurveLanes::Hardness, 2, 0.3f));
	check(std::abs(third.strikeZone.load() - 0.8f) < 0.05f && std::abs(third.hardness.load() - 0.3f) < 0.05f, "where it strikes and how hard have their curves");
	const auto back = at(StepCurveLanes::Strike, 2, 0.8f);
	lanes->mouseDown(mouse(*lanes, back, back, juce::ModifierKeys(juce::ModifierKeys::rightButtonModifier), 1, false));
	lanes->mouseUp(mouse(*lanes, back, back, {}, 1, false));
	check(third.strikeZone.load() == instrument::SEQ_ARTICULATION_INHERIT, "a right click gives them back to the module");
	knob->setSelectedId(instrument::LfoForce + 1, juce::sendNotificationSync);
	check(data.curveTargets(0)[0].load() == instrument::LfoForce, "the menu gives the curve its knob");
	dragMouse(*lanes, at(FREE, 0, 0.02f), at(FREE, 15, 0.98f));
	bool rising = true;
	for (int s = 1; s < instrument::SEQ_STEPS; ++s)
		rising &= share(s) > share(s - 1);
	check(rising && share(0) < 0.1f && share(15) > 0.9f, "one drag draws a rise over the whole bar, without a hole");
	dragMouse(*lanes, at(0, 5, 0.5f), at(0, 5, 0.5f));
	check(std::abs(data.steps(0)[5].velocity.load() - 0.5f) < 0.05f, "the first curve is the velocity");
	check(processor->edits().move(false) && data.steps(0)[5].velocity.load() == instrument::SEQ_DEFAULT_VELOCITY && processor->edits().move(false) && share(0) == 1.0f,
		"each drag is one undo");
	processor->edits().move(true);
	const auto fourth = at(FREE, 3, 0.3f);
	lanes->mouseDown(mouse(*lanes, fourth, fourth, juce::ModifierKeys(juce::ModifierKeys::rightButtonModifier), 1, false));
	lanes->mouseUp(mouse(*lanes, fourth, fourth, {}, 1, false));
	check(share(3) == 1.0f && share(2) < 0.5f, "a right click gives a step back the knob's setting");

	if (auto *second = named<juce::ComboBox>(editor, "Step curve 2"))
	{
		second->setSelectedId(instrument::StepCurves::DAMPER + 1, juce::sendNotificationSync);
		check(data.curveTargets(0)[1].load() == instrument::StepCurves::DAMPER && second->getText().isNotEmpty(), "the damper is among the knobs");
	}
	// A project from before the damper came first.
	auto old = data.toXml();
	for (auto *scene : old->getChildWithTagNameIterator("PATTERN"))
		for (auto *one : scene->getChildWithTagNameIterator("TRACK"))
			for (const char *name : {"curve1", "curve2", "curve3"})
				one->removeAttribute(name);
	auto read = std::make_unique<instrument::SequencerData>();
	read->fromXml(*old);
	check(read->curveTargets(0)[0].load() == instrument::LfoNone && read->curveTargets(1)[0].load() == instrument::StepCurves::DAMPER, "in an older project, a curve drawn without a knob still moves none");
	if (argc > 1)
		preview(editor, argv[1]);
	std::printf("%s\n", passed ? "PASSED" : "FAILED");
	return passed ? 0 : 1;
}
