// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/EditorHarness.hpp"
#include "core/modules/InstrumentKnobs.h"
#include "core/midi/KeyRangeConstants.hpp"
#include "core/modules/ModuleSounds.h"
#include "core/room/keys/RoomKeyConstants.hpp"
#include "core/room/keys/RoomKeyDesign.h"
#include "core/room/keys/RoomKeyLayouts.h"
#include "core/room/keys/RoomKeyPen.h"
#include "core/projects/ViewMemory.h"
#include "core/player/HesitationConstants.hpp"
#include "widgets/keys/KeyboardDock.h"
#include "widgets/mix/MixerDock.h"
#include "widgets/sequencer/SequencerDock.h"

// The keyboard under a view: the part of it that plays each module, and how far each module stands for each key.
namespace
{
	using namespace grmtest::editor;

	struct Window
	{
		explicit Window(const juce::File &folder) : processor(std::make_unique<GrmMonolithAudioProcessor>(folder))
		{
			processor->viewState().keyboard.store(true);
			processor->viewState().module.store(1);
			editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
			editor->setSize(Desk::WIDTH, Desk::HEIGHT);
			openAside(*editor);
			frames(*editor);
			dock = named<KeyboardDock>(*editor, "Keyboard dock");
		}
		float read(const juce::String &id) { return state().getRawParameterValue(id)->load(); }
		juce::AudioProcessorValueTreeState &state() { return processor->getAPVTS(); }
		bool undo()
		{
			const bool moved = processor->edits().move(false);
			frames(*editor);
			return moved;
		}
		std::unique_ptr<GrmMonolithAudioProcessor> processor;
		std::unique_ptr<GrmMonolithPluginEditor> editor;
		KeyboardDock *dock = nullptr;
	};

	float brightness(juce::Component &c, juce::Point<float> at)
	{
		return c.createComponentSnapshot(c.getLocalBounds()).getPixelAt(juce::roundToInt(at.x), juce::roundToInt(at.y)).getBrightness();
	}

	int ranges(const juce::File &folder)
	{
		Window w(folder);
		auto *bars = w.dock != nullptr ? named<KeyRanges>(*w.dock, "Key ranges") : nullptr;
		if (bars == nullptr)
			return missing(__LINE__);
		auto &keys = w.dock->getKeys();
		const auto middle = [&](int note) { return keys.getLayout().scale().place(note); };
		const auto bar = [&] { return bars->bar(1); };
		const auto pull = [&](float from, float to) { dragMouse(*bars, {from, bar().getCentreY()}, {to, bar().getCentreY()}); frames(*w.editor); };
		const auto limit = [&](const char *id) { return juce::roundToInt(w.read("m2_" + juce::String(id))); };
		using namespace instrument::keyrange;

		pull(bar().getX() + 5.0f, middle(48));
		if (!held(limit(LOW_ID) == 48 && limit(HIGH_ID) == 127, __LINE__))
			return 1;
		pull(bar().getRight() - 5.0f, middle(60));
		if (!held(limit(LOW_ID) == 48 && limit(HIGH_ID) == 60, __LINE__))
			return 1;
		pull(middle(54), middle(66)); // the whole, an octave up
		if (!held(limit(LOW_ID) == 60 && limit(HIGH_ID) == 72, __LINE__))
			return 1;
		pull(bar().getX() + 5.0f, middle(90)); // the low end never passes the high one
		if (!held(limit(LOW_ID) == 72 && limit(HIGH_ID) == 72 && w.undo() && limit(LOW_ID) == 60, __LINE__))
			return 1;
		if (!held(w.undo() && limit(LOW_ID) == 48 && limit(HIGH_ID) == 60, __LINE__)) // one step for the two ends
			return 1;

		// A key that nobody answers is darker, and it is again as soon as one does.
		for (const auto *other : {"m1_power", "m3_power", "m4_power"})
			set(w.state(), other, 0.0f);
		set(w.state(), "m2_power", 1.0f);
		set(w.state(), "m2_geom", static_cast<float>(instrument::GEOM_STRING));
		frames(*w.editor);
		const auto on = [&](int note) { return brightness(keys, keys.keyBounds(note).getCentre().translated(0.0f, 14.0f)); };
		if (!held(on(52) > 0.8f && on(76) < 0.6f, __LINE__))
			return 1;
		const auto at = juce::Point<float>(middle(54), bar().getCentreY());
		bars->mouseDoubleClick(mouse(*bars, at, at, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 2, false));
		frames(*w.editor);
		return held(limit(LOW_ID) == 0 && limit(HIGH_ID) == 127 && on(76) > 0.8f, __LINE__) ? 0 : 1;
	}

