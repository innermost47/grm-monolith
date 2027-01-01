// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include <cstdio>
#include "core/tuning/TemperamentConstants.hpp"
#include "core/tuning/TuningProfiles.h"
#include "models/drums/DrumId.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "support/stage/EditorHarness.hpp"
#include "widgets/keys/tuning/TuningColumn.h"
#include "widgets/keys/tuning/TuningMenu.h"
#include "widgets/keys/tuning/PitchMenu.hpp"

// The column of the tunings: one scale for each module, chosen by name, set by hand, counted from a tonic, kept by the user.
int main()
{
	using namespace grmtest::editor;
	using namespace instrument;
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-tunings");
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
	auto *column = named<TuningColumn>(editor, "Tuning");
	if (column == nullptr)
		return missing(__LINE__);
	const auto value = [&](int module, int degree) { return static_cast<double>(state.getRawParameterValue("m" + juce::String(module + 1) + "_" + juce::String(temperament::degreeId(degree)))->load()); };
	const auto near = [](double a, double b) { return std::abs(a - b) < 1e-3; };
	const auto plain = [&](int module)
	{
		for (int d = 0; d < OCTAVE_SEMITONES; ++d)
			if (value(module, d) != 0.0)
				return false;
		return true;
	};
	const auto choose = [&](const juce::String &line)
	{
		auto *pill = named<TuningMenu>(*column, "Scale");
		if (pill == nullptr)
			return false;
		const auto menu = pill->menu();
		for (juce::PopupMenu::MenuItemIterator item(menu); item.next();)
			if (item.getItem().text == line && item.getItem().action)
			{
				item.getItem().action();
				frames(editor);
				return true;
			}
		return false;
	};
	const auto shown = [&] { auto *pill = named<TuningMenu>(*column, "Scale"); return pill != nullptr ? pill->getChoice() : juce::String(); };
	const auto knob = [&](const juce::String &id) { return named<juce::Slider>(*column, id); };

	// By hand, with a real mouse.
	auto *e = knob("m1_tune_4");
	if (e == nullptr)
		return missing(__LINE__);
	check(shown() == "Equal", "a module starts in equal temperament");
	dragMouse(*e, e->getLocalBounds().toFloat().getCentre(), e->getLocalBounds().toFloat().getCentre().translated(0.0f, 60.0f));
	frames(editor);
	check(value(0, 4) < -0.5 && plain(1) && plain(2) && plain(3), "a note goes down for this module alone");
	check(shown() == "Edited", "the scale is no longer the one of its name");
	const auto centre = e->getLocalBounds().toFloat().getCentre();
	check(clickWindow(*e, centre, 1) && value(0, 4) < -0.5, "one click leaves it");
	juce::Thread::sleep(juce::MouseEvent::getDoubleClickTimeout() + 100);
	const int windows = juce::ComponentPeer::getNumPeers();
	int most = 0;
	e->onDragStart = [&] { most = juce::ComponentPeer::getNumPeers(); };
	check(clickWindow(*e, centre, 2) && value(0, 4) == 0.0, "a double-click brings it back");
	check(most == windows, "the bubble of its value is no window of the desktop, that would take the clicks under it");
	frames(editor);
	check(shown() == "Equal", "and the name with it");

	// By name, then from another tonic: the scale is carried along, its notes change places.
	check(choose("Maqam Bayati, Saba") && shown() == "Bayati", "a maqam by its name");
	check(state.getRawParameterValue("m1_tune_tonic")->load() == 2.0f && near(value(0, 2), -0.5 / temperament::COMMA_SEMITONES), "on its usual tonic, its second degree a quarter tone flat");
	const auto rowOf = [&](int degree)
	{
		auto *dial = knob("m1_tune_" + juce::String(degree));
		return dial != nullptr ? editor.getLocalArea(dial, dial->getLocalBounds()).getCentreY() : -1;
	};
	const int e2 = rowOf(2), d = rowOf(0), c = rowOf(10);
	check(e2 > 0 && e2 < d && d < c, "the degree above D is E, above it in the column; C stays at the bottom");
	auto *tonic = control<ParamMenu>(*column, "m1_tune_tonic");
	if (tonic == nullptr)
		return missing(__LINE__);
	tonic->choose(7);
	frames(editor);
	check(shown() == "Bayati" && rowOf(0) < e2 && near(value(0, 2), -0.5 / temperament::COMMA_SEMITONES), "from G, the same scale on other notes");
	check(processor->edits().move(false) && state.getRawParameterValue("m1_tune_tonic")->load() == 2.0f && processor->edits().move(false) && plain(0), "undone one step at a time");
	check(processor->edits().move(true) && near(value(0, 2), -0.5 / temperament::COMMA_SEMITONES), "and done again");
	frames(editor);

	// The scale of another module.
	check(press(*column, "Beta"), "the letter of Beta");
	frames(editor);
	check(processor->viewState().module.load() == 1 && knob("m2_tune_4") != nullptr && knob("m1_tune_4") == nullptr && shown() == "Equal", "the column shows the scale of the chosen module");
	check(choose("Slendro") && plain(2), "Beta alone plays slendro");
	check(choose("Give it to every module") && near(value(0, 2), value(1, 2)) && near(value(3, 5), value(1, 5)) && !plain(2), "given to every module");
	check(processor->edits().move(false) && plain(2) && near(value(0, 2), -0.5 / temperament::COMMA_SEMITONES), "in one step");
	frames(editor);

	// Kept under a name.
	set(state, "m2_tune_9", 1.25f);
	frames(editor);
	check(choose("Save this tuning..."), "the menu saves");
	auto *dialog = findVisible<Modal>(editor, [](const Modal &) { return true; });
	auto *field = dialog ? findVisible<juce::TextEditor>(*dialog, [](const auto &) { return true; }) : nullptr;
	auto *save = dialog ? button(*dialog, "Save") : nullptr;
	if (field == nullptr || save == nullptr)
		return missing(__LINE__);
	field->setText("Village");
	save->onClick();
	frames(editor);
	check(folder.getChildFile(TuningLibrary::FOLDER).getChildFile("Village.grmpreset").existsAsFile() && shown() == "Village", "the user's own scale, by its name");
	check(!processor->getPresetManager().userPresetNames().contains("Village"), "not among the presets");
	check(press(*column, "Gamma"), "the letter of Gamma");
	frames(editor);
	check(choose("Village") && near(value(2, 9), 1.25) && shown() == "Village", "another module takes it");
	auto *scale = named<TuningMenu>(*column, "Scale");
	if (!scale)
		return missing(__LINE__);
	auto reopened = scale->menu();
	const auto options = ui::choiceOptions(*scale, reopened);
	juce::StringArray ticked;
	for (juce::PopupMenu::MenuItemIterator item(reopened, true); item.next();)
		if (item.getItem().isTicked)
		{
			check(item.getItem().itemID > 0 && options.getInitiallySelectedItemId() == item.getItem().itemID && options.getItemThatMustBeVisible() == item.getItem().itemID, "keyboard navigation starts on the visible tuning");
			ticked.add(item.getItem().text);
		}
	check(ticked == juce::StringArray{"Village"}, "only the personal tuning is ticked, never its delete action");
	{
		juce::StringArray notes;
		for (int i = 0; i < MIDI_KEY_COUNT; ++i)
			notes.add(juce::String(i));
		juce::PopupMenu octaves;
		const int chosen = MIDI_KEY_COUNT - 2;
		pitchMenu::addPitches(octaves, 0, chosen, notes);
		auto answer = std::make_shared<int>(0);
		// JUCE clips popup parents to the display. Keep the editor offscreen but give the menu a small display area.
		juce::Component panel;
		editor.addAndMakeVisible(panel);
		panel.setBounds(editor.getLocalArea(nullptr, juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userBounds.toNearestInt().withSizeKeepingCentre(420, 160)));
		const auto small = ui::choiceOptions(*scale, octaves).withMaximumNumColumns(1).withParentComponent(&panel);
		octaves.showMenuAsync(small.withTargetScreenArea(panel.getScreenBounds().withSizeKeepingCentre(100, 24)),
							  [answer](int id) { *answer = id; });
		auto *parent = juce::Component::getCurrentlyModalComponent();
		auto *row = parent ? findVisible<ui::SelectedSubMenu>(*parent, [](const auto &) { return true; }) : nullptr;
		check(row && row->isItemHighlighted(), "the selected octave is highlighted");
		if (row)
		{
			const auto area = parent->getLocalArea(row, row->getLocalBounds());
			check(parent->getLocalBounds().contains(area) && !area.isEmpty(), "the selected octave is visible");
			parent->keyPressed(juce::KeyPress(juce::KeyPress::rightKey));
			if (auto *child = juce::Component::getCurrentlyModalComponent(); child && child != parent)
				child->keyPressed(juce::KeyPress(juce::KeyPress::returnKey));
		}
		juce::PopupMenu::dismissAllActiveMenus();
		frames(editor);
		check(*answer == chosen + 1, "Right and Enter confirm the exact note, not the first of the octave");
	}

	// A drum that answers each key with a stroke has no scale.
	const auto tonicOf = [&](const char *id) { return control<ParamMenu>(*column, id); };
	set(state, "m3_geom", GEOM_STRING);
	set(state, "m3_exciter", ExciterPluck);
	set(state, "m3_keytrack", 1.0f);
	frames(editor);
	check(tonicOf("m3_tune_tonic") != nullptr && tonicOf("m3_tune_tonic")->isEnabled(), "a tuned body has a scale");
	set(state, "m3_geom", GEOM_MEMBRANE);
	set(state, "m3_exciter", ExciterStrike);
	set(state, "m3_keytrack", 0.0f);
	set(state, "m3_drum", DrumDarbouka);
	frames(editor);
	check(!tonicOf("m3_tune_tonic")->isEnabled() && !knob("m3_tune_4")->isEnabled(), "a drum has none: its knobs are grey");

	folder.deleteRecursively();
	std::printf("[%s] One scale for each module\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
