// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/ParameterRegistry.h"
#include "models/gestures/LfoParams.hpp"
#include "support/stage/EditorHarness.hpp"
#include "core/gestures/GestureConstants.hpp"
#include "core/gestures/GesturePreview.h"
#include "models/bodies/ModuleGeom.hpp"
#include "widgets/modules/ModuleDisc.h"
#include "widgets/gestures/GestureCircle.h"
#include "widgets/gestures/GesturePicker.h"
#include "widgets/gestures/GesturesPage.h"
#include "widgets/shell/MenuPill.h"
#include <cstdio>

// The gestures of a module: eight of them, one shown at a time in a card, all of them in the Gestures view.
namespace
{
	bool modulationCycle(juce::Slider &knob, juce::Component &control)
	{
		using Theme = grm::CustomLookAndFeel;
		Theme::setModulation(knob, Theme::Mover::Gesture, 0.25f);
		if (Theme::modulation(knob, Theme::Mover::Gesture) != 0.25f)
			return false;

		control.setEnabled(false);
		if (Theme::modulation(knob, Theme::Mover::Gesture))
			return false; // A paint can precede the next animation frame.
		for (float amount : {0.5f, 0.0f, -0.5f})
		{
			Theme::setModulation(knob, Theme::Mover::Gesture, amount);
			if (Theme::modulation(knob, Theme::Mover::Gesture))
				return false;
		}

		control.setEnabled(true);
		if (Theme::modulation(knob, Theme::Mover::Gesture))
			return false; // No stale position before the first fresh frame.
		Theme::setModulation(knob, Theme::Mover::Gesture, 0.0f);
		if (Theme::modulation(knob, Theme::Mover::Gesture) != 0.0f)
			return false;
		Theme::setModulation(knob, Theme::Mover::Gesture, -0.25f);
		if (Theme::modulation(knob, Theme::Mover::Gesture) != -0.25f)
			return false;
		Theme::setModulation(knob, Theme::Mover::Gesture, std::nullopt);
		return !Theme::modulation(knob, Theme::Mover::Gesture);
	}
}