	int distances(const juce::File &folder)
	{
		using namespace instrument;
		Window w(folder);
		if (!held(named<RoomKeyView>(*w.dock, "Key distances") == nullptr, __LINE__) || !turnTo(*w.dock, "Distance"))
			return missing(__LINE__);
		frames(*w.editor);
		auto *view = named<RoomKeyView>(*w.dock, "Key distances");
		if (view == nullptr || !held(w.processor->viewState().keyDistance.load() && !view->isEnabled() && named<KeyRanges>(*w.dock, "Key ranges") == nullptr, __LINE__))
			return missing(__LINE__);
		auto *moves = control<ParamSwitch>(*w.dock, ROOM_KEY_ID);
		const auto press = [&](juce::Point<float> from, juce::Point<float> to, int clicks = 1) { dragMouse(*view, from, to, 0, clicks); frames(*w.editor); };
		press({200.0f, 10.0f}, {200.0f, 10.0f});
		if (moves == nullptr || !held(w.read("m2_room_key_curve") == RoomKeyZone, __LINE__)) // off: nothing is drawn
			return missing(__LINE__);
		moves->getButton().triggerClick();
		frames(*w.editor);
		if (!held(view->isEnabled(), __LINE__))
			return 1;

		// The keys are evenly spread along a curve, which so has no kink; what stands for a key is over it.
		const auto &keys = w.dock->getKeys();
		const float step = view->at(1, 61).x - view->at(1, 60).x;
		for (int note = PianoLayout::FIRST; note < PianoLayout::LAST; ++note)
			if (const auto key = keys.keyBounds(note); !held(std::abs(view->at(1, note + 1).x - view->at(1, note).x - step) < 0.01f && std::abs(view->at(1, note).x - key.getCentreX()) < 0.4f * key.getWidth(), __LINE__))
				return 1;

		// A click draws at once, over the key it falls on; what it does not touch stays.
		const auto curve = [&] { std::vector<float> ys; for (int note = PianoLayout::FIRST; note <= PianoLayout::LAST; ++note) ys.push_back(view->at(1, note).y); return ys; };
		const auto zone = curve();
		const auto low = view->at(1, 80.0);
		press({low.x, 14.0f}, {low.x, 14.0f});
		const auto after = curve();
		if (!held(w.read("m2_room_key_curve") == RoomKeyDrawn && std::abs(view->at(1, 80.0).y - 14.0f) < 5.0f, __LINE__))
			return 1;
		float apart = 0.0f;
		for (int note = PianoLayout::FIRST; note <= 58; ++note)
			apart = juce::jmax(apart, std::abs(after[static_cast<std::size_t>(note - PianoLayout::FIRST)] - zone[static_cast<std::size_t>(note - PianoLayout::FIRST)]));
		std::printf("  the rest of the curve moved by %.1f px at most\n", apart);
		if (!held(apart < 5.0f, __LINE__))
			return 1;
		if (!held(w.undo() && w.read("m2_room_key_curve") == RoomKeyZone && curve() == zone, __LINE__)) // in one step
			return 1;

		// A stroke across the keyboard is the curve.
		const auto from = view->getLocalBounds().toFloat().getBottomLeft().translated(2.0f, -8.0f), to = view->getLocalBounds().toFloat().getTopRight().translated(-2.0f, 8.0f);
		press(from, to);
		float off = 0.0f;
		for (int note = 28; note <= 100; ++note)
		{
			const auto point = view->at(1, note);
			off = juce::jmax(off, std::abs(point.y - (from.y + (to.y - from.y) * (point.x - from.x) / (to.x - from.x))));
		}
		std::printf("  the stroke is followed within %.1f px\n", off);
		if (!held(off < 4.0f, __LINE__))
			return 1;

		// Every octave: a note of the scale is the same everywhere.
		auto *repeats = control<ParamMenu>(*w.dock, "m2_room_key_repeats");
		if (repeats == nullptr)
			return missing(__LINE__);
		repeats->choose(roomkeys::EVERY_OCTAVE);
		frames(*w.editor);
		const auto key = view->at(1, 62.0);
		press({key.x, 12.0f}, {key.x, 12.0f});
		for (int note = 26; note <= 108; note += OCTAVE_SEMITONES)
			if (!held(std::abs(view->at(1, note).y - 12.0f) < 1.0f, __LINE__))
				return 1;
		const auto anywhere = juce::Point<float>(300.0f, 30.0f);
		view->mouseDoubleClick(mouse(*view, anywhere, anywhere, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 2, false));
		frames(*w.editor);
		if (!held(curve() == zone && w.read("m2_room_key_repeats") == 0.0f, __LINE__))
			return 1;

		// To draw on a ready-made curve starts from what it looks like, whatever the phases.
		auto *menu = control<ParamMenu>(*w.dock, "m2_room_key_curve");
		if (menu == nullptr)
			return missing(__LINE__);
		set(w.state(), ROOM_KEY_PHASE_ID, 40.0f);
		set(w.state(), "m2_room_key_phase", -70.0f);
		for (int ready = RoomKeyZone; ready < RoomKeyDrawn; ++ready)
		{
			menu->choose(ready);
			frames(*w.editor);
			const auto before = curve();
			menu->choose(RoomKeyDrawn);
			frames(*w.editor);
			const auto copy = curve();
			float most = 0.0f;
			for (std::size_t i = 0; i < copy.size(); ++i)
				most = juce::jmax(most, std::abs(copy[i] - before[i]) / static_cast<float>(view->getHeight()));
			std::printf("  %s: copied within %.0f %% of the height\n", roomkeys::CURVES[ready], 100.0f * most);
			if (!held(most < (ready == RoomKeyNarrow ? 0.22f : 0.1f), __LINE__))
				return 1;
		}

		// It is where the module stands, not its sound; and the window remembers what the keyboard shows.
		ViewState again;
		ViewMemory::fromXml(*ViewMemory::toXml(w.processor->viewState()), again);
		return held(!InstrumentKnobs::carries("room_key_point3") && !InstrumentKnobs::carries(roomkeys::REPEATS_ID) && !InstrumentKnobs::carries(roomkeys::CURVE_ID) && again.keyDistance.load(), __LINE__) ? 0 : 1;
	}
}

