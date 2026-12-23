// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "widgets/PresetBar.h"
#include "support/EditorHarness.hpp"
#include <cstdio>
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "models/StringSet.hpp"
#include "models/ModuleGeom.hpp"

namespace
{
	bool click(Modal &dialog, const juce::String &label)
	{
		for (auto *child : dialog.getChildren())
			if (auto *button = dynamic_cast<juce::TextButton *>(child); button && button->getButtonText() == label)
			{
				button->onClick();
				return true;
			}
		return false;
	}

	bool factoryBank(const juce::File &folder)
	{
		using namespace instrument;
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
		auto &presets = processor->getPresetManager();
		auto &state = processor->getAPVTS();
		auto *mode = state.getParameter(SEQ_MIDI_MODE_ID);
		mode->setValueNotifyingHost(1.f);
		const auto &names = presets.factoryNames();
		if (presets.programCount() != 1 + names.size())
			return false;
		for (const auto *name : {"Piano", "Sitar", "Electric Sitar", "Voice Organ", "Didgeridoo"})
			if (!names.contains("Factory / " + juce::String(name)))
				return false;

		auto model = std::make_unique<Model>();
		for (int slot = 0; slot < names.size(); ++slot)
		{
			processor->setCurrentProgram(slot + 1);
			if (presets.currentName() != names[slot] || processor->getProgramName(slot + 1) != names[slot] ||
				presets.isUserPreset() || presets.isDirty() || presets.saveCurrent() || presets.renameCurrent("Wrong") ||
				presets.removeCurrent() || mode->getValue() != 1.f)
				return false;
			auto settings = ParameterRegistry::defaults();
			for (auto &entry : settings.values)
				entry.second = state.getRawParameterValue(entry.first)->load();
			if (!NetworkSolver::solve(settings, 48000, *model))
				return false;
			if (names[slot] == "Factory / Didgeridoo" &&
				(model->modules[0].exciter != ExciterLips || model->modules[0].geom != GEOM_CLOSED_TUBE ||
				 model->modules[0].physicalF0 < 65.0 || model->modules[0].physicalF0 > 66.0 || model->modules[0].lips.call != 0.0 ||
				 model->modules[1].geom != GEOM_OFF || model->modules[2].geom != GEOM_OFF || model->modules[3].geom != GEOM_OFF))
				return false;
			// One stands on its body, the other on a skin beside it. Both play over a tanpura that plays by itself.
			const bool real = names[slot] == "Factory / Sitar";
			if (real || names[slot] == "Factory / Electric Sitar")
			{
				const auto &lead = model->modules[0];
				const auto &drone = model->modules[2];
				if (model->modules[1].geom != (real ? GEOM_OFF : GEOM_MEMBRANE) || model->noteMaps[0].bodied() != real || model->noteMaps[2].bodied() != real ||
					lead.stringSet != Sitar || !lead.keyboardEnabled || lead.sequencerEnabled || drone.stringSet != Tanpura || !drone.autoTanpura ||
					drone.keyboardEnabled || drone.sequencerEnabled)
					return false;
			}
			auto *knob = state.getParameter("m1_hardness");
			const float original = knob->getValue();
			knob->setValueNotifyingHost(original < 0.5f ? 1.f : 0.f);
			if (!presets.isDirty() || !presets.discardChanges() || knob->getValue() != original || presets.isDirty())
				return false;
		}

		const auto piano = names.indexOf("Factory / Piano");
		presets.loadProgram(1 + piano);
		juce::MemoryBlock snapshot;
		processor->getStateInformation(snapshot);
		if (!presets.saveUser("Piano") || !presets.isUserPreset() || presets.currentProgram() != 1)
			return false;
		processor->setStateInformation(snapshot.getData(), static_cast<int>(snapshot.getSize()));
		processor->syncPatternSound();
		const bool restored = presets.currentName() == names[piano] && !presets.isUserPreset() &&
			presets.currentProgram() == 2 + piano && presets.loadUser("Piano") && presets.isUserPreset();
		return PresetLibrary(folder, PresetLibrary::Removal::Permanently).remove("Piano") && restored;
	}

	bool shortcut(const juce::File &folder, const juce::String &name)
	{
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
		auto &presets = processor->getPresetManager();
		auto *knob = processor->getAPVTS().getParameter("m1_hardness");
		GrmMonolithPluginEditor editor(*processor);
		const juce::KeyPress save('s', juce::ModifierKeys::commandModifier, 0);
		auto saveAs = [&]
		{
			if (!editor.keyPressed(save))
				return false;
			auto *modal = grmtest::editor::findVisible<Modal>(editor, [](const Modal &item) { return !item.isDismissed(); });
			return modal && click(*modal, "Cancel");
		};
		knob->setValueNotifyingHost(0.1f);
		if (!saveAs() || !presets.isDirty() || !presets.saveUser(name))
			return false;
		knob->setValueNotifyingHost(0.75f);
		if (editor.keyPressed(juce::KeyPress('S')) || !editor.keyPressed(save) || presets.isDirty())
			return false;
		knob->setValueNotifyingHost(0.25f);
		return presets.loadUser(name) && knob->getValue() == 0.75f && saveAs();
	}

