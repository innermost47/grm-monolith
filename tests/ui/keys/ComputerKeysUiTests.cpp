// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The keyboard of the computer, one controller among the others: its letters play from the window, except where a view uses them.
#include <set>
#include "core/midi/ComputerKeys.h"
#include "support/stage/Application.hpp"
#include "support/stage/EditorHarness.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include "widgets/home/HomePanel.h"
#include "widgets/keys/ComputerKeysPill.h"
#include "widgets/keys/ControllerMenu.h"
#include "widgets/keys/KeyboardDock.h"
#include "widgets/keys/PianoKeys.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	// What it sends, without a window: the hand is a set of keys that are down.
	void alone()
	{
		juce::PropertySet settings;
		std::vector<juce::MidiMessage> sent;
		std::set<int> hand;
		const auto make = [&]
		{
			auto keys = std::make_unique<ComputerKeys>(settings, [&](const juce::MidiMessage &m) { sent.push_back(m); });
			keys->isDown = [&](int code) { return hand.count(juce::CharacterFunctions::toUpperCase(static_cast<juce::juce_wchar>(code))) > 0; };
			return keys;
		};
		auto keys = make();
		const auto down = [&](int code) { hand.insert(code); return keys->press(code); };
		const auto up = [&](int code) { hand.erase(code); keys->follow(); };
		check(!keys->isOn() && !down('A') && sent.empty(), "until the artist asks for it, a letter is a letter");
		up('A');
		keys->setLayout(KeyLayout::Qwerty);
		keys->turn(true);

		down('A');
		down('A'); // the system repeats a key that stays down
		down('W');
		check(sent.size() == 2 && sent[0].isNoteOn() && sent[0].getNoteNumber() == 60 && sent[1].getNoteNumber() == 61, "the middle row is the white keys, the one over it the black ones, and a key held down is heard once");
		down('X');
		check(keys->lowest() == 72 && sent.size() == 2, "a letter changes the octave, and what sounds goes on");
		up('A');
		check(sent.size() == 3 && sent[2].isNoteOff() && sent[2].getNoteNumber() == 60, "a key lets go of the note it began, whatever the octave has become");
		up('W');
		up('X');
		const int before = keys->strength();
		down('C');
		up('C');
		down('A');
		check(keys->strength() < before && sent.back().isNoteOn() && sent.back().getNoteNumber() == 72 && sent.back().getVelocity() == keys->strength(), "another one makes them softer");
		keys->silence();
		check(sent.back().isNoteOff() && sent.back().getNoteNumber() == 72, "when the letters go elsewhere, nothing hangs");
		up('A');
		for (int i = 0; i < 20; ++i)
			keys->shift(-1);
		const int lowest = keys->lowest();
		for (int i = 0; i < 20; ++i)
			keys->shift(1);
		check(lowest >= 0 && keys->lowest() + KeyPlaces::NOTES - 1 <= 127, "every octave has all its keys");

		keys->setLayout(KeyLayout::Azerty);
		sent.clear();
		down('Q');
		check(sent.size() == 1 && sent[0].getNoteNumber() == keys->lowest() && !keys->press('A'), "on a French keyboard, the same places play with other letters");
		up('Q');
		down('A');
		up('A');
		const int kept = keys->lowest(), strength = keys->strength();
		keys = make();
		check(keys->isOn() && keys->layout() == KeyLayout::Azerty && keys->lowest() == kept && keys->strength() == strength, "the application finds them again as they were");
		keys->setLayout(KeyLayout::System);
		std::set<juce::juce_wchar> letters;
		for (int i = 0; i < KeyPlaces::COUNT; ++i)
			letters.insert(KeyPlaces(KeyLayout::System).letter(i));
		check(letters.size() == KeyPlaces::COUNT && letters.count(0) == 0, "the system names every place, each with its own letter");
	}

	bool offers(const juce::PopupMenu &menu, const juce::String &text)
	{
		for (juce::PopupMenu::MenuItemIterator line(menu); line.next();)
			if (line.getItem().text == text)
				return true;
		return false;
	}

	void inTheWindow(const juce::File &folder)
	{
		juce::PropertySet settings;
		Application app(folder, settings);
		auto &processor = *app.processor;
		auto &keys = app.processor->standalone()->computer;
		VirtualKeyboard sound(processor);
		auto editor = std::make_unique<GrmMonolithPluginEditor>(processor);
		openAside(*editor);
		std::set<int> hand;
		keys.isDown = [&](int code) { return hand.count(juce::CharacterFunctions::toUpperCase(static_cast<juce::juce_wchar>(code))) > 0; };
		frames(*editor);
		if (auto *home = named<HomePanel>(*editor, "Home"))
			home->onClose();
		frames(*editor);
		keys.setLayout(KeyLayout::Qwerty);
		const auto down = [&](int code, juce::ModifierKeys mods = {}) { hand.insert(code); return editor->keyPressed(juce::KeyPress(code, mods, 0)); };
		const auto up = [&](int code) { hand.erase(code); editor->keyStateChanged(false); };
		const auto last = [&]
		{
			sound.live(0.15);
			frames(*editor, 2);
			return processor.midiRoutes().lastKey();
		};

		processor.viewState().keyboard.store(true);
		processor.viewState().focusOf(0).topic.store(static_cast<int>(FocusTopic::Keys));
		showView(processor, *editor, MainView::Focus);
		auto *menu = named<ControllerMenu>(*editor, "m1_controllers");
		auto *pill = named<ComputerKeysPill>(*editor, "computer_keys");
		if (menu == nullptr || pill == nullptr)
			return check(false, "the Keys page has the controllers and the letters");
		check(!down('A') && last().source < 0, "off, a letter plays nothing");
		up('A');
		check(offers(menu->choices(), "Computer keyboard"), "the keyboard of the computer is in the list of the controllers");
		menu->toggle(ComputerKeys::device().id);
		frames(*editor);
		check(keys.isOn() && menu->getPill().getChoice() == "Computer keyboard" && processor.midiRoutes().devicesOf(0).contains(ComputerKeys::device()), "chosen there, it plays that module");
		sound.settle();
		sound.listen();
		check(down('A'), "the letter is taken");
		const auto key = last();
		check(key.source >= 0 && processor.midiRoutes().nameOf(key.source) == "Computer keyboard" && key.note == 60 && sound.level(0.0, 0.15) > -60.0, "it is heard, as a controller of that name");
		std::printf("    %.1f dB, %s\n", sound.level(0.0, 0.15), pill->getPill().getChoice().toRawUTF8());
		preview(*editor, "computer-keys.png");
		up('A');
		check(!down('S', juce::ModifierKeys::ctrlModifier) || last().note == 60, "a shortcut stays a shortcut");
		up('S');

		// Whoever uses the letters keeps them, and what was held is let go.
		down('D');
		check(last().note == 64, "the white key two further");
		enterRoll(*editor, 0, "Paint roll");
		frames(*editor);
		check(editor->shared().letters.taken() != nullptr, "the brushes of Paint take the letters");
		up('D');
		check(!down('A') && last().note == 64, "there, they play no note");
		up('A');
		preview(*editor, "computer-keys-paint.png");
		press(*editor, "Close");
		frames(*editor);
		check(editor->shared().letters.taken() == nullptr && down('A') && last().note == 60, "they come back when it closes");
		up('A');

		if (press(*editor, "Home"))
		{
			frames(*editor);
			auto *home = named<HomePanel>(*editor, "Home");
			home->show("MIDI");
			frames(*editor);
			check(named<ComputerKeysPill>(*home, "computer_keys") != nullptr && down('G') && last().note == 67, "the home shows it with the others, and tells the last key");
			up('G');
			preview(*editor, "computer-keys-home.png");
			home->onClose();
			frames(*editor);
		}

		// A project knows its controllers: the one that is always there plays at once.
		juce::MemoryBlock state;
		processor.getStateInformation(state);
		processor.midiRoutes().choose(0, {});
		keys.turn(false);
		frames(*editor);
		processor.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
		frames(*editor);
		check(keys.isOn(), "a project that is played by it finds it on");
		down('A');
		editor.reset();
		sound.listen();
		sound.live(0.1);
		check(true, "the window closes on a key that is held");
	}

	// What is written on a key: its name, its letter, the tab of a drone, what it is to a mouth. None is over another, however small.
	void onTheKeys(const juce::File &folder)
	{
		juce::PropertySet settings;
		Application app(folder, settings);
		auto &processor = *app.processor;
		auto &letters = app.processor->standalone()->computer;
		GrmMonolithPluginEditor editor(processor);
		openAside(editor);
		loadInstrument(processor, "Speaking Voice");
		frames(editor);
		if (auto *home = named<HomePanel>(editor, "Home"))
			home->onClose();
		frames(editor); // which shows the project anew, or the visit to whoever comes first
		showView(processor, editor, MainView::Overview);
		if (!processor.viewState().keyboard.load())
			press(editor, "Keyboard");
		frames(editor);
		letters.setLayout(KeyLayout::Azerty);
		letters.turn(true);
		bool apart = true, full = false;
		for (const auto &[wide, high] : {std::pair{1900, 1060}, {1100, 700}, {1400, 760}, {700, 480}})
		{
			editor.setSize(wide, high);
			for (int i = 0; i < 12; ++i)
				letters.shift(-1);
			for (int octave = 0; octave < 9; ++octave, letters.shift(1))
			{
				frames(editor);
				auto *keys = findVisible<PianoKeys>(editor, [](const auto &) { return true; });
				if (keys == nullptr)
				{
					std::printf("    no keys in %d x %d\n", wide, high);
					apart = false;
					break;
				}
				for (int note = PianoLayout::FIRST; note <= PianoLayout::LAST; ++note)
				{
					const auto marks = keys->marksOf(note);
					const auto sign = marks.sign(16.0f);
					const std::vector<juce::Rectangle<float>> all{marks.name, marks.letter, marks.tab, sign};
					for (std::size_t a = 0; a < all.size(); ++a)
						for (std::size_t b = a + 1; b < all.size(); ++b)
							if (!all[a].isEmpty() && !all[b].isEmpty() && all[a].reduced(0.01f).intersects(all[b].reduced(0.01f)))
							{
								if (apart)
									std::printf("    key %d of %s, %d over %d\n", note, keys->keyBounds(note).toString().toRawUTF8(), static_cast<int>(a), static_cast<int>(b));
								apart = false;
							}
					full |= !marks.name.isEmpty() && !marks.letter.isEmpty() && note == 48;
				}
				if (letters.lowest() == 48)
					preview(editor, "keys-letters-" + juce::String(wide) + ".png");
			}
		}
		check(full, "a C has both its name and a letter");
		check(apart, "the letters, the names and the signs of the mouth are never one over the other, in any window");
		letters.turn(false);
	}

	void inAHost(const juce::File &folder)
	{
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
		processor->viewState().keyboard.store(true);
		GrmMonolithPluginEditor editor(*processor);
		processor->viewState().focusOf(0).topic.store(static_cast<int>(FocusTopic::Keys));
		showView(*processor, editor, MainView::Focus);
		check(named<ComputerKeysPill>(editor, "computer_keys") == nullptr && !editor.keyPressed(juce::KeyPress('A')), "in a DAW, the letters are the DAW's");
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-computer-keys");
	alone();
	inTheWindow(folder);
	onTheKeys(folder);
	inAHost(folder);
	folder.deleteRecursively();
	std::printf("%d failures\n", failures);
	return failures;
}
