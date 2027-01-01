// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/projects/FactoryShelves.hpp"
#include "core/midi/KeyRangeConstants.hpp"
#include "core/modules/ModuleSounds.h"
#include "core/modules/ParameterRegistry.h"
#include "models/bodies/ModuleGeom.hpp"
#include "support/stage/SoundBrowsing.hpp"
#include "widgets/modules/ModuleFold.h"
#include "widgets/modules/ModuleSoundButton.h"
#include <cstdio>
#include <set>

// The sound of one module: taken from the factory or the user's, saved, undone, and never the place or the keys of the module.
int main()
{
	using namespace grmtest::editor;
	using namespace instrument;
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-module-sounds");
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &state = processor->getAPVTS();
	GrmMonolithPluginEditor editor(*processor);
	openAside(editor);
	frames(editor);
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};
	const auto value = [&](const char *id) { return state.getRawParameterValue(id)->load(); };

	// A parameter keeps its value as a share of its range: the last digits of a float are lost.
	const auto same = [](const ModuleSound &a, const ModuleSound &b)
	{
		for (const auto &[suffix, wanted] : a.values)
			if (std::abs(b.values.at(suffix) - wanted) > 1e-4f * juce::jmax(1.0f, std::abs(wanted)))
			{
				std::printf("    %s is %.6g, not %.6g\n", suffix.c_str(), b.values.at(suffix), wanted);
				return false;
			}
		return a.values.size() == b.values.size();
	};

	const auto start = juce::Time::getMillisecondCounterHiRes();
	const auto &factory = ModuleSounds::factory();
	check(juce::Time::getMillisecondCounterHiRes() - start < 700.0, "the list opens without a wait"); // 200 ms for 75 sounds; 2300 when each knob was searched through all of them
	std::set<std::string> names;
	bool whole = true;
	for (const auto &sound : factory)
	{
		whole &= names.insert(sound.name).second && sound.values.at("geom") > GEOM_OFF && sound.values.count("lfo_target") == 1 && sound.values.count("pan") == 0;
		std::printf("    %s\n", sound.name.c_str());
	}
	check(whole && static_cast<int>(factory.size()) >= PresetManager::factoryNames().size(), "every factory preset gives its modules, each under a name of its own");
	const auto of = [&](const char *name) { return std::find_if(factory.begin(), factory.end(), [&](const auto &s) { return s.name == name; }); };
	const auto sitar = of("Sitar and Tabla: Sitar");
	check(sitar != factory.end() && of("Didgeridoo") != factory.end(), "a preset of one module gives its own name, the others that of the instrument too");
	if (sitar == factory.end())
		return missing(__LINE__);

	// Through the menu, on the third module: it is off, so a click on its column opens its card.
	if (auto *folded = named<ModuleFold>(editor, "m3_fold"))
		dragMouse(*folded, {30.0f, 200.0f}, {30.0f, 200.0f});
	frames(editor);
	auto *sounds = named<ModuleSoundButton>(editor, "m3_sounds");
	if (!sounds)
		return missing(__LINE__);
	const auto choose = [&](const juce::String &name)
	{
		return takeSound(editor, sounds, name);
	};
	const auto selected = [&](const juce::String &expected, bool personal = false, juce::String category = {})
	{
		if (category.isEmpty())
			category = expected.isEmpty() ? SoundBrowser::ALL : juce::String(sitar->category);
		frames(editor);
		if (!sounds || !clickWindow(*sounds, sounds->getLocalBounds().toFloat().getCentre(), 1))
			return false;
		frames(editor);
		auto *opened = named<SoundBrowser>(editor, "Sound browser");
		if (!opened)
			return false;
		const auto matches = [&] { return showsRow(*opened, "Categories", category) && showsSound(*opened, expected, personal); };
		bool ok = matches();
		if (auto *search = named<juce::TextEditor>(*opened, "Search"))
		{
			search->setText("no such instrument");
			frames(editor);
			ok &= showsRow(*opened, "Categories", SoundBrowser::ALL) && showsSound(*opened, {});
			search->setText({});
			frames(editor);
			ok &= matches();
		}
		opened->onDone();
		return ok;
	};
	set(state, "m3_pan", -0.4f);
	set(state, "m3_distance", 3.0f);
	set(state, "m3_keyboard", 0.0f);
	set(state, "m3_key_low", 30.0f);
	set(state, "m3_power", 0.0f);
	check(selected({}), "no selection on a silent empty module");
	const auto before = ModuleSounds::capture(state, 2), beside = ModuleSounds::capture(state, 0);
	check(choose("Sitar and Tabla: Sitar") && same(*sitar, ModuleSounds::capture(state, 2)), "the module takes the whole sound");
	check(std::abs(value("m3_pan") + 0.4f) < 1e-4f && std::abs(value("m3_distance") - 3.0f) < 1e-3f && value("m3_keyboard") == 0.0f && value("m3_key_low") == 30.0f, "it stays where it is, on its keys");
	check(value("m3_power") == 1.0f && same(beside, ModuleSounds::capture(state, 0)), "it is heard, and no other module moved");
	check(processor->edits().move(false) && same(before, ModuleSounds::capture(state, 2)) && value("m3_power") == 0.0f, "one undo gives back what was there");
	check(processor->edits().move(true) && same(*sitar, ModuleSounds::capture(state, 2)), "one redo, the sound again");
	check(selected(sitar->name), "the restored factory sound is visible after reopening and clearing a search");

	// Init, at the head of the list: this module as a new one is, the others and its place untouched.
	{
		const auto played = ModuleSounds::capture(state, 0);
		check(choose(PresetManager::INIT_NAME) && ModuleSounds::initial().matches(ModuleSounds::capture(state, 2)) && value("m3_power") == 1.0f, "Init starts a module again, and it sounds");
		check(same(played, ModuleSounds::capture(state, 0)) && std::abs(value("m3_pan") + 0.4f) < 1e-4f, "without touching the others, nor its place");
		check(selected(PresetManager::INIT_NAME, false, factoryShelves::START), "the list shows it, at its head");
		check(processor->edits().move(false) && same(*sitar, ModuleSounds::capture(state, 2)), "one undo gives the sound back");
	}

	// The room, the threads and the other modules belong to the template and the project: no sound touches them.
	{
		const auto &knobs = ParameterRegistry::definitions();
		set(state, "coup_room", 22.0f);
		set(state, "coup_walls", 2.0f);
		set(state, "coup_furnish", 0.3f);
		set(state, "coup_1_2", 0.7f);
		set(state, "m2_geom", static_cast<float>(GEOM_BAR));
		flushChanges();
		const auto elsewhere = [&]
		{
			std::vector<float> values;
			for (const auto &knob : knobs)
				values.push_back(juce::String(knob.id).startsWith("m2_") ? 0.0f : state.getRawParameterValue(juce::String(knob.id))->load());
			return values;
		};
		const auto was = elsewhere();
		const auto same = [&](const juce::String &after)
		{
			const auto is = elsewhere();
			bool kept = true;
			for (std::size_t i = 0; i < is.size(); ++i)
				if (is[i] != was[i])
				{
					std::printf("    %s moved %s from %g to %g\n", after.toRawUTF8(), juce::String(knobs[i].id).toRawUTF8(), was[i], is[i]);
					kept = false;
				}
			return kept;
		};
		bool kept = true;
		for (const auto &sound : ModuleSounds::factory())
		{
			processor->edits().changeSound([&] { ModuleSounds::apply(state, processor->knobRests(), 1, sound); });
			kept &= same(sound.name);
		}
		processor->syncSceneSound();
		frames(editor);
		check(kept && same("The scene"), "no sound of a module moves the room, a thread or another module");

		for (const char *thread : {"coup_1_2", "coup_2_3", "coup_2_4", "coup_1_3"})
			set(state, thread, 1.0f);
		set(state, "m2_geom", static_cast<float>(GEOM_OFF));
		flushChanges();
		processor->edits().changeSound([&] { ModuleSounds::apply(state, processor->knobRests(), 1, *sitar); });
		check(value("coup_1_2") == 0.0f && value("coup_2_3") == 0.0f && value("coup_2_4") == 0.0f && value("coup_1_3") == 1.0f, "a thread to a body that was not there does not wake up with it");
		check(processor->edits().move(false) && value("coup_1_2") == 1.0f && value("m2_geom") == GEOM_OFF, "one undo gives it back");
	}

	// What it does to the other modules is not of its sound.
	set(state, "m3_2_lfo_target", static_cast<float>(LfoSize));
	set(state, "m3_2_lfo_to2", 1.0f);
	set(state, "m3_2_lfo_target2", static_cast<float>(LfoPitch));
	const auto alone = ModuleSounds::capture(state, 2);
	check(alone.values.at("2_lfo_target") == static_cast<float>(LfoSize) && alone.values.at("2_lfo_target2") == static_cast<float>(LfoNone), "its gestures come with it, not what they do elsewhere");

	// Saved by its dialog, then taken by another module.
	set(state, "m3_force", 1.5f);
	check(selected(sitar->name), "a knob edit keeps the source without reloading it");
	const auto mine = ModuleSounds::capture(state, 2);
	auto *browser = openBrowser(editor, sounds);
	if (!browser)
		return missing(__LINE__);
	browser->saveNew();
	auto *dialog = findVisible<Modal>(editor, [](const Modal &) { return true; });
	auto *field = dialog ? findVisible<juce::TextEditor>(*dialog, [](const auto &) { return true; }) : nullptr;
	auto *accept = dialog ? button(*dialog, "Save") : nullptr;
	if (!field || !accept)
		return missing(__LINE__);
	field->setText("My strings");
	accept->onClick();
	browser->onDone();
	flushChanges();
	check(folder.getChildFile(ModuleSounds::FOLDER).getChildFile("My strings.grmpreset").existsAsFile() && !processor->getPresetManager().userPresetNames().contains("My strings"),
		"in a folder of its own, not among the presets");
	sounds = named<ModuleSoundButton>(editor, "m2_sounds");
	check(sounds && choose("My strings") && same(mine, ModuleSounds::capture(state, 1)), "another module takes it");
	showView(*processor, editor, MainView::Focus, 1);
	sounds = named<ModuleSoundButton>(editor, "m2_sounds");
	check(selected("My strings", true), "Focus highlights the personal sound taken in Overview");
	juce::MemoryBlock session;
	processor->getStateInformation(session);
	check(choose(sitar->name) && selected(sitar->name), "changing the instrument replaces the selection");
	processor->setStateInformation(session.getData(), static_cast<int>(session.getSize()));
	frames(editor);
	sounds = named<ModuleSoundButton>(editor, "m2_sounds");
	check(selected("My strings", true), "a session restores the source with the sound");
	if (auto *opened = openBrowser(editor, sounds))
	{
		auto *rows = named<RowList>(*opened, "Sounds");
		const int startRow = rows ? rows->lit() : -1;
		editor.getPeer()->handleKeyPress(juce::KeyPress(juce::KeyPress::upKey));
		frames(editor);
		check(startRow > 0 && rows->lit() == startRow - 1, "Up takes the sound just before the restored selection");
		editor.getPeer()->handleKeyPress(juce::KeyPress(juce::KeyPress::escapeKey));
		check(!opened->isShowing(), "Escape closes the list");
	}
	else
		return missing(__LINE__);
	check(named<ModuleSoundButton>(editor, "m2_sounds") != nullptr, "Focus has them too");
	const auto &library = processor->getModuleSounds();
	const juce::String last = "Zither collection";
	bool saved = true;
	for (int i = 0; i < 20; ++i)
	{
		const auto number = juce::String(i);
		saved &= library.save("Study " + number, mine, "Collection " + number);
		saved &= library.save("Variation " + number, mine, last);
	}
	check(saved && library.save("Zither", mine, last) && choose("Zither"), "take a sound at the end of two long lists");
	editor.setSize(editor.getWidth() / 2, editor.getHeight() / 2);
	check(selected("Zither", true, last), "both the category and its sound scroll into view in a small window");
	check(library.save("Unsorted", mine, {}) && choose("Unsorted") && selected("Unsorted", true, SoundBrowser::MINE), "a personal sound without a category opens among the artist's sounds");
	check(library.save("Piano", mine, last), "a personal name can also be a factory name");
	if (auto *opened = openBrowser(editor, sounds))
	{
		check(pickLine(editor, named<RowList>(*opened, "Categories"), last) && pickLine(editor, named<RowList>(*opened, "Sounds"), "Piano"), "choose the personal copy");
		opened->onDone();
		check(selected("Piano", true, last), "a factory namesake does not change the category");
	}
	else
		return missing(__LINE__);
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	folder.deleteRecursively();
	return passed ? 0 : 1;
}