// The upper edge of the keyboard, and of the mixer, is pulled like that of the sequencer.
namespace
{
	// The four curves as a whole: those that come with the plugin, and the user's, which every project finds.
	int layouts(const juce::File &folder, const juce::String &picture)
	{
		using namespace instrument;
		Window w(folder);
		if (!turnTo(*w.dock, "Distance"))
			return missing(__LINE__);
		frames(*w.editor);
		auto *pill = named<RoomKeyLayoutMenu>(*w.dock, "Key layout");
		auto *view = named<RoomKeyView>(*w.dock, "Key distances");
		if (pill == nullptr || view == nullptr)
			return missing(__LINE__);
		int failed = 0;
		const auto hold = [&failed](bool ok, int line) { failed += held(ok, line) ? 0 : 1; };
		const auto choose = [](Window &window, const juce::String &name)
		{
			auto *menuOf = named<RoomKeyLayoutMenu>(*window.dock, "Key layout");
			const auto menu = menuOf != nullptr ? menuOf->menu() : juce::PopupMenu();
			for (juce::PopupMenu::MenuItemIterator item(menu); item.next();)
				if (item.getItem().text == name && item.getItem().action)
				{
					item.getItem().action();
					frames(*window.editor);
					return true;
				}
			return false;
		};
		const auto now = [&w] { return RoomKeyLibrary::capture(w.state()); };
		const auto away = [&w](int module, double key) { return 1.0 - RoomKeyDesign::proximity(module, key, RoomKeyPen::read(w.state(), module)); };

		const auto &all = RoomKeyLayouts::all();
		hold(pill->getChoice() == "Zones" && now().sameAs(all.front()) && w.read(ROOM_KEY_ID) == 0.0f, __LINE__);
		for (const auto &layout : all)
		{
			hold(choose(w, layout.name) && now().sameAs(layout) && pill->getChoice() == juce::String(layout.shortName) && w.read(ROOM_KEY_ID) == 1.0f && view->isEnabled(), __LINE__);
			hold(std::count_if(all.begin(), all.end(), [&](const auto &other) { return other.sameAs(layout); }) == 1, __LINE__);
		}
		hold(choose(w, "Two hands, two modules each"), __LINE__);
		for (const int m : {0, 1})
			hold(away(m, 40) < 0.05 && away(m, 84) > 0.95 && away(m + 2, 40) > 0.95 && away(m + 2, 84) < 0.05, __LINE__);
		hold(choose(w, "Alpha stays, the others pass") && away(0, 24) == 0.0 && away(0, 100) == 0.0, __LINE__);
		for (const auto &[m, key] : {std::pair<int, double>{1, 36.0}, {2, 64.0}, {3, 92.0}})
			hold(away(m, key) < 0.01 && away(m, key - 30.0) > 0.8 && away(m, key + 30.0) > 0.8, __LINE__);
		hold(choose(w, "Round the notes of an octave"), __LINE__);
		for (int m = 0; m < NUM_MODULES; ++m)
			hold(std::abs(away(m, 61) - away(m, 73)) < 1e-6 && away(m, 61 + 3 * m) < 0.01, __LINE__);

		// Each line of the menu shows its curves.
		{
			const auto menu = pill->menu();
			juce::Image sheet(juce::Image::ARGB, 360, 40 * static_cast<int>(all.size()), true);
			int drawn = 0;
			{
				juce::Graphics g(sheet);
				g.fillAll(juce::Colour(ui::palette().charcoalDark));
				for (juce::PopupMenu::MenuItemIterator item(menu); item.next();)
					if (auto *line = item.getItem().customComponent.get())
					{
						int width = 0, height = 0;
						line->getIdealSize(width, height);
						line->setSize(width, height);
						g.drawImageAt(line->createComponentSnapshot(line->getLocalBounds()), 0, 40 * drawn++);
					}
			}
			hold(drawn == static_cast<int>(all.size()), __LINE__);
			if (picture.isNotEmpty())
				if (juce::FileOutputStream out{juce::File(picture)}; out.openedOk())
					juce::PNGImageFormat().writeImageToStream(sheet, out);
		}

		// One step to undo it, its switch too.
		Window fresh(folder);
		turnTo(*fresh.dock, "Distance");
		frames(*fresh.editor);
		hold(choose(fresh, "Always near") && fresh.read(ROOM_KEY_ID) == 1.0f && fresh.undo() && fresh.read(ROOM_KEY_ID) == 0.0f && RoomKeyLibrary::capture(fresh.state()).sameAs(all.front()), __LINE__);

		// Drawn on, then kept: another project finds it.
		const juce::Point<float> from(300.0f, 30.0f), to(500.0f, 12.0f);
		dragMouse(*view, from, to);
		frames(*w.editor);
		hold(pill->getChoice() == "Edited" && choose(w, "Save this layout..."), __LINE__);
		auto *dialog = findVisible<Modal>(*w.editor, [](const Modal &) { return true; });
		auto *field = dialog != nullptr ? findVisible<juce::TextEditor>(*dialog, [](const auto &) { return true; }) : nullptr;
		auto *save = dialog != nullptr ? button(*dialog, "Save") : nullptr;
		if (field == nullptr || save == nullptr)
			return missing(__LINE__);
		field->setText("Mine");
		save->onClick();
		frames(*w.editor);
		hold(folder.getChildFile(RoomKeyLibrary::FOLDER).getChildFile("Mine.grmpreset").existsAsFile() && pill->getChoice() == "Mine", __LINE__);
		hold(!w.processor->getPresetManager().userPresetNames().contains("Mine"), __LINE__); // no sound of its own
		hold(choose(fresh, "Mine") && RoomKeyLibrary::capture(fresh.state()).sameAs(now()) && !now().sameAs(all.front()), __LINE__);
		PresetLibrary(folder.getChildFile(RoomKeyLibrary::FOLDER), PresetLibrary::Removal::Permanently).remove("Mine");
		hold(!choose(w, "Mine") && pill->getChoice() == "Edited", __LINE__);
		std::printf("  [%s] the four curves are chosen, kept and found again by name\n", failed == 0 ? "ok" : "FAIL");
		return failed;
	}

