// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The scale of every module at once, and how far each key and each note is from equal temperament (FINISHING). With a real mouse.
#include <cstdio>
#include "core/projects/ViewMemory.h"
#include "core/tuning/SharedTuning.h"
#include "core/tuning/TemperamentConstants.hpp"
#include "core/tuning/Tuning.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/drums/DrumId.hpp"
#include "style/TuningTint.h"
#include "support/stage/EditorHarness.hpp"
#include "widgets/keys/PianoKeys.h"
#include "widgets/keys/tuning/SharedNote.h"
#include "widgets/keys/tuning/TuningColumn.h"
#include "widgets/keys/tuning/TuningEvery.h"
#include "widgets/rolls/phrase/PhraseKeys.h"

int main()
{
	using namespace grmtest::editor;
	using namespace instrument;
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-tune-all"));
	auto &state = processor->getAPVTS();
	auto &view = processor->viewState();
	auto editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
	openAside(*editor);
	editor->setSize(1500, 940);
	for (int m = 1; m <= NUM_MODULES; ++m)
	{
		const juce::String prefix = "m" + juce::String(m) + "_";
		set(state, prefix + "power", 1.0f);
		set(state, prefix + "geom", GEOM_STRING);
		set(state, prefix + "exciter", ExciterPluck);
		set(state, prefix + "keytrack", 1.0f);
	}
	frames(*editor);
	int failures = 0;
	const auto check = [&](bool ok, const juce::String &what)
	{
		std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8());
		failures += !ok;
	};
	auto *column = named<TuningColumn>(*editor, "Tuning");
	if (column == nullptr)
		return missing(__LINE__);
	const SharedTuning scales(state);
	const auto cents = [&](int module, int note) { return juce::roundToInt(scales.commasOf(module, note) * temperament::COMMA_CENTS); };
	const auto menu = [&] { return findVisible<TuningMenu>(*column, [](const auto &) { return true; }); };
	const auto take = [&](const juce::String &line)
	{
		const auto lines = menu()->menu();
		for (juce::PopupMenu::MenuItemIterator item(lines); item.next();)
			if (item.getItem().text == line && item.getItem().action)
			{
				item.getItem().action();
				frames(*editor);
				return true;
			}
		return false;
	};
	const auto everywhere = [&](int note, int value)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
			if (cents(m, note) != value)
				return false;
		return true;
	};
	const auto note = [&](const juce::String &name) { return named<juce::Slider>(*column, "all_tune_" + name); };
	const auto undo = [&](bool forward) { const bool done = processor->edits().move(forward); frames(*editor); return done; };

	// Two modules that do not agree.
	check(take("Maqam Bayati, Saba"), "Alpha plays Bayati, from D");
	std::vector<float> before;
	for (auto *parameter : processor->getParameters())
		before.push_back(parameter->getValue());
	check(press(*column, "All"), "the button for every module");
	frames(*editor);
	bool still = true;
	for (std::size_t i = 0; i < before.size(); ++i)
		still &= processor->getParameters()[static_cast<int>(i)]->getValue() == before[i];
	check(still && view.tuneAll.load() && findVisible<TuningEvery>(*column, [](const auto &) { return true; }) != nullptr, "lit, it has changed nothing");
	check(menu()->getChoice() == "Mixed" && named<MenuPill>(*column, "Every tonic")->getChoice() == "Mixed", "they do not agree: it says so");
	preview(*editor, "tuning-every-mixed.png");

	// One note, for the four of them, wherever each counts from.
	auto *g = note("G");
	const auto middle = g->getLocalBounds().toFloat().getCentre();
	const int others = cents(0, 4);
	dragMouse(*g, middle, middle.translated(0.0f, -40.0f));
	frames(*editor);
	const int raised = cents(0, 7);
	check(raised > 5 && everywhere(7, raised) && cents(0, 4) == others && cents(1, 4) == 0, "G goes up as much in each, and no other note moves: " + juce::String(raised));
	check(undo(false) && everywhere(7, 0), "undone in one step, for the four of them");
	check(undo(true) && everywhere(7, raised), "and done again");
	auto *e = note("E");
	check(clickWindow(*e, e->getLocalBounds().toFloat().getCentre(), 2) && everywhere(4, 0), "a double-click makes a note they disagree on equal everywhere");
	frames(*editor);

	// The tonic and the scale.
	bool given = false;
	auto tonics = findVisible<TuningEvery>(*column, [](const auto &) { return true; })->tonics();
	for (juce::PopupMenu::MenuItemIterator item(tonics); item.next();)
		if (item.getItem().text == "A")
		{
			item.getItem().action();
			given = true;
		}
	frames(*editor);
	check(given && scales.tonic() == 9 && named<MenuPill>(*column, "Every tonic")->getChoice() == "A", "one tonic for all");
	check(undo(false) && !scales.tonic(), "undone in one step");
	set(state, "m3_power", 0.0f);
	check(take("Maqam Bayati, Saba") && menu()->getChoice() == "Bayati" && everywhere(4, -50) && scales.tonic() == 2, "a scale goes to the four of them, a sleeping one too");
	set(state, "m3_power", 1.0f);
	frames(*editor);
	check(take("Save this tuning..."), "the scale of all can be kept");
	press(*editor, "Cancel");
	frames(*editor);

	// What moves one module only.
	set(state, "m2_tune_4", 2.0f);
	frames(*editor);
	check(menu()->getChoice() == "Mixed" && cents(0, 6) == 0, "a controller or a host that turns one of them turns that one");
	processor->edits().changeSound([&] { scales.setNote(6, 0.0); });
	frames(*editor);

	// It stays, and a letter leaves it.
	view.module.store(2);
	frames(*editor);
	check(view.tuneAll.load() && note("G") != nullptr, "another module in the views: still every module here");
	const auto kept = ViewMemory::toXml(view);
	const auto again = std::make_unique<ViewState>(), older = std::make_unique<ViewState>();
	ViewMemory::fromXml(*kept, *again);
	check(again->tuneAll.load(), "a session keeps it");
	juce::XmlElement old(*kept);
	old.removeAttribute("tuneAll");
	ViewMemory::fromXml(old, *older);
	check(!older->tuneAll.load(), "a session of before opens on a module");
	bool tidy = true;
	for (const auto &[wide, high] : {std::pair{1200, 640}, {1000, 1200}, {1900, 1060}})
	{
		editor->setSize(wide, high);
		frames(*editor);
		tidy &= column->getLocalBounds().contains(column->getLocalArea(note("B"), note("B")->getLocalBounds())) && column->getLocalBounds().contains(column->getLocalArea(note("C"), note("C")->getLocalBounds())) && note("C")->getHeight() > 6;
	}
	editor->setSize(1500, 940);
	frames(*editor);
	check(tidy, "in any window its twelve notes are there");
	check(press(*column, "Gamma"), "a letter");
	frames(*editor);
	check(!view.tuneAll.load() && note("G") == nullptr && view.module.load() == 2, "goes back to one module, even the one that was there");

	// The keys and the notes.
	view.keyboard.store(true);
	view.module.store(0);
	frames(*editor);
	auto *keys = named<PianoKeys>(*editor, "Keys");
	const auto looks = [&](juce::Component &on, juce::Rectangle<float> place, bool top)
	{
		const auto picture = on.createComponentSnapshot(place.getSmallestIntegerContainer());
		const float x = 0.5f * static_cast<float>(picture.getWidth());
		return picture.getPixelAt(juce::roundToInt(x), juce::roundToInt(static_cast<float>(picture.getHeight()) * (top ? 0.06f : 0.94f)));
	};
	const auto cold = [](juce::Colour c) { return c.getBlue() > c.getRed() + 25; };
	const auto warm = [](juce::Colour c) { return c.getRed() > c.getBlue() + 60; };
	set(state, "m1_tune_tonic", 2.0f);
	frames(*editor);
	check(cold(looks(*keys, keys->keyBounds(52), false)) && !cold(looks(*keys, keys->keyBounds(50), false)), "a key that is lower is cold from below, D is not");
	const auto tipAt = [&](int key) { const auto at = keys->localPointToGlobal(keys->keyBounds(key).getCentre().translated(0.0f, 20.0f)); juce::Desktop::getInstance().getMainMouseSource().setScreenPosition(at); return keys->getTooltip(); };
	const auto said = tipAt(52);
	std::printf("    the tip of the key: %s\n", said.toRawUTF8());
	set(state, "m1_tune_2", 2.2f);
	frames(*editor);
	check(warm(looks(*keys, keys->keyBounds(52), true)) && !cold(looks(*keys, keys->keyBounds(52), false)), "turned up, it is warm from above at once");
	set(state, "m1_tune_tonic", 4.0f);
	frames(*editor);
	check(!warm(looks(*keys, keys->keyBounds(52), true)) && cents(0, 6) > 40, "another tonic: the colours go to other keys");
	set(state, "m1_tune_tonic", 2.0f);
	set(state, "m1_geom", GEOM_MEMBRANE);
	set(state, "m1_exciter", ExciterStrike);
	set(state, "m1_keytrack", 0.0f);
	set(state, "m1_drum", DrumDarbouka);
	frames(*editor);
	check(!warm(looks(*keys, keys->keyBounds(52), true)), "a drum has no scale, and its keys no colour");
	set(state, "m1_geom", GEOM_STRING);
	set(state, "m1_exciter", ExciterPluck);
	set(state, "m1_keytrack", 1.0f);
	set(state, "m1_drum", 0.0f);
	take("Maqam Bayati, Saba");

	auto &data = processor->getSequencerData();
	const auto id = data.shown(0);
	auto phrase = data.phrases.edit(id);
	phrase.enabled = true;
	phrase.length = 4.0;
	int at = 0;
	for (const int pitch : {50, 52, 53, 55, 57, 58, 60, 62})
	{
		PhraseNote one;
		one.start = 0.5 * at++;
		one.length = 0.45;
		one.note = pitch;
		one.velocity = 0.8f;
		phrase.notes.push_back(one);
	}
	data.phrases.set(id, phrase);
	enterRoll(*editor, 0);
	frames(*editor);
	preview(*editor, "tuning-seen-bayati.png");
	auto *side = named<PhraseKeys>(*editor, "Phrase keys");
	check(side != nullptr && cold(looks(*side, side->keyOf(52).withLeft(side->keyOf(52).getWidth() * 0.63f).withRight(side->keyOf(52).getWidth() * 0.73f).reduced(0.0f, 1.0f), false)), "the keys of the roll tell it too");
	take("Slendro");
	frames(*editor);
	preview(*editor, "tuning-seen-slendro.png");
	check(TuningTint::shows(5.0f) && !TuningTint::shows(0.4f) && TuningTint::colour(50.0f).getFloatAlpha() > TuningTint::colour(5.0f).getFloatAlpha(), "the further, the stronger");
	std::printf("%d failures\n", failures);
	return failures != 0;
}