int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	using namespace instrument;
	juce::ScopedJuceInitialiser_GUI runtime;
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};
	{
		juce::Component panel;
		juce::Slider knob(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
		panel.addAndMakeVisible(knob);
		check(modulationCycle(knob, knob), "disable and restore the knob");
		check(modulationCycle(knob, panel), "disable and restore the parent panel");
	}
	const auto folder = juce::File::createTempFile("grm-tabs");
	const PresetLibrary library(folder, PresetLibrary::Removal::Permanently);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &state = processor->getAPVTS();
	auto legacy = state.copyState().createXml();
	auto *missing = legacy->getChildByAttribute("id", "m1_4_lfo_depth");
	if (!missing)
		return 1;
	legacy->removeChildElement(missing, true);

	GrmMonolithPluginEditor editor(*processor);
	openAside(editor);
	frames(editor);
	auto *card = named<juce::Component>(editor, "m1_card");
	if (!card)
		return 1;
	bool one = true;
	for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
	{
		one &= press(*card, "m1_gesture_" + juce::String(slot + 1));
		const auto id = juce::String(ParameterRegistry::lfoPrefix("m1_", slot)) + "lfo_depth";
		auto *depth = named<juce::Slider>(*card, id);
		one &= depth != nullptr;
		if (!depth)
			break;
		depth->setValue(0.125 * (slot + 1), juce::sendNotificationSync);
		one &= std::abs(state.getRawParameterValue(id)->load() - 0.125f * static_cast<float>(slot + 1)) < 1e-4f;
		for (int other = 0; other < LFOS_PER_MODULE; ++other)
			one &= (named<juce::Slider>(*card, juce::String(ParameterRegistry::lfoPrefix("m1_", other)) + "lfo_depth") != nullptr) == (other == slot);
	}
	check(one, "each number shows its own gesture, alone");

	// What a gesture moves is chosen over all the modules, in a panel of its own.
	const auto idOf = [](int slot, const char *base, int route = 0) { return juce::String(ParameterRegistry::lfoPrefix("m1_", slot)) + juce::String(gestures::routeId(base, route)); };
	const auto aim = [&](int slot, int target) { set(state, idOf(slot, gestures::TARGET_ID), static_cast<float>(target)); };
	const auto stored = [&](int slot, const char *base, int route = 0) { return state.getRawParameterValue(idOf(slot, base, route))->load(); };
	aim(1, LfoPan);
	aim(2, LfoDepthBase + 1);
	aim(3, LfoRateBase + 2);
	showView(*processor, editor, MainView::Gestures);
	auto *page = findVisible<GesturesPage>(editor, [](const auto &) { return true; });
	if (!page)
		return grmtest::editor::missing(__LINE__);
	const auto open = [&](int slot)
	{
		press(*page, idOf(slot, gestures::TARGET_ID));
		frames(editor);
		return findVisible<GesturePicker>(editor, [slot](const auto &picker) { return picker.getSlot() == slot; });
	};
	const auto offers = [&](int slot, const char *knob)
	{
		auto *picker = open(slot);
		auto *choice = picker ? named<juce::Button>(*picker, knob) : nullptr;
		const bool offered = choice != nullptr && choice->isEnabled();
		return picker != nullptr && press(*picker, "Done") && offered;
	};
	check(!offers(7, "Pan") && !offers(7, "Gesture 2 reach") && offers(7, "Size"), "a knob that moves already is not offered twice");
	check(!offers(1, "Gesture 4 reach") && !offers(7, "Gesture 8 pace"), "gestures never move each other in a circle");
	aim(1, LfoNone);
	frames(editor);
	check(offers(7, "Pan"), "a knob let go is offered again");

	auto *picker = open(7);
	if (!picker)
		return grmtest::editor::missing(__LINE__);
	const auto choose = [&](const char *name)
	{
		const bool done = press(*picker, name);
		flushChanges();
		frames(editor);
		return done;
	};
	check(choose("Distance") && stored(7, gestures::TARGET_ID) == LfoDistance && choose("Distance"), "the room distance can be assigned and released");
	check(choose("Size") && stored(7, gestures::TARGET_ID) == LfoSize && stored(7, gestures::MODULE_ID) == gestures::OWN && stored(7, gestures::AMOUNT_ID) == 1.0f, "a click and the gesture moves this knob, whole");
	check(choose("Pick in Beta") && choose("Size") && stored(7, gestures::TARGET_ID, 1) == LfoSize && stored(7, gestures::MODULE_ID, 1) == 2.0f, "a knob of another module as well");
	check(choose("Pick in Alpha") && choose("Size") && choose("Done"), "leave just the other module selected");
	picker = open(7);
	if (!picker)
		return grmtest::editor::missing(__LINE__);
	const auto *tab = named<juce::Button>(*picker, "Pick in Beta");
	const auto *size = named<juce::Button>(*picker, "Size");
	check(tab && tab->getToggleState() && size && size->getToggleState(), "the picker reopens on the selected module and knob");
	check(choose("Pick in Alpha") && choose("Size"), "add the first module back");
	auto *circle = named<GestureCircle>(editor, "Gesture circle");
	check(circle && circle->getFlowCount() == 1, "a wave runs from one module to the other");
	auto *amount = named<juce::Slider>(*picker, idOf(7, gestures::AMOUNT_ID, 1));
	if (!amount)
		return grmtest::editor::missing(__LINE__);
	amount->setValue(-0.5, juce::sendNotificationSync);
	flushChanges();
	check(std::abs(stored(7, gestures::AMOUNT_ID, 1) + 0.5f) < 1e-3f && GesturePreview(state).routing().owner(1, LfoSize) == 7, "by half, the other way");
	check(choose("Pick in Alpha") && choose("Gesture 1 pace") && choose("Gesture 1 reach") && stored(7, gestures::TARGET_ID, 3) == LfoDepthBase, "the pace and the reach of a gesture too");
	auto *fifth = named<juce::Button>(*picker, "Pan");
	check(fifth && !fifth->isEnabled(), "four things at most");
	auto *pill = named<MenuPill>(*page, idOf(7, gestures::TARGET_ID));
	check(pill && pill->getChoice() == "+3  Size", "the list says how many");
	check(press(*picker, "Drop Beta size") && (flushChanges(), frames(editor), circle->getFlowCount() == 0) && stored(7, gestures::TARGET_ID, 1) == LfoNone, "a cross lets one go");
	check(processor->edits().move(false) && stored(7, gestures::TARGET_ID, 1) == LfoSize && std::abs(stored(7, gestures::AMOUNT_ID, 1) + 0.5f) < 1e-3f, "one undo gives it back, by the same amount");
	set(state, "m2_geom", static_cast<float>(GEOM_OFF));
	frames(editor);
	frames(editor);
	check(choose("Pick in Beta") && named<juce::Button>(*picker, "Loss (1/Q)") == nullptr, "a module that is off offers nothing");
	press(*picker, "Done");
	check(findVisible<GesturePicker>(editor, [](const auto &) { return true; }) == nullptr, "Done puts it away");
	auto *window = open(7) ? findVisible<Popover>(editor, [](const auto &) { return true; }) : nullptr;
	check(window && window->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey)) && !window->isVisible(), "Escape too");
	window = open(7) ? findVisible<Popover>(editor, [](const auto &) { return true; }) : nullptr;
	if (window)
		dragMouse(*window, {3.0f, 3.0f}, {3.0f, 3.0f});
	check(window && !window->isVisible(), "and a click beside it");
	for (int route = 0; route < gestures::ROUTES; ++route)
		set(state, idOf(7, gestures::TARGET_ID, route), 0.0f);
	frames(editor);
	int rows = 0;
	for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
		rows += named<juce::Slider>(editor, juce::String(ParameterRegistry::lfoPrefix("m1_", slot)) + "lfo_depth") != nullptr;
	check(rows == LFOS_PER_MODULE, "the Gestures view has them all");

	// On the tempo or free, in triplets or not: beside every gesture, in its view and on a card.
	const auto keeps = [&](juce::Component &where, int slot)
	{
		const auto seen = [&](const char *id) { return named<juce::Button>(where, idOf(slot, id)) != nullptr; };
		const auto pace = [&](const char *id) { return named<juce::Slider>(where, idOf(slot, id)) != nullptr; };
		const auto turn = [&](const char *id)
		{
			if (auto *key = named<juce::Button>(where, idOf(slot, id)))
				key->setToggleState(!key->getToggleState(), juce::sendNotificationSync);
			frames(editor);
			return stored(slot, id) >= 0.5f;
		};
		const bool free = seen("lfo_sync") && !seen(LFO_TRIPLET_ID) && pace("lfo_rate") && !pace("lfo_sync_division");
		const bool held = turn("lfo_sync") && seen(LFO_TRIPLET_ID) && !pace("lfo_rate") && pace("lfo_sync_division") && turn(LFO_TRIPLET_ID);
		const auto now = GesturePreview(state).settings(0, slot);
		return free && held && now.syncToBpm && now.triplet && !turn(LFO_TRIPLET_ID) && !turn("lfo_sync") && pace("lfo_rate");
	};
	bool timed = true;
	for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
		timed &= keeps(*page, slot);
	check(timed, "each follows the tempo when asked, in triplets too");
	showView(*processor, editor, MainView::Overview);
	auto *shown = named<juce::Component>(editor, "m1_card");
	check(shown && press(*shown, "m1_gesture_5") && (frames(editor), keeps(*shown, 4)), "and so it does on its card");
	showView(*processor, editor, MainView::Gestures);
	if (argc > 1)
		preview(editor, argv[1]);

	// What turns around a module is seen as much as its depth: not at all without any, whole at the most.
	{
		auto *disc = named<ModuleDisc>(editor, "m1_disc");
		const auto depths = [&](float depth)
		{
			for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
				set(state, juce::String(ParameterRegistry::lfoPrefix("m1_", slot)) + "lfo_depth", depth);
			frames(editor);
			return disc->createComponentSnapshot(disc->getLocalBounds());
		};
		std::vector<float> before;
		for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
			before.push_back(state.getRawParameterValue(juce::String(ParameterRegistry::lfoPrefix("m1_", slot)) + "lfo_depth")->load());
		const auto none = depths(0.0f);
		const auto ink = [&](const juce::Image &seen)
		{
			double sum = 0.0;
			for (int y = 0; y < seen.getHeight(); ++y)
				for (int x = 0; x < seen.getWidth(); ++x)
					sum += std::abs(seen.getPixelAt(x, y).getBrightness() - none.getPixelAt(x, y).getBrightness());
			return sum;
		};
		const double still = ink(depths(0.0f)), light = ink(depths(0.1f)), half = ink(depths(0.5f));
		preview(editor, "gestures-half.png");
		const double whole = ink(depths(1.0f));
		preview(editor, "gestures-full.png");
		std::printf("  ink around the module: %.1f without depth, %.1f at a tenth, %.1f at half, %.1f at the most\n", still, light, half, whole);
		check(still < 0.05 * light && light < 0.8 * half && half < 0.85 * whole, "what turns around a module is as plain as its depth, and gone without any");
		// All eight, near one another: none is cut by the edge of what it turns in.
		{
			std::vector<float> targets;
			for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
			{
				targets.push_back(stored(slot, gestures::TARGET_ID));
				aim(slot, LfoPan + slot);
				set(state, juce::String(ParameterRegistry::lfoPrefix("m1_", slot)) + "lfo_depth", 0.125f * static_cast<float>(slot + 1));
			}
			flushChanges();
			frames(editor);
			const auto edge = [&](const juce::Image &seen)
			{
				double most = 0.0;
				for (int i = 0; i < seen.getWidth(); ++i)
					for (const auto at : {juce::Point<int>(i, 0), juce::Point<int>(i, seen.getHeight() - 1), juce::Point<int>(0, i), juce::Point<int>(seen.getWidth() - 1, i)})
						most = std::max(most, static_cast<double>(seen.getPixelAt(at.x, at.y).getBrightness() - none.getPixelAt(at.x, at.y).getBrightness()));
				return most;
			};
			double cut = 0.0;
			for (int i = 0; i < 24; ++i)
			{
				frames(editor, 3);
				cut = std::max(cut, edge(disc->createComponentSnapshot(disc->getLocalBounds())));
			}
			preview(editor, "gestures-eight.png");
			check(cut < 0.05, "eight of them at once turn without being cut");
			processor->viewState().mixer.store(true);
			showView(*processor, editor, MainView::Overview);
			frames(editor, 6);
			preview(editor, "gestures-eight-mixer.png");
			processor->viewState().mixer.store(false);
			showView(*processor, editor, MainView::Gestures);
			for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
				aim(slot, static_cast<int>(targets[static_cast<std::size_t>(slot)]));
			flushChanges();
			frames(editor);
			disc = named<ModuleDisc>(editor, "m1_disc");
		}
		set(state, juce::String(ParameterRegistry::lfoPrefix("m1_", 2)) + "lfo_depth", 0.0f);
		set(state, juce::String(ParameterRegistry::lfoPrefix("m1_", 3)) + "lfo_depth", 0.25f);
		frames(editor);
		preview(editor, "gestures-mixed.png");
		processor->viewState().mixer.store(true);
		frames(editor, 6);
		preview(editor, "gestures-mixer.png");
		processor->viewState().mixer.store(false);
		frames(editor, 6);
		for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
			set(state, juce::String(ParameterRegistry::lfoPrefix("m1_", slot)) + "lfo_depth", before[static_cast<std::size_t>(slot)]);
		frames(editor);
	}

	// While a sequence plays, its curves hold the knobs, in their own colour: a phrase at its place, the steps by their share.
	{
		auto &data = processor->getSequencerData();
		Phrase phrase = data.phrases.edit({0, 0});
		phrase.enabled = true;
		phrase.curve(LfoSize) = {{0.0, 0.2f, 0.0f}, {4.0, 0.6f, 0.0f}};
		data.phrases.set({0, 0}, phrase);
		data.heard[0].store(instrument::PatternId{0, 0}.index());
		data.phrasePositions[0].store(2.0);
		data.curveTargets({0, 1})[0].store(LfoTension);
		data.steps({0, 1})[3].gate.store(true);
		data.steps({0, 1})[3].curves[0].store(0.5f);
		data.heard[1].store(instrument::PatternId{0, 1}.index());
		data.places[1].store(3);
		SequencePreview preview(state, data); // what every knob of the window reads
		const auto played = [&](const char *id)
		{
			preview.advance();
			return preview.position(id);
		};
		const auto size = played("m1_size"), tension = played("m2_tension");
		check(size && std::abs(*size - 0.4f) < 1e-4f, "the curve of a phrase shows on its knob, where it is");
		check(tension && std::abs(*tension - 0.5f * state.getParameter("m2_tension")->getValue()) < 1e-4f, "the curve of the steps too");
		data.phrasePositions[0].store(-1.0);
		data.heard[1].store(-1);
		data.places[1].store(-1);
		check(!played("m1_size") && !played("m2_tension"), "at rest, nothing moves them");
		data.phrasePositions[0].store(2.0);
		set(state, "m1_sequencer", 0.0f);
		check(!played("m1_size"), "nor once the Sequencer switch of the module is off");
		set(state, "m1_sequencer", 1.0f);
		data.phrasePositions[0].store(-1.0);
	}

	juce::MemoryBlock snapshot;
	processor->getStateInformation(snapshot);
	check(library.write("Legacy", *legacy) && processor->getPresetManager().loadUser("Legacy") && state.getParameter("m1_4_lfo_depth")->getValue() == 0.0f, "an old preset gives a missing gesture its default");
	processor->setStateInformation(snapshot.getData(), static_cast<int>(snapshot.getSize()));
	check(state.getParameter("m1_4_lfo_depth")->getValue() == 0.5f && state.getParameter("m1_lfo_depth")->getValue() == 0.125f && state.getParameter("m1_8_lfo_depth")->getValue() == 1.0f, "a session finds them again");
	library.remove("Legacy");
	passed &= folder.deleteFile();
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