	int heights(const juce::File &folder)
	{
		Window w(folder);
		auto *edge = named<DockGrip>(*w.editor, "Keyboard dock edge");
		auto *page = named<juce::Component>(*w.editor, "Overview");
		auto *steps = named<SequencerDock>(*w.editor, "Sequencer dock");
		if (w.dock == nullptr || edge == nullptr || page == nullptr || steps == nullptr)
			return missing(__LINE__);
		auto &view = w.processor->viewState();
		auto &keys = w.dock->getKeys();
		int failed = 0;
		const auto hold = [&failed](bool ok, int line) { failed += held(ok, line) ? 0 : 1; };
		const auto pull = [&](DockGrip &grip, float up)
		{
			pullMouse(grip, {0.0f, -up});
			frames(*w.editor);
		};
		const auto numbers = [&] { return named<juce::Component>(*w.dock, "Key range") != nullptr; };
		const int usual = w.dock->getHeight(), lanes = steps->getHeight(), seen = page->getHeight(), key = keys.getHeight();
		hold(numbers(), __LINE__);
		pull(*edge, 100.0f);
		hold(w.dock->getHeight() == usual + 100 && steps->getHeight() == lanes && page->getHeight() == seen - 100, __LINE__);
		// A key never looks stretched: what it does not take goes to the curves over it.
		const auto shape = [&keys] { return keys.keyBounds(60).getHeight() / keys.keyBounds(60).getWidth(); };
		const auto place = keys.getBounds();
		hold(keys.getHeight() > key && shape() < 5.0f, __LINE__);
		view.keyDistance.store(true);
		frames(*w.editor);
		auto *curves = named<RoomKeyView>(*w.dock, "Key distances");
		hold(curves != nullptr && curves->getHeight() > RoomKeyView::HEIGHT + 80 && curves->getBottom() < keys.getY() && keys.getBounds() == place, __LINE__);
		pull(*edge, 2000.0f);
		hold(keys.getHeight() == place.getHeight() && curves->getHeight() > 2 * keys.getHeight(), __LINE__);
		view.keyDistance.store(false);
		frames(*w.editor);
		hold(page->getHeight() >= 250 && w.dock->getHeight() > usual + 100 && steps->getHeight() == lanes, __LINE__);
		pull(*edge, -2000.0f);
		auto *bars = named<KeyRanges>(*w.dock, "Key ranges");
		hold(w.dock->getHeight() < usual && !numbers() && keys.getHeight() >= 40 && bars != nullptr && bars->getHeight() >= 28, __LINE__);
		pull(*edge, 90.0f);
		const int chosen = w.dock->getHeight();

		// Everything open, each as tall as it can be: a view is still seen.
		view.mixer.store(true);
		press(*w.editor, "Sequencer"); // hidden, then back: the window shares its height again
		press(*w.editor, "Sequencer");
		frames(*w.editor);
		auto *mixer = named<MixerDock>(*w.editor, "Mixer dock");
		auto *rim = named<DockGrip>(*w.editor, "Mixer dock edge");
		if (mixer == nullptr || rim == nullptr)
			return missing(__LINE__);
		const int folded = mixer->getHeight(), gives = juce::jmin(60, page->getHeight() - 250); // a view keeps its least height
		pull(*rim, 60.0f);
		hold(gives > 20 && mixer->getHeight() == folded + gives && w.dock->getHeight() == chosen, __LINE__);
		pull(*edge, 2000.0f);
		pull(*rim, 2000.0f);
		enterRoll(*w.editor, 1);
		frames(*w.editor);
		hold(page->isVisible() && page->getHeight() >= 245 && page->getBottom() < steps->getY() && steps->getBottom() < mixer->getY() && mixer->getBottom() < w.dock->getY(), __LINE__);

		instrument::ViewState found;
		instrument::ViewMemory::fromXml(*instrument::ViewMemory::toXml(view), found);
		hold(found.keyboardHeight.load() == view.keyboardHeight.load() && found.keyboardHeight.load() > 0 && found.mixerHeight.load() == view.mixerHeight.load() && found.mixerHeight.load() > 0, __LINE__);
		button(*w.editor, "Close")->onClick();
		for (auto *grip : {edge, rim})
			grip->mouseDoubleClick(mouse(*grip, {}, {}, {}, 2, false));
		hold(w.dock->getHeight() == usual && mixer->getHeight() == folded, __LINE__);
		std::printf("  [%s] each panel under a view has the height its edge gives it\n", failed == 0 ? "ok" : "FAIL");
		return failed;
	}