	bool dawSave(const juce::File &folder, const juce::String &name)
	{
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
		auto &presets = processor->getPresetManager();
		if (!processor->isHostDriven() || !presets.loadUser(name))
			return false;
		auto *knob = processor->getAPVTS().getParameter("m1_hardness");
		const auto saved = knob->getValue();
		knob->setValueNotifyingHost(0.125f);
		GrmMonolithPluginEditor editor(*processor);
		if (editor.keyPressed(juce::KeyPress('S', juce::ModifierKeys::commandModifier, 0)) || !presets.isDirty())
			return false;
		auto *box = grmtest::editor::findVisible<juce::ComboBox>(editor, [](const auto &item)
			{ return item.getComponentID() == "presetSelector"; });
		return box && box->getText() == name && presets.loadUser(name) && knob->getValue() == saved;
	}

	bool roundTrip(const juce::File &folder, const juce::String &name, const juce::String &choice)
	{
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
		auto &presets = processor->getPresetManager();
		auto &state = processor->getAPVTS();
		auto *knob = state.getParameter("m1_hardness");
		const auto original = knob->getValue();
		if (!presets.saveUser(name))
			return false;
		state.getParameter(instrument::SEQ_MIDI_MODE_ID)->setValueNotifyingHost(1.0f);
		if (presets.isDirty())
			return false;
		knob->setValueNotifyingHost(0.0f);
		knob->setValueNotifyingHost(original);
		if (!presets.isDirty())
			return false; // Moving back to the same value still needs a decision.
		knob->setValueNotifyingHost(1.0f);

		juce::MemoryBlock snapshot;
		{
			std::unique_ptr<Modal> dialog;
			PresetBar bar(presets, processor->edits(), true, [&](std::unique_ptr<Modal> shown) { dialog = std::move(shown); });
			auto *selector = bar.findChildWithID("presetSelector");
			auto *combo = dynamic_cast<juce::ComboBox *>(selector);
			if (combo == nullptr || combo->getText() != name + " *")
				return false;
			bar.requestClose([&]
			{
				processor->syncPatternSound();
				processor->getStateInformation(snapshot);
			});
			if (!dialog || !click(*dialog, choice))
				return false;
			if (choice == "Cancel")
			{
				if (snapshot.getSize() != 0 || !presets.isDirty())
					return false;
				processor->getStateInformation(snapshot); // A DAW can save a dirty session without closing.
			}
		}
		processor.reset();
		auto restored = std::make_unique<GrmMonolithAudioProcessor>(folder);
		restored->setStateInformation(snapshot.getData(), static_cast<int>(snapshot.getSize()));
		restored->syncPatternSound();
		auto &selection = restored->getPresetManager();
		auto &params = restored->getAPVTS();
		auto *value = params.getParameter("m1_hardness");
		if (selection.currentName() != name || selection.isDirty() != (choice == "Cancel") ||
			value->getValue() != (choice == "Discard" ? original : 1.0f) ||
			params.getParameter(instrument::SEQ_MIDI_MODE_ID)->getValue() != 1.0f)
			return false;
		if (!selection.loadUser(name) || value->getValue() != (choice == "Save" ? 1.0f : original))
			return false;
		const instrument::PresetLibrary library(folder, instrument::PresetLibrary::Removal::Permanently);
		if (!library.remove(name))
			return false;
		restored->setStateInformation(snapshot.getData(), static_cast<int>(snapshot.getSize()));
		return selection.currentName().isEmpty() && selection.currentProgram() == instrument::PresetManager::NO_PRESET &&
			value->getValue() == (choice == "Discard" ? original : 1.0f);
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI juceRuntime;
	const auto folder = juce::File::createTempFile("grm-close");
	const instrument::PresetLibrary library(folder, instrument::PresetLibrary::Removal::Permanently);
	const juce::String name("Test & Keys");
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	bool ok = factoryBank(folder);
	std::printf("[%s] Embedded sounds, GRM solve, sitar routing, discard and same-name user copy\n", ok ? "PASS" : "FAIL");
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	ok &= shortcut(folder, name);
	std::printf("[%s] Save shortcut for Init, edited and clean presets\n", ok ? "PASS" : "FAIL");
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
	const bool daw = dawSave(folder, name);
	std::printf("[%s] hosted Ctrl+S passes through without a star or overwrite\n", daw ? "PASS" : "FAIL");
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Undefined);
	ok &= daw;
	for (const auto *choice : {"Cancel", "Discard", "Save"})
	{
		const bool passed = roundTrip(folder, name, choice);
		std::printf("[%s] %s and reopen\n", passed ? "PASS" : "FAIL", choice);
		ok &= passed;
	}
	library.remove(name);
	return folder.deleteFile() && ok ? 0 : 1;
}
