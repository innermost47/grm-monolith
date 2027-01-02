// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The words of a song as a page, in the real window: read, clicked, written, pasted, corrected line by line, and followed while it plays.
#include "core/player/speech/WordReader.h"
#include "models/speech/Pronunciation.hpp"
#include "widgets/knobs/Segments.h"
#include "support/stage/SongStudio.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include "core/dice/NoteDice.h"
#include "core/rolls/sung/SongText.h"
#include "core/rolls/sung/SungSheet.h"
#include "widgets/rolls/voice/SingerPanel.h"
#include "widgets/rolls/voice/SongDicePanel.h"
#include "widgets/rolls/voice/SongPage.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	int failures = 0;
	Segments *shownSegments(juce::Component &in) { return findVisible<Segments>(in, [](const Segments &one) { return one.isShowing() && one.getName() == "Read as"; }); }

	void check(bool condition, const juce::String &what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what.toRawUTF8());
		failures += !condition;
	}

	struct Page : SongStudio
	{
		Page()
		{
			enterRoll(*editor, 0, "Voice roll");
			press(*editor, "Whole height");
			compose();
			press(*editor, "Words page");
			frames(*editor);
		}
		SongPage *page() { return shown<SongPage>(); }
		SongLine *line(int number)
		{
			return findVisible<SongLine>(*editor, [number](const SongLine &l) { return l.isShowing() && l.number() == number; });
		}
		SongField *field() { return shown<SongField>(); }
		juce::String text(int number) { return SongText(phrase(), data().trackGrid(data().shown(0)).barQuarters()).text(number); }
		void keep(const juce::String &whole)
		{
			field()->setText(whole);
			field()->keyPressed(juce::KeyPress(juce::KeyPress::returnKey, juce::ModifierKeys::ctrlModifier, 0));
			frames(*editor);
		}
		void clickWord(int number, float x)
		{
			auto *one = line(number);
			dragMouse(*one, {x, 14.0f}, {x, 14.0f});
			frames(*editor);
		}
	};

	void spelled()
	{
		Page s;
		const auto line = juce::String::fromUTF8("comme une lune \xc3\xa7" "a manque vraiment");
		press(*s.editor, "Write the song"); frames(*s.editor);
		s.keep(line);
		const auto before = s.text(0);
		auto *as = shownSegments(*s.editor);
		check(as != nullptr, "the page says how it reads");
		if (as == nullptr) return;
		as->button(1).triggerClick(); frames(*s.editor);
		check(s.text(0) == juce::String::fromUTF8("comme une lune \xc3\xa7" "a manque vrai-ment"), "read as French, a word is cut where it is heard");
		press(*s.editor, "Write the song"); frames(*s.editor);
		s.keep("les amis parlent");
		as->button(0).triggerClick(); frames(*s.editor);
		check(s.phrase().spelling == instrument::Spelling::Letters, "and letter by letter again");
		s.undo(); frames(*s.editor);
		check(s.phrase().spelling == instrument::Spelling::French && s.text(0) == "les a-mis parlent", "undone, it is French as before: " + s.text(0));
	}

	void written()
	{
		Page s;
		check(s.page() != nullptr && s.shown<SingerPanel>() == nullptr && s.line(1) != nullptr && s.line(2) == nullptr, "a page takes the place of the mouth, a line for each bar");
		press(*s.editor, "Write the song");
		frames(*s.editor);
		check(s.field() != nullptr, "Write opens the whole text");
		s.keep("ma li _ na\nso mi no ta ke ra");
		check(s.field() == nullptr && s.text(0) == "ma li _ na" && s.text(1) == "so mi no ta ke ra", "each line is on its bar: " + s.text(0) + " / " + s.text(1));
		check(s.phrase().waiting.size() == 2 && s.phrase().notes[2].word.holds && s.phrase().notes[7].word.text == "ta", "a vowel that goes on takes a note, and what has none waits at the end of its line");
		preview(*s.editor, "song-page.png");

		// A sound that was chosen by hand stays when another word is written.
		auto p = s.phrase();
		p.notes[3].word.sounds.vowels[0].drawn = p.notes[3].word.chosen = true;
		s.write(p);
		auto *first = s.line(0);
		first->mouseDoubleClick(mouse(*first, {40.0f, 14.0f}, {40.0f, 14.0f}, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 2, false));
		frames(*s.editor);
		check(s.field() != nullptr, "a double click writes too");
		s.keep("me li _ na\nso mi no ta ke ra");
		check(s.phrase().notes[0].word.text == "me" && s.phrase().notes[3].word.chosen && s.phrase().waiting.size() == 2, "a word that is corrected leaves the others as they were");
		s.undo();
		check(s.text(0) == "ma li _ na", "undone in one step");
		s.undo(true);

		press(*s.editor, "Write the song");
		frames(*s.editor);
		s.field()->setText("nothing of this");
		s.field()->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
		frames(*s.editor);
		check(s.field() == nullptr && s.text(0) == "me li _ na", "Escape leaves the song as it was");

		press(*s.editor, "Write the song");
		frames(*s.editor);
		s.field()->setText("");
		press(*s.editor, "Write the song");
		frames(*s.editor);
		check(s.text(0).isEmpty() && s.phrase().waiting.empty() && s.phrase().notes.size() == 8, "a page that is emptied takes no note away");
		s.undo();

		// Letters typed there start nothing.
		press(*s.editor, "Write the song");
		frames(*s.editor);
		s.field()->keyPressed(juce::KeyPress(juce::KeyPress::spaceKey, {}, ' '));
		check(!s.data().isPlaying.load(), "a space that is typed does not start the song");
	}

	void bare()
	{
		Page s;
		auto p = s.phrase();
		p.notes.clear();
		s.write(p);
		press(*s.editor, "Write the song");
		frames(*s.editor);
		s.keep("one line\nthen two\n\nand four of them");
		check(s.line(3) != nullptr && s.text(0) == "o-ne li-ne" && s.text(2).isEmpty() && s.text(3).startsWith("and"), "a song may be written before any note, with more lines than bars: " + s.text(0) + " / " + s.text(3));
		// Its first notes take its first words, and never those of a later bar.
		p = s.phrase();
		for (const double at : {0.0, 1.0, 4.0})
			p.notes.push_back({at, 0.5, 60, 0.7f});
		p.arrange();
		SungSheet::settle(p, 4.0);
		s.write(p);
		check(s.phrase().notes[1].word.text == "ne" && s.phrase().notes[2].word.text == "li" && s.phrase().notes.size() == 3, "its words go on the notes in their order");
	}

	// The hands of a keyboard, and the take that follows them.
	struct Hands
	{
		explicit Hands(Page &page) : s(page), keys(*page.processor) { keys.settle(); }
		void wait(double seconds)
		{
			for (double left = seconds; left > 1e-6; left -= 0.01)
			{
				keys.wait(juce::jmin(left, 0.01));
				s.processor->followTake();
			}
			frames(*s.editor, 2);
		}
		void sing(int key, double held = 0.3, double after = 0.15)
		{
			keys.down(key);
			wait(held);
			keys.up(key);
			wait(after);
		}
		Page &s;
		VirtualKeyboard keys;
	};

	void keyed()
	{
		Page s;
		auto p = s.phrase();
		p.notes.clear();
		s.write(p);
		press(*s.editor, "Write the song");
		frames(*s.editor);
		s.keep("ma lin so\nte ka ro");
		press(*s.editor, "Keys sing the words");
		flushChanges();
		frames(*s.editor);
		Hands hands(s);
		const auto &texts = s.processor->keyTexts();
		check(texts.get(0) != nullptr && texts.get(0)->syllables.size() == 6 && texts.next(0) == 0, "a click, and the keys have the song, though no note is written");

		hands.keys.down(55);
		hands.wait(0.3);
		check(texts.now(0) == 0 && texts.next(0) == 1, "a key sings its first syllable");
		preview(*s.editor, "song-keys.png");
		hands.keys.up(55);
		hands.wait(0.2);
		s.clickWord(1, 28.0f);
		check(texts.next(0) == 3, "a click on a word chooses where the keys go on from: " + juce::String(texts.next(0)));
		hands.keys.down(55);
		hands.wait(0.2);
		check(texts.now(0) == 3, "and they do");
		hands.keys.up(55);
		hands.wait(0.2);

		// What is recorded has the words that were sung.
		s.clickWord(0, 28.0f);
		press(*s.editor, "Record");
		press(*s.editor, "Play");
		hands.wait(0.3);
		hands.sing(55);
		hands.sing(57);
		hands.keys.down(59);
		hands.wait(0.3);
		hands.keys.down(60); // tied: the vowel goes on
		hands.wait(0.05);
		hands.keys.up(59);
		hands.wait(0.3);
		hands.keys.up(60);
		hands.wait(0.1);
		press(*s.editor, "Play");
		hands.wait(0.1);
		const auto taken = s.phrase();
		juce::StringArray said;
		for (const auto &n : taken.notes)
			said.add(juce::String(n.note) + (n.word.holds ? "_" : n.word.text));
		check(said.joinIntoString(" ") == "55ma 57lin 59so 60_", "each note of a take keeps what it sang: " + said.joinIntoString(" "));
		check(taken.waiting.size() == 3, "and what was sung waits no more: " + juce::String(static_cast<int>(taken.waiting.size())));
		preview(*s.editor, "song-taken.png");
		s.undo();
		check(s.phrase().notes.empty() && s.phrase().waiting.size() == 6, "undone, its words wait again");

		press(*s.editor, "Keys sing the words");
		flushChanges();
		frames(*s.editor);
		hands.keys.settle();
		hands.keys.down(55);
		hands.wait(0.2);
		check(texts.now(0) == KeyTexts::NONE, "a second click, and the keys are notes again");
		hands.keys.up(55);
		hands.wait(0.2);
	}

	// The dice, by their buttons: nobody has to have words.
	void diced()
	{
		Page s;
		auto *panel = s.shown<SongDicePanel>();
		check(panel != nullptr, "the dice are under the words");
		press(*s.editor, "Verse");
		frames(*s.editor);
		const auto tongue = s.phrase().dice.tongue;
		const auto first = s.text(0), second = s.text(1);
		check(tongue != nullptr && first.isNotEmpty() && second.isNotEmpty() && s.phrase().waiting.empty(), "one click, a tongue and a verse on the notes: " + first + " / " + second);
		preview(*s.editor, "song-dice.png");
		press(*s.editor, "Keep line 1");
		press(*s.editor, "Verse");
		frames(*s.editor);
		check(s.text(0) == first && s.text(1) != second && s.phrase().dice.tongue == tongue, "a line that is locked stays: " + s.text(1));
		const auto third = s.text(1);
		press(*s.editor, "Dice line 1");
		frames(*s.editor);
		check(s.text(0) == first, "its own dice too are shut");
		press(*s.editor, "Keep line 1");
		frames(*s.editor);
		press(*s.editor, "Dice line 1");
		frames(*s.editor);
		check(s.text(0) != first && s.text(1) == third, "one line alone: " + s.text(0));

		// More of them than there are bars.
		const auto of = [&](const juce::String &name) { return named<juce::Button>(*s.editor, name); };
		const auto shownLines = [&] { return SongText(s.phrase(), s.data().trackGrid(s.data().shown(0)).barQuarters()).lines(); };
		const auto was = s.phrase();
		press(*s.editor, "More lines");
		frames(*s.editor);
		check(shownLines() == 6 && s.text(0) == SongText(was, 4.0).text(0) && s.text(1) == SongText(was, 4.0).text(1) && s.text(2).isNotEmpty() && s.text(5).isNotEmpty() && s.phrase().length == was.length,
			  "four more lines, and those that were there stay: " + s.text(2) + " / " + s.text(3));
		check(s.line(5) != nullptr, "they are in sight");
		press(*s.editor, "More lines");
		frames(*s.editor);
		check(shownLines() == 10, "and four more");
		s.undo();
		s.undo();
		check(s.phrase() == was, "each in one step");

		// Every line locked: the dice write under them, and say so.
		press(*s.editor, "Keep line 1");
		frames(*s.editor);
		press(*s.editor, "Keep line 2");
		frames(*s.editor);
		check(of("Verse")->isEnabled() && of("Tongue")->isEnabled() && of("More lines")->isEnabled() && !of("New words each turn")->isEnabled() && of("New words each turn")->getTooltip().contains("padlock"),
			  "every line locked, the dice still have work; only the new words of each turn have none, and it says why");
		preview(*s.editor, "song-locked.png");
		press(*s.editor, "Verse");
		frames(*s.editor);
		check(shownLines() == 6 && s.text(0) == SongText(was, 4.0).text(0) && s.text(1) == SongText(was, 4.0).text(1), "Verse adds four lines under those that are locked");
		preview(*s.editor, "song-more.png");
		const auto fresh = s.text(3);
		press(*s.editor, "Verse");
		frames(*s.editor);
		check(shownLines() == 6 && s.text(3) != fresh && s.text(1) == SongText(was, 4.0).text(1), "again, it changes the new ones");
		for (int i = 0; i < 4; ++i) // both verses, both padlocks
			s.undo();
		check(s.phrase() == was, "undone, all of it");
		auto shut = was;
		shut.locked[NOTE_LANE] = true;
		s.write(shut);
		check(!of("Verse")->isEnabled() && !of("More lines")->isEnabled() && of("Verse")->getTooltip().contains("locked"), "a roll that is locked shuts them all, and they say why");
		s.write(was);
		s.undo();
		check(s.text(0) == first && s.text(1) == third, "undone, the line is back");
		press(*s.editor, "Tongue");
		frames(*s.editor);
		check(!(*s.phrase().dice.tongue == *tongue) && s.text(0) != first, "another tongue, and a verse in it: " + s.text(0) + " / " + s.text(1));
		s.undo();
		check(*s.phrase().dice.tongue == *tongue && s.text(0) == first, "undone, the tongue is back with its words");

		auto *rhymes = named<Segments>(*s.editor, "Rhymes");
		rhymes->button(2).onClick();
		frames(*s.editor);
		check(s.phrase().dice.scheme == RhymeScheme::AABA && s.text(0) != first, "another way to rhyme is another verse");
		s.undo();
		check(s.phrase().dice.scheme == RhymeScheme::AABB && s.text(0) == first && rhymes->getChosen() == 0, "undone in one step");

		// They change as the song goes round, and what a hand writes is not theirs.
		press(*s.editor, "New words each turn");
		frames(*s.editor);
		press(*s.editor, "Write the song");
		frames(*s.editor);
		s.keep(first + "\nma mi mo mu");
		check(s.phrase().dice.renews && s.phrase().dice.kept.count(1) == 1 && s.phrase().dice.kept.count(0) == 0, "a line written by hand is locked at once");
		Hands hands(s);
		press(*s.editor, "Play");
		hands.wait(4.2); // two bars at 120
		check(s.text(0) != first && s.text(1).startsWith("ma mi mo mu"), "once round, the other line has changed: " + s.text(0) + " / " + s.text(1));
		press(*s.editor, "Play");
		hands.wait(0.1);
		const auto stopped = s.text(0);
		hands.wait(0.3);
		check(s.text(0) == stopped, "stopped, nothing turns");

		// The dice of the notes, under a song: the words stay on their bars.
		juce::String all = s.text(0).removeCharacters("_ ") + "|" + s.text(1).removeCharacters("_ ");
		NoteDice(*s.processor).roll(NoteDice(*s.processor).one(0));
		frames(*s.editor);
		check(s.text(0).removeCharacters("_ ") + "|" + s.text(1).removeCharacters("_ ") == all, "another melody under the song leaves its words: " + s.text(0) + " / " + s.text(1));

		auto locked = s.phrase();
		locked.locked[NOTE_LANE] = true;
		s.write(locked);
		press(*s.editor, "Verse");
		frames(*s.editor);
		check(s.text(0).removeCharacters("_ ") + "|" + s.text(1).removeCharacters("_ ") == all, "a roll that is locked is not drawn over");
	}

	// The keys sing, another voice comes, then the first one again: they sing still. What a sound says itself is its own.
	void remembered()
	{
		SongStudio s;
		auto &names = s.processor->getPresetManager();
		const auto choose = [&](const juce::String &title)
		{
			for (int i = 0; i < names.factoryNames().size(); ++i)
				if (PresetManager::titleOf(names.factoryNames()[i]) == title)
					s.processor->edits().choosePreset(1 + names.userPresetNames().size() + i);
			flushChanges();
			frames(*s.editor);
		};
		const auto on = [&](const char *id) { return s.processor->getAPVTS().getRawParameterValue("m1_" + juce::String(id))->load() >= 0.5f; };
		enterRoll(*s.editor, 0, "Voice roll");
		frames(*s.editor);
		auto *keys = named<juce::Button>(*s.editor, "Keys sing the words");
		check(keys != nullptr && keys->isShowing() && s.shown<SongPage>() == nullptr && !keys->getToggleState(), "the button is over the notes, before the words are opened");
		preview(*s.editor, "voice-keys.png");
		bool there = true;
		for (const auto &[wide, high] : {std::pair{600, 420}, {900, 600}, {1200, 760}, {1900, 1060}})
		{
			s.editor->setSize(wide, high);
			frames(*s.editor);
			auto *one = named<juce::Button>(*s.editor, "Keys sing the words");
			there &= one != nullptr && one->getWidth() >= 40 && one->getParentComponent()->getLocalBounds().contains(one->getBounds());
		}
		check(there, "in any window");
		s.editor->setSize(1500, 940);
		frames(*s.editor);
		press(*s.editor, "Keys sing the words");
		flushChanges();
		check(on(vocal::WORD_KEYS_ID), "a click, and they sing");
		choose("Man Singer");
		check(!on(vocal::WORD_KEYS_ID), "another voice has no words");
		choose("Singer with Words");
		check(on(vocal::WORD_KEYS_ID), "the first one again: its keys sing, as they did");
		s.processor->edits().move(false);
		check(!on(vocal::WORD_KEYS_ID), "undone with its voice");
		s.processor->edits().move(true);
		check(on(vocal::WORD_KEYS_ID), "and done again");
		juce::MemoryBlock saved;
		s.processor->getStateInformation(saved);
		choose("Speaking Voice");
		check(on(vocal::MOUTH_KEYS_ID) && !on(vocal::WORD_KEYS_ID), "a voice whose keys are a mouth keeps them");
		choose("Singer with Words");
		check(on(vocal::WORD_KEYS_ID) && !on(vocal::MOUTH_KEYS_ID), "and lends them to nobody");
		enterRoll(*s.editor, 0, "Voice roll");
		press(*s.editor, "Keys sing the words");
		flushChanges();
		choose("Man Singer");
		choose("Singer with Words");
		check(!on(vocal::WORD_KEYS_ID), "turned off, they stay off");
		s.processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		flushChanges();
		choose("Man Singer");
		choose("Singer with Words");
		check(on(vocal::WORD_KEYS_ID), "a project that is opened again remembers too");
	}

	// The same settings among those of the keys of the module, and who hears whom.
	void inFocus()
	{
		SongStudio s;
		if (auto *settings = awaitSettings(*s.editor, "m1_"); settings != nullptr && settings->onClick)
			settings->onClick();
		frames(*s.editor);
		check(turnTo(*s.editor, "Keys"), "the keys have their page");
		const auto of = [&](const char *id) { return reach<ParamSwitch>(*s.editor, "m1_" + juce::String(id)); };
		auto *words = of(vocal::WORD_KEYS_ID), *ties = of(vocal::TIED_KEYS_ID), *mouth = of(vocal::MOUTH_KEYS_ID);
		check(words != nullptr && ties != nullptr && mouth != nullptr && words->isEnabled() && !ties->isEnabled(), "a tie means nothing until the keys sing words");
		if (words == nullptr || ties == nullptr)
			return;
		set(s.processor->getAPVTS(), "m1_" + juce::String(vocal::WORD_KEYS_ID), 1.0f);
		flushChanges();
		frames(*s.editor);
		check(ties->isEnabled(), "then it does");
		preview(*s.editor, "song-focus.png");
		set(s.processor->getAPVTS(), "m1_" + juce::String(vocal::MOUTH_KEYS_ID), 1.0f);
		flushChanges();
		frames(*s.editor);
		check(!ties->isEnabled() && !words->isEnabled(), "and a mouth comes first");

		check(turnTo(*s.editor, "Words"), "the voice has a Words page");
		frames(*s.editor);
		bool reachable = true;
		for (const auto &path : PRONUNCIATIONS)
		{
			auto *knob = reach<ParamKnob>(*s.editor, "m1_" + juce::String(path.id));
			reachable &= knob != nullptr && knob->isEnabled();
		}
		check(reachable, "each pronunciation can be reached in Focus");
		auto &state = s.processor->getAPVTS();
		const juce::String close = "m1_voice_e_close";
		set(state, close, 85.0f);
		flushChanges();
		frames(*s.editor);
		preview(*s.editor, "pronunciation.png");
		juce::MemoryBlock saved;
		s.processor->getStateInformation(saved);
		set(state, close, 0.0f);
		s.processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		flushChanges();
		check(std::abs(state.getRawParameterValue(close)->load() - 85.0f) < 0.01f, "the singer keeps Close E when the project reopens");
	}

	void followed()
	{
		Page s;
		press(*s.editor, "Write the song");
		frames(*s.editor);
		s.keep("ma li _ na\nso mi no ta");
		s.clickWord(0, 50.0f);
		press(*s.editor, "Mouth page");
		frames(*s.editor);
		check(s.shown<SingerPanel>() != nullptr && s.page() == nullptr, "the mouth is one click away");
		press(*s.editor, "Words page");
		VirtualKeyboard hands(*s.processor);
		hands.settle();
		press(*s.editor, "Play");
		hands.wait(0.6);
		frames(*s.editor, 3);
		preview(*s.editor, "song-sung.png");
		press(*s.editor, "Play");
		auto &view = s.processor->viewState();
		check(view.mouthFollows.load(), "it follows the singer");
		press(*s.editor, "Follow the singer");
		check(!view.mouthFollows.load(), "unless it is told not to");
		juce::MemoryBlock kept;
		s.processor->getStateInformation(kept);
		s.processor->viewState().wordsShown.store(false);
		s.processor->setStateInformation(kept.getData(), static_cast<int>(kept.getSize()));
		frames(*s.editor);
		check(s.processor->viewState().wordsShown.load() && s.text(0) == "ma li _ na", "and the session finds the page again");
		for (const auto &[w, h] : {std::pair{1000, 640}, {1100, 700}, {2000, 1200}})
		{
			s.editor->setSize(w, h);
			frames(*s.editor);
			preview(*s.editor, ("song-" + juce::String(w) + ".png").toRawUTF8());
		}
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	spelled();
	written();
	bare();
	keyed();
	diced();
	inFocus();
	remembered();
	followed();
	std::printf("%d failures\n", failures);
	return failures != 0;
}
