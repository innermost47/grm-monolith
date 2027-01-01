// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// Each scene has its own Key Distance: its switch, its depth, its turn and its curves (FINISHING). What the rest of the room does is unchanged.
#include "support/stage/EditorHarness.hpp"
#include <algorithm>
#include "core/modules/ParameterRegistry.h"
#include "core/room/keys/RoomKeyConstants.hpp"
#include "core/scenes/SceneBank.h"
#include "widgets/sequencer/SceneSelector.h"
#include "widgets/sequencer/SlotRow.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	int failures = 0;
	const auto check = [&](bool ok, const juce::String &what)
	{
		std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8());
		failures += !ok;
	};
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-scene-keys"));
	auto editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
	openAside(*editor);
	editor->setSize(1500, 940);
	showView(*processor, *editor, MainView::Overview);
	auto &data = processor->getSequencerData();
	auto &state = processor->getAPVTS();
	const auto read = [&](const juce::String &id) { return state.getRawParameterValue(id)->load(); };
	const auto scene = [&](int slot)
	{
		auto &row = *named<SlotRow>(*findVisible<SceneSelector>(*editor, [](const auto &) { return true; }), "Scene keys");
		const auto at = row.slotBounds(slot).getCentre();
		dragMouse(row, at, at);
		frames(*editor);
	};
	// A hand on a knob.
	const auto turn = [&](const juce::String &id, float value)
	{
		auto *parameter = state.getParameter(id);
		parameter->beginChangeGesture();
		parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
		parameter->endChangeGesture();
		frames(*editor);
	};
	const juce::String curve = "m1_" + juce::String(roomkeys::CURVE_ID), point = "m1_" + juce::String(roomkeys::pointId(3));
	struct Look { float on, depth, phase, curve, point, size; bool operator==(const Look &o) const { return on == o.on && std::abs(depth - o.depth) < 1e-4f && std::abs(phase - o.phase) < 1e-2f && curve == o.curve && std::abs(point - o.point) < 1e-4f; } };
	const auto look = [&] { return Look{read(ROOM_KEY_ID), read(ROOM_KEY_DEPTH_ID), read(ROOM_KEY_PHASE_ID), read(curve), read(point), read("coup_room")}; };

	// The same preset in two scenes, each with its sound.
	processor->edits().choosePreset(0);
	frames(*editor);
	turn("m1_hardness", 0.4f);
	auto &step = data.steps(data.shown(0))[0]; // a scene keeps a sound of its own once something is written there
	step.gate.store(true);
	processor->syncSceneSound(); // as the window does before it copies
	SceneBank::paste(data, 1, SceneBank::copy(data, 0));
	frames(*editor);
	scene(1);
	const auto plain = look();
	scene(0);
	turn(ROOM_KEY_ID, 1.0f);
	turn(ROOM_KEY_DEPTH_ID, 0.77f);
	turn(ROOM_KEY_PHASE_ID, 65.0f);
	turn(curve, 2.0f);
	turn(point, 0.9f);
	const auto first = look();
	turn("coup_room", 11.0f);
	scene(1);
	const auto second = look();
	for (const auto &one : {plain, first, second})
		std::printf("    on %.2f, depth %.4f, phase %.2f, curve %.2f, point %.4f, room %.2f\n", one.on, one.depth, one.phase, one.curve, one.point, one.size);
	check(second == plain && !(second == first), "the second scene keeps its own");
	check(std::abs(second.size - 11.0f) < 0.05f, "the size of the room still follows the preset in all its scenes");
	turn(ROOM_KEY_ID, 1.0f);
	turn(ROOM_KEY_PHASE_ID, -40.0f);
	const auto mine = look();
	scene(0);
	check(look() == first, "what is turned in the second leaves the first");
	scene(1);
	check(look() == mine, "and it is there when it comes back");
	processor->edits().move(false);
	frames(*editor);
	check(read(ROOM_KEY_PHASE_ID) == plain.phase && read(ROOM_KEY_ID) == 1.0f, "one step undone is the last turn of this scene");
	processor->edits().move(true);
	frames(*editor);
	check(look() == mine, "and done again");

	// Copied, then saved and opened.
	scene(0);
	processor->syncSceneSound();
	SceneBank::paste(data, 4, SceneBank::copy(data, 0));
	scene(4);
	check(look() == first, "a copy of a scene takes it along");
	juce::MemoryBlock saved;
	processor->getStateInformation(saved);
	auto back = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-scene-keys-back"));
	back->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
	flushChanges();
	const auto indexOf = [](const juce::String &id)
	{
		const auto &all = ParameterRegistry::definitions();
		return static_cast<std::size_t>(std::find_if(all.begin(), all.end(), [&](const auto &one) { return id == juce::String(one.id); }) - all.begin());
	};
	const auto kept = [&](int at, const char *id) { const auto sound = back->getSequencerData().sounds.get(at); return sound ? sound->values[indexOf(id)] : -1.0f; };
	const auto near = [](float one, float other) { return std::abs(one - other) < 1e-3f; };
	check(near(kept(0, ROOM_KEY_PHASE_ID), 65.0f) && near(kept(1, ROOM_KEY_PHASE_ID), -40.0f) && near(kept(4, ROOM_KEY_DEPTH_ID), kept(0, ROOM_KEY_DEPTH_ID)), "a session keeps them apart");

	// Heard: from one to the other under a note, nothing jumps.
	constexpr double rate = 48000.0;
	constexpr int block = 256;
	processor->setNonRealtime(true);
	processor->setRateAndBufferSizeDetails(rate, block);
	processor->prepareToPlay(rate, block);
	juce::AudioBuffer<float> audio(juce::jmax(2, processor->getTotalNumOutputChannels()), block);
	juce::MidiBuffer midi;
	midi.addEvent(juce::MidiMessage::noteOn(1, 48, 0.8f), 0);
	float last = 0.0f, before = 0.0f, loud = 0.0f, usual = 0.0f, changing = 0.0f;
	const auto run = [&](int blocks, float &steepest)
	{
		for (int i = 0; i < blocks; ++i)
		{
			audio.clear();
			processor->processBlock(audio, midi);
			midi.clear();
			juce::Thread::sleep(1);
			for (int s = 0; s < block; ++s)
			{
				const float now = audio.getSample(0, s);
				steepest = juce::jmax(steepest, std::abs(now - 2.0f * last + before)); // a break in the sound
				loud = juce::jmax(loud, std::abs(now));
				before = last;
				last = now;
			}
		}
	};
	float strike = 0.0f;
	run(200, strike);
	run(100, usual);
	for (const int to : {1, 0, 1, 4})
	{
		scene(to);
		float here = 0.0f;
		run(100, here);
		std::printf("    to %d: %.6f\n", to, here);
		changing = juce::jmax(changing, here);
	}
	std::printf("    the steepest turn of the sound: %.6f held, %.6f from scene to scene, as loud as %.3f\n", usual, changing, loud);
// A key that changes its distance under a note is heard to, in one scene already (KEYDIST-JUMP, ISSUES.md): going to another scene is no worse.
	scene(0);
	midi.addEvent(juce::MidiMessage::noteOff(1, 48), 0);
	midi.addEvent(juce::MidiMessage::noteOn(1, 48, 0.8f), 1);
	run(300, strike); // as old as the first one was
	float turned = 0.0f;
	for (const float depth : {0.3f, 0.77f, 0.3f, 0.77f})
	{
		turn(ROOM_KEY_DEPTH_ID, depth);
		run(100, turned);
	}
	std::printf("    the same in one scene: %.6f\n", turned);
	check(loud > 1e-3f && changing < 1.5f * turned, "a note that is held goes from scene to scene as it does when the knob is turned");
	std::printf("%d failures\n", failures);
	return failures != 0;
}
