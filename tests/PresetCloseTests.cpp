// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "widgets/PresetBar.h"
#include <cstdio>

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
			for (auto *child : editor.getChildren())
				if (auto *modal = dynamic_cast<Modal *>(child); modal && !modal->isDismissed())
					return click(*modal, "Cancel");
			return false;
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
		for (auto *child : editor.getChildren())
			if (auto *bar = dynamic_cast<PresetBar *>(child))
			{
				auto *box = dynamic_cast<juce::ComboBox *>(bar->findChildWithID("presetSelector"));
				return box && box->getText() == name && presets.loadUser(name) && knob->getValue() == saved;
			}
		return false;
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
	bool ok = shortcut(folder, name);
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
	const bool daw = dawSave(folder, name);
	std::printf("[%s] hosted Ctrl+S passes through without a star or overwrite\n", daw ? "PASS" : "FAIL");
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Undefined);
	ok &= daw;
	std::printf("[%s] Save shortcut for Init, edited and clean presets\n", ok ? "PASS" : "FAIL");
	for (const auto *choice : {"Cancel", "Discard", "Save"})
	{
		const bool passed = roundTrip(folder, name, choice);
		std::printf("[%s] %s and reopen\n", passed ? "PASS" : "FAIL", choice);
		ok &= passed;
	}
	library.remove(name);
	return folder.deleteFile() && ok ? 0 : 1;
}