	// How unsure a soft touch is, beside the weight of the keys: under the finger on every module, and taken back in one step.
	int hesitates(const juce::File &folder)
	{
		Window w(folder);
		if (auto *settings = awaitSettings(*w.editor, "m1_"); settings != nullptr && settings->onClick)
			settings->onClick();
		frames(*w.editor);
		const juce::String id = "m1_" + juce::String(instrument::hesitation::ID);
		if (!held(turnTo(*w.editor, "Keys"), __LINE__))
			return 1;
		auto *knob = reach<ParamKnob>(*w.editor, id);
		if (!held(knob != nullptr && knob->isEnabled() && w.read(id) == 0.0f, __LINE__)) // a perfect hand, as before it existed
			return 1;
		auto &param = *w.state().getParameter(id);
		param.beginChangeGesture(); // as a finger does
		set(w.state(), id, 40.0f);
		param.endChangeGesture();
		frames(*w.editor);
		return held(std::abs(w.read(id) - 40.0f) < 0.01f && w.undo() && w.read(id) == 0.0f, __LINE__) ? 0 : 1;
	}
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-keys");
	const int failed = ranges(folder) + distances(folder) + layouts(folder, argc > 1 ? juce::String(argv[1]) : juce::String()) + heights(folder) + hesitates(folder);
	folder.deleteRecursively();
	std::printf(failed == 0 ? "ALL KEYBOARD CHECKS PASSED\n" : "FAIL: %d of the keyboard checks\n", failed);
	return failed;
}
