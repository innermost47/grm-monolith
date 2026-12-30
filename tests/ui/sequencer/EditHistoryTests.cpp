// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "core/scenes/SceneBank.h"
#include "core/modules/ParameterRegistry.h"
#include <cstdio>

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-history");
	const instrument::PresetLibrary library(folder, instrument::PresetLibrary::Removal::Permanently);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &edits = processor->edits();
	auto &seq = processor->getSequencerData();
	auto &presets = processor->getPresetManager();
	auto &learn = processor->getMidiLearnManager();
	auto *param = processor->getAPVTS().getParameter("m1_hardness");
	auto *other = processor->getAPVTS().getParameter("m2_pan");
	const float initial = param->getValue();
	GrmMonolithPluginEditor editor(*processor);
	const auto key = [&](int code, int extra = 0)
	{
		return editor.keyPressed(juce::KeyPress(code, juce::ModifierKeys::commandModifier | extra, 0));
	};
	const auto gesture = [&](float value)
	{
		param->beginChangeGesture();
		param->setValueNotifyingHost(0.01f);
		param->setValueNotifyingHost(value);
		param->endChangeGesture();
	};
	bool ok = true;
	const auto check = [&](bool pass, const char *test)
	{
		std::printf("[%s] %s\n", pass ? "PASS" : "FAIL", test);
		ok &= pass;
	};

	gesture(0.75f);
	check(key('Z') && param->getValue() == initial && !edits.move(false) && !presets.isDirty(), "one undo per drag");
	check(key('Y') && param->getValue() == 0.75f && presets.isDirty(), "redo and preset status");
	other->setValueNotifyingHost(0.9f);
	const float automated = other->getValue();
	check(key('Z') && other->getValue() == automated && presets.isDirty(), "preserve unrelated host changes");
	gesture(0.25f);
	check(!edits.move(true), "new gesture drops redo");
	check(presets.saveUser("Keys") && key('Z') && presets.isDirty() && param->getValue() == initial,
		  "undo after saving keeps the file intact");
	check(key('Z', juce::ModifierKeys::shiftModifier) && !presets.isDirty() && param->getValue() == 0.25f,
		  "redo to the saved value");
	edits.choosePreset(0);
	check(param->getValue() == initial && key('Z') && presets.currentName() == "Keys" && param->getValue() == 0.25f,
		  "preset selection");
	seq.isPlaying.store(true);
	seq.currentStep.store(7);
	edits.beginSequence();
	seq.steps(0)[0].gate.store(true);
	seq.steps(0)[0].note.store(42);
	seq.steps(0)[0].velocity.store(0.3f);
	seq.steps(1)[3].gate.store(true);
	seq.tracks[0].solo.store(true);
	seq.liveMode.store(true);
	edits.endSequence();
	check(key('Z') && !seq.isEdited(0) && !seq.liveMode.load() && !seq.tracks[0].solo.load() &&
		  seq.isPlaying.load() && seq.currentStep.load() == 7, "grid undo leaves transport running");
	check(key('Y') && seq.steps(0)[0].note.load() == 42 && seq.steps(1)[3].gate.load() &&
		  seq.steps(0)[0].velocity.load() == 0.3f && seq.liveMode.load(), "grid redo restores the entire gesture");

	edits.beginSequence(1);
	instrument::SceneBank::clone(seq, 0);
	seq.editedScene.store(1);
	edits.endSequence();
	check(key('Z') && !seq.isEdited(1) && seq.editedScene.load() == 0 && key('Y') &&
		  seq.isEdited(1) && seq.editedScene.load() == 1, "clone undo and redo with selection");
	gesture(0.8f);
	processor->syncSceneSound();
	check(key('Z') && seq.sounds.get(0) == seq.sounds.get(1) && param->getValue() == 0.25f,
		  "linked scenes follow edits");
	learn.startLearn(1);
	learn.processMidiMessage(juce::MidiMessage::controllerEvent(1, 21, 64));
	check(key('Z') && learn.getMappedCC(1) == -1 && key('Y') && learn.getMappedCC(1) == 21, "MIDI learn");
	learn.clearAll();
	check(key('Z') && learn.getMappedCC(1) == 21, "clear mappings");
	juce::MemoryBlock session;
	processor->getStateInformation(session);
	gesture(0.4f);
	processor->setStateInformation(session.getData(), static_cast<int>(session.getSize()));
	check(!edits.move(false) && !edits.move(true), "a restored session starts with empty history");
	{
		// Whatever the registry grows to, its last knob learns a controller, and a session brings it back.
		const auto &defs = instrument::ParameterRegistry::definitions();
		const int last = static_cast<int>(defs.size()) - 1;
		learn.setMappedCC(last, 20);
		learn.processMidiMessage(juce::MidiMessage::controllerEvent(1, 20, 127));
		auto *knob = processor->getAPVTS().getParameter(defs.back().id);
		const auto saved = learn.toXml();
		learn.clearAll();
		learn.fromXml(*saved);
		check(learn.count() == last + 1 && knob->getValue() == 1.0f && learn.getMappedCC(last) == 20, "every parameter learns a controller");
		std::printf("  %d parameters\n", learn.count());
	}
	library.remove("Keys");
	return folder.deleteFile() && ok ? 0 : 1;
}
