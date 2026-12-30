// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "widgets/projects/PresetBar.h"
#include "support/stage/SoundBrowsing.hpp"
#include <algorithm>
#include <cstdio>
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "models/strings/StringSet.hpp"
#include "models/bodies/ModuleGeom.hpp"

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
				presets.isUserPreset() || presets.isDirty() || presets.renameUser(names[slot], "Wrong") || presets.removeUser(names[slot]) || mode->getValue() != 1.f)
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
		processor->syncSceneSound();
		const bool restored = presets.currentName() == names[piano] && !presets.isUserPreset() &&
			presets.currentProgram() == 2 + piano && presets.loadUser("Piano") && presets.isUserPreset();
		return PresetLibrary(folder, PresetLibrary::Removal::Permanently).remove("Piano") && restored;
	}

	// Ctrl+S is that of the project, or of the DAW: a template is saved from its browser, and only there.
	bool shortcut(const juce::File &folder)
	{
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
		auto &presets = processor->getPresetManager();
		if (!presets.saveUser("Kept"))
			return false;
		const juce::File file = folder.getChildFile("Kept.grmpreset");
		const auto before = file.loadFileAsString();
		processor->getAPVTS().getParameter("m1_hardness")->setValueNotifyingHost(0.1f);
		GrmMonolithPluginEditor editor(*processor);
		const bool taken = editor.keyPressed(juce::KeyPress('S', juce::ModifierKeys::commandModifier, 0));
		return taken != processor->isHostDriven() && presets.isDirty() && file.loadFileAsString() == before && presets.removeUser("Kept");
	}

	// What a session holds comes back with the name of its template and its star, saved or not.
	bool reopened(const juce::File &folder)
	{
		juce::MemoryBlock snapshot;
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
		if (!processor->getPresetManager().saveUser("Test & Keys", "My shelf"))
			return false;
		processor->getAPVTS().getParameter("m1_hardness")->setValueNotifyingHost(1.0f);
		processor->getStateInformation(snapshot);
		processor.reset();
		auto restored = std::make_unique<GrmMonolithAudioProcessor>(folder);
		restored->setStateInformation(snapshot.getData(), static_cast<int>(snapshot.getSize()));
		restored->syncSceneSound();
		auto &presets = restored->getPresetManager();
		const auto *knob = restored->getAPVTS().getParameter("m1_hardness");
		return presets.currentName() == "Test & Keys" && presets.isDirty() && knob->getValue() == 1.0f && presets.discardChanges() && knob->getValue() != 1.0f &&
			!restored->getAPVTS().state.hasProperty("category") && presets.userCategory("Test & Keys") == "My shelf" && presets.removeUser("Test & Keys") &&
			presets.currentName().isEmpty();
	}

	// The browser as a hand uses it: looks for a name, takes, saves, sorts, renames, deletes.
	bool browse(const juce::File &folder)
	{
		using namespace grmtest::editor;
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
		auto &presets = processor->getPresetManager();
		GrmMonolithPluginEditor editor(*processor);
		frames(editor);
		bool passed = true;
		const auto check = [&](bool ok, const char *what)
		{
			std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
			passed &= ok;
		};
		auto *pill = findVisible<MenuPill>(editor, [](const auto &item) { return item.getComponentID() == "presetSelector"; });
		if (pill == nullptr)
			return false;
		auto *browser = openBrowser(editor, pill);
		if (browser == nullptr)
			return false;
		auto *search = findVisible<juce::TextEditor>(*browser, [](const auto &) { return true; });
		auto *shelves = named<RowList>(*browser, "Categories");
		auto *sounds = named<RowList>(*browser, "Sounds");
		const auto pick = [&](RowList &list, const juce::String &text) { return pickLine(editor, &list, text); };
		const auto type = [&](const char *text) { search->setText(text); frames(editor); };
		const auto answered = [&](const char *with, const char *text = nullptr)
		{
			auto *asked = findVisible<Modal>(editor, [](const Modal &item) { return !item.isDismissed(); });
			if (asked == nullptr)
				return false;
			if (text != nullptr)
				if (auto *field = findVisible<juce::TextEditor>(*asked, [](const auto &) { return true; }))
					field->setText(text);
			const bool clicked = click(*asked, with);
			flushChanges();
			return clicked;
		};
		const auto choose = [&](const juce::String &name, const juce::String &what)
		{
			const auto menu = browser->menuOf({name, presets.userCategory(name), true, 0});
			for (juce::PopupMenu::MenuItemIterator item(menu, true); item.next();)
				if (item.getItem().text == what && item.getItem().action)
				{
					item.getItem().action();
					return true;
				}
			return false;
		};

		if (presets.currentProgram() == 0)
			check(showsRow(*browser, "Categories", "Start") && showsSound(*browser, instrument::PresetManager::INIT_NAME), "Init opens in Start");
		check(pick(*shelves, SoundBrowser::ALL), "All remains available from the active category");
		const auto everything = sounds->getRows().size();
		check(static_cast<int>(everything) == 1 + presets.factoryNames().size() && shelves->lit() == 0, "All shows Init and the factory's");
		type("flu win");
		check(!sounds->getRows().empty() && sounds->getRows().size() < everything && std::all_of(sounds->getRows().begin(), sounds->getRows().end(), [](const auto &row) { return row.text.contains("Flute"); }),
			  "a few letters of the name and of the category are enough");
		check(pick(*sounds, "Concert Flute") && presets.currentName() == "Factory / Concert Flute" && browser->isVisible() && browser->getParentComponent()->isVisible(), "a click takes it, and the browser stays to compare");
		check(processor->edits().move(false) && presets.currentName() != "Factory / Concert Flute" && processor->edits().move(true), "one undo gives back the sound before");
		type("zzz");
		check(sounds->getRows().empty(), "nothing of that name is said, not hidden");
		check(pick(*shelves, "Drums") && search->getText().isEmpty() && sounds->getRows().size() == 4, "a category shows its own, whatever was typed");

		check(pick(*shelves, SoundBrowser::MINE) && sounds->getRows().empty(), "none is the user's yet");
		browser->saveNew();
		check(answered("Save", "My flute") && presets.isUserPreset() && sounds->getRows().size() == 1 && shelves->lit() == 1, "saved, it is among the user's");
		check(choose("My flute", "New category...") && answered("Create", "Bal") && presets.userCategory("My flute") == "Bal" && !presets.isDirty(), "it goes in a category of its owner's");
		check(pick(*shelves, "Bal") && sounds->getRows().size() == 1, "which stands beside the factory's");
		const auto *knob = processor->getAPVTS().getRawParameterValue("m1_hardness");
		const float before = knob->load();
		set(processor->getAPVTS(), "m1_hardness", before < 0.5f ? 0.9f : 0.1f);
		browser->saveNew();
		check(answered("Save") && answered("Cancel") && presets.isDirty(), "a name that is taken is not written over without a yes");
		browser->saveNew();
		check(answered("Save") && answered("Replace") && !presets.isDirty() && presets.userCategory("My flute") == "Bal", "replaced, it keeps its category");
		check(presets.saveUser("Aardvark") && choose("My flute", "Rename...") && answered("Rename", "Aardvark") && presets.hasUserPreset("My flute"), "it cannot take the name of another");
		check(answered("OK") && choose("My flute", "Rename...") && answered("Rename", "Ze flute") && presets.hasUserPreset("Ze flute") && !presets.hasUserPreset("My flute") && presets.currentName() == "Aardvark",
			  "renamed, and the loaded one stays the loaded one");
		check(choose("Ze flute", "Delete...") && answered("Cancel") && presets.hasUserPreset("Ze flute"), "nothing is deleted without a yes");
		check(presets.loadUser("Ze flute") && choose("Aardvark", "Delete...") && answered("Delete") && !presets.hasUserPreset("Aardvark") && presets.currentName() == "Ze flute" && presets.currentProgram() == 1,
			  "the deletion of another leaves the loaded one, with its new number");
		check(choose("Ze flute", "Delete...") && answered("Delete") && presets.currentProgram() == instrument::PresetManager::NO_PRESET, "that of the loaded one leaves its sound without a name");
		return passed;
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI juceRuntime;
	const auto folder = juce::File::createTempFile("grm-close");
	bool ok = true;
	const auto check = [&](bool passed, const char *what)
	{
		std::printf("[%s] %s\n", passed ? "PASS" : "FAIL", what);
		ok &= passed;
	};
	const auto &shelves = instrument::PresetManager::shelves();
	check(static_cast<int>(shelves.size()) == instrument::PresetManager::factoryNames().size(), "every factory template has its place on a shelf");
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	check(factoryBank(folder), "Embedded sounds, GRM solve, sitar routing, discard and same-name user copy");
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	check(shortcut(folder), "Ctrl+S alone never writes a template");
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
	check(shortcut(folder), "in a DAW, Ctrl+S is the DAW's");
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Undefined);
	check(reopened(folder), "a session comes back with its template, its star and its values");
	check(browse(folder), "the browser of the templates");
	folder.deleteRecursively();
	return ok ? 0 : 1;
}
