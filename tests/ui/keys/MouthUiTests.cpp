// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The piano as a mouth, in the real window: the button that lights it, the page that shows all it can say, its names on the keys, and what is left
// when it is turned off under the fingers.
#include <initializer_list>
#include <memory>
#include <string>
#include "core/player/speech/MouthTable.h"
#include "core/player/speech/SpokenSounds.h"
#include "core/player/speech/VowelMap.h"
#include "core/winds/VocalConstants.hpp"
#include "models/window/ViewState.hpp"
#include "support/stage/EditorHarness.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include "widgets/keys/KeysColumn.h"
#include "widgets/keys/MouthMarks.h"
#include "widgets/knobs/ParamSwitch.h"
#include "widgets/speech/ConsonantTable.h"
#include "widgets/speech/VowelBoard.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	int failures = 0;
	constexpr int LIPS = 36, AH = 53, NOTE = 64;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	class Bench
	{
	public:
		juce::File folder = juce::File::createTempFile("grm-mouth");
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
		VirtualKeyboard hands{*processor};
		GrmMonolithPluginEditor editor{*processor};

		Bench()
		{
			openAside(editor);
			loadInstrument(*processor, "Man Singer");
			processor->viewState().keyboard.store(true);
			set(processor->getAPVTS(), "coup_room", 3.0f); // small and furnished, or its echo hides a silence
			set(processor->getAPVTS(), "coup_furnish", 1.0f);
			showView(*processor, editor, MainView::Focus);
			hands.settle();
		}
		~Bench() { folder.deleteRecursively(); }
		float value(const char *knob) const { return processor->getAPVTS().getRawParameterValue(juce::String("m1_") + knob)->load(); }
		std::string hear(double seconds) // what is said meanwhile
		{
			std::string all;
			int last = -1;
			for (double past = 0.0; past < seconds; past += 0.01)
			{
				hands.wait(0.01);
				frames(editor, 1);
				if (const int now = processor->says(0); now >= 0 && now != last)
					all += SpokenSounds::at(last = now).symbol;
			}
			return all;
		}
		double level(double seconds)
		{
			hands.listen();
			hear(seconds);
			return hands.level(0.0, seconds);
		}
		bool choose(KeyMeaning meaning) // on the card of the module
		{
			showView(*processor, editor, MainView::Overview);
			auto *column = findVisible<KeysColumn>(editor, [](const auto &) { return true; });
			auto *one = column != nullptr ? column->button(static_cast<int>(meaning)) : nullptr;
			if (one == nullptr || !one->onClick)
				return false;
			one->onClick();
			frames(editor);
			hands.settle();
			preview(editor, "build/claude/cap/mouth-card.png");
			showView(*processor, editor, MainView::Focus);
			return true;
		}
	};

	int soundOf(const char *symbol) { return SpokenSounds::find(symbol); }
	void down(juce::Component &c, juce::Point<float> at) { c.mouseDown(mouse(c, at, at, juce::ModifierKeys::leftButtonModifier, 1, false)); }
	void up(juce::Component &c, juce::Point<float> at) { c.mouseUp(mouse(c, at, at, {}, 1, false)); }

	void lights(Bench &desk)
	{
		check(button(desk.editor, "Mouth") == nullptr, "a singer without words has no page of consonants");
		check(desk.choose(KeyMeaning::Mouth), "its keys can be a mouth");
		check(desk.value(vocal::MOUTH_KEYS_ID) == 1.0f && static_cast<int>(desk.value(vocal::STYLE_ID)) == vocal::Words, "that button gives it the style that has words");
		check(turnTo(desk.editor, "Mouth"), "and its page appears");
		frames(desk.editor);
		preview(desk.editor, "build/claude/cap/mouth-page.png");
	}

	// One of its boards, on the part of the page that has it when it is too short for all.
	template <class Board>
	Board *turnToBoard(Bench &desk, const juce::String &name)
	{
		auto *parts = named<Segments>(desk.editor, "Parts");
		for (int part = 0; parts != nullptr && part < parts->size() && named<Board>(desk.editor, name) == nullptr; ++part)
			parts->button(part).onClick();
		frames(desk.editor);
		return named<Board>(desk.editor, name);
	}

	void table(Bench &desk)
	{
		auto *board = turnToBoard<ConsonantTable>(desk, "Consonants");
		if (board == nullptr)
			return check(false, "the page has the table");
		int small = 0, there = 0;
		for (int s = 0; s < SpokenSounds::count(); ++s)
			if (const auto area = board->boundsOf(s); !area.isEmpty())
			{
				++there;
				small += area.getWidth() < 14.0f || area.getHeight() < 14.0f || !board->getLocalBounds().toFloat().contains(area);
			}
		std::printf("    %d consonants, %d too small, table %s\n", there, small, board->getBounds().toString().toRawUTF8());
		check(there > 60 && small == 0, "every consonant has its place, large enough for a finger");

		const auto m = board->boundsOf(soundOf("m")).getCentre();
		down(*board, m);
		const auto held = desk.hear(0.3);
		preview(desk.editor, "build/claude/cap/mouth-held.png");
		up(*board, m);
		const auto open = desk.hear(0.25);
		desk.hear(1.5);
		std::printf("    held: %s, then %s, then %d\n", held.c_str(), open.c_str(), desk.processor->says(0));
		check(held == "m" && open.find("a") != std::string::npos && desk.processor->says(0) < 0, "a click on a consonant holds it, its release opens it on a vowel, then nothing");

		auto *map = turnToBoard<VowelBoard>(desk, "Vowels");
		if (map == nullptr)
			return check(false, "the page has the map");
		preview(desk.editor, "build/claude/cap/mouth-vowels.png");
		const auto from = map->placeOf(VowelMap::spotOf(soundOf("i"))), to = map->placeOf(VowelMap::spotOf(soundOf("u")));
		down(*map, from);
		auto went = desk.hear(0.25);
		for (int k = 1; k <= 10; ++k)
		{
			const auto at = from + (to - from) * (0.1f * static_cast<float>(k));
			map->mouseDrag(mouse(*map, at, from, juce::ModifierKeys::leftButtonModifier, 1, true));
			went += desk.hear(0.04);
		}
		went += desk.hear(0.2);
		std::printf("    dragged: %s\n", went.c_str());
		check(went.front() == 'i' && went.back() == 'u' && went.size() > 3, "a finger goes from one vowel to another through those between");
		up(*map, to);
		desk.hear(1.0);
		check(desk.processor->says(0) < 0 && desk.level(0.2) < -50.0, "and lets go");

		board = turnToBoard<ConsonantTable>(desk, "Consonants");
		down(*board, m);
		desk.hear(0.2);
		desk.processor->viewState().module.store(1); // another page comes while the mouse is down
		desk.processor->viewState().view.store(static_cast<int>(MainView::Overview));
		frames(desk.editor, 5);
		desk.hear(1.0);
		check(desk.processor->says(0) < 0, "a page that goes away holds nothing");
		showView(*desk.processor, desk.editor, MainView::Focus);
	}

	void onThePiano(Bench &desk)
	{
		MouthMarks marks(desk.editor.shared());
		check(marks.moduleOf(LIPS) == 0 && marks.moduleOf(AH) == 0 && marks.moduleOf(NOTE) == MouthMarks::NOBODY && marks.takes(0, LIPS) && !marks.takes(1, LIPS), "the piano names the keys of the mouth, and leaves the melody alone");
		desk.hands.down(LIPS);
		desk.hear(0.1);
		marks.moved();
		const bool lips = marks.sounds(LIPS) && !marks.sounds(AH);
		desk.hands.down(AH);
		const auto said = desk.hear(0.3);
		desk.hands.up(LIPS);
		desk.hear(0.2);
		marks.moved();
		check(lips && !marks.sounds(LIPS) && marks.sounds(AH), "it lights what is being said");
		std::printf("    said: %s\n", said.c_str());
		preview(desk.editor, "build/claude/cap/mouth-piano.png");

		// The mode changes under the fingers.
		auto *keys = reach<ParamSwitch>(desk.editor, juce::String("m1_") + vocal::MOUTH_KEYS_ID);
		check(keys != nullptr, "the page has the switch too");
		check(desk.choose(KeyMeaning::Notes) && desk.value(vocal::MOUTH_KEYS_ID) == 0.0f, "one click and the keys are notes again");
		desk.hands.up(AH);
		desk.hear(1.0);
		check(desk.level(0.2) < -50.0, "nothing of what was held is left");
		marks.moved();
		check(marks.moduleOf(LIPS) == MouthMarks::NOBODY, "and the piano has its notes back");
		desk.hands.down(48);
		const double note = desk.level(0.5);
		desk.hands.up(48);
		desk.hear(1.0);
		check(note > -50.0, "where a vowel was, a note sings");
	}

	void remembers(Bench &desk)
	{
		desk.choose(KeyMeaning::Mouth);
		juce::MemoryBlock state;
		desk.processor->getStateInformation(state);
		desk.choose(KeyMeaning::Notes);
		desk.processor->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
		frames(desk.editor);
		check(desk.value(vocal::MOUTH_KEYS_ID) == 1.0f, "a project that speaks still does once it is opened again");
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	Bench desk;
	lights(desk);
	table(desk);
	onThePiano(desk);
	remembers(desk);
	std::printf("%d failures\n", failures);
	return failures;
}
