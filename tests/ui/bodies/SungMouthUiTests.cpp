// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/winds/MouthConstants.hpp"
#include "core/winds/VocalConstants.hpp"
#include "core/player/MouthAnatomy.hpp"
#include "models/winds/Singer.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "style/bodies/HeadPlan.h"
#include "support/stage/EditorHarness.hpp"
#include <cmath>
#include <cstdio>
#include <memory>

namespace
{
	constexpr int HIGH = 79, LOW = 45;

	ui::BodyPose shaped(const instrument::MouthGesture &g, int singer = 0)
	{
		ui::BodyPose pose;
		pose.organs = {static_cast<float>(g.jaw), static_cast<float>(g.tongue), static_cast<float>(g.height), static_cast<float>(g.lips), static_cast<float>(g.larynx), static_cast<float>(g.velum)};
		pose.singer = singer;
		return pose;
	}
}

// The mouth that is drawn is the one that sings: the same in every view, looking to the right.
int main()
{
	using namespace grmtest::editor;
	using namespace instrument;
	juce::ScopedJuceInitialiser_GUI runtime;
	bool ok = true;

	// The face looks to the right, and every vowel leaves the air where it is said: i in front, u behind, a in the throat. For a man, a woman and a child.
	const auto lips = juce::Point<float>(100.0f, 190.0f).transformedBy(HeadPlan::onSheet()), neck = juce::Point<float>(330.0f, 300.0f).transformedBy(HeadPlan::onSheet());
	ok &= held(lips.x > neck.x + 60.0f, __LINE__);
	const auto thinnest = [](const HeadPlan &plan) { float where = 0.0f; for (float u = 0.05f; u < 0.8f; u += 0.01f) if (plan.width(u) < plan.width(where > 0.0f ? where : 0.05f)) where = u; return where; };
	for (int singer = 0; singer < SINGER_COUNT; ++singer)
	{
		const auto pose = [&](int vowel) { return shaped(anatomy::VOWEL_GESTURES[vowel], singer); };
		const auto i = pose(anatomy::VowelI), u = pose(anatomy::VowelU), a = pose(anatomy::VowelA);
		const float front = thinnest(HeadPlan(i)), back = thinnest(HeadPlan(u)), throat = thinnest(HeadPlan(a));
		ok &= held(front < 0.3f && back > front + 0.1f && throat > 0.55f, __LINE__);
		ok &= held(HeadPlan(a).gap > 2.0f * HeadPlan(i).gap && HeadPlan(u).gap < HeadPlan(i).gap && HeadPlan(u).round > HeadPlan(i).round, __LINE__);
		for (const auto &point : HeadPlan(a).roof(0.0f, 1.0f, [](float) { return 0.0f; }))
		{
			const auto at = point.transformedBy(HeadPlan::onSheet());
			ok &= held(juce::Rectangle<float>(0.0f, 0.0f, 270.0f, 168.0f).contains(at), __LINE__);
		}
	}
	// The air moves with the breath: out when it sounds, in when the lungs fill, not at all in silence.
	auto pose = shaped(anatomy::VOWEL_GESTURES[anatomy::VowelA]);
	ok &= held(HeadPlan(pose).puffs().empty() && !HeadPlan(pose).sings, __LINE__);
	pose.energy = 0.8f;
	ok &= held(!HeadPlan(pose).puffs().empty() && HeadPlan(pose).sings, __LINE__);
	pose.inhales = true;
	ok &= held(!HeadPlan(pose).puffs().empty() && !HeadPlan(pose).sings && HeadPlan(pose).parted > 6.0f, __LINE__);

	// A high note opens the mouth further than its knob, and that is what is seen; a low one leaves it there, and so does silence.
	const auto folder = juce::File::createTempFile("grm-sung-mouth");
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &state = processor->getAPVTS();
	set(state, "m1_exciter", ExciterVoice);
	set(state, "m1_geom", GEOM_VOCAL_TRACT);
	set(state, "m1_size", 0.17f);
	set(state, "m1_voice_style", vocal::Solo);
	set(state, "m1_voice_singer", SingerWoman);
	const auto &close = anatomy::VOWEL_GESTURES[anatomy::VowelI];
	const double organs[] = {close.jaw, close.tongue, close.height, close.lips, close.larynx, close.velum};
	for (int o = 0; o < mouth::COUNT; ++o)
		set(state, juce::String("m1_") + mouth::ORGANS[o].id, static_cast<float>(organs[o]));
	flushChanges();
	processor->setPlayConfigDetails(0, 2, 48000.0, 512);
	processor->prepareToPlay(48000.0, 512);
	juce::AudioBuffer<float> audio(2, 512);
	const auto run = [&](double seconds, juce::MidiMessage first)
	{
		juce::MidiBuffer midi;
		midi.addEvent(first, 0);
		for (int i = 0; i < static_cast<int>(seconds * 48000.0 / 512.0); ++i)
		{
			processor->processBlock(audio, midi);
			midi.clear();
		}
	};
	ok &= held(!processor->mouth(0).sounds, __LINE__);
	run(0.5, juce::MidiMessage::noteOn(1, LOW, 0.8f));
	const auto low = processor->mouth(0);
	ok &= held(low.sounds && std::abs(low.gesture.jaw - close.jaw) < 0.05, __LINE__);
	run(0.1, juce::MidiMessage::noteOff(1, LOW));
	run(0.5, juce::MidiMessage::noteOn(1, HIGH, 0.8f));
	const auto high = processor->mouth(0);
	std::printf("jaw: knob %.2f, low note %.2f, high note %.2f\n", close.jaw, low.gesture.jaw, high.gesture.jaw);
	ok &= held(high.sounds && high.gesture.jaw > close.jaw + 0.15, __LINE__);
	ok &= held(!processor->mouth(1).sounds, __LINE__); // the other modules have nothing to say
	run(6.0, juce::MidiMessage::noteOff(1, HIGH));
	ok &= held(!processor->mouth(0).sounds, __LINE__);

	std::printf("[%s] The mouth that is drawn is the one that sings\n", ok ? "PASS" : "FAIL");
	processor.reset();
	return ok && folder.deleteFile() ? 0 : 1;
}
