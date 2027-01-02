// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// A song is written as it is sung: a syllable on each note, its sounds under it, and the mouth beside.
#include "support/stage/SongStudio.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include "core/player/speech/SpokenSounds.h"
#include "core/player/speech/VowelMap.h"
#include "core/player/speech/WordReader.h"
#include "core/rolls/sung/SungTimes.h"
#include "widgets/rolls/phrase/PhraseEditor.h"
#include "widgets/rolls/voice/SingerPanel.h"
#include "widgets/rolls/voice/SyllableLine.h"
#include "widgets/rolls/voice/WordField.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	int failures = 0;

	void check(bool condition, const juce::String &what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what.toRawUTF8());
		failures += !condition;
	}

	void typed()
	{
		SongStudio s;
		check(s.data().rollOf(s.data().shown(0)) == RollKind::Voice, "a voice that says words brings its roll");
		check(enterRoll(*s.editor, 0, "Voice roll") && s.shown<PhraseRoll>() != nullptr, "it opens");
		press(*s.editor, "Whole height");
		s.compose();
		check(s.shown<SyllableLine>() != nullptr && s.shown<SingerPanel>() != nullptr, "the sounds are under the notes and the mouth beside them, with nothing to look for");
		const auto blank = s.phrase();
		s.twice(s.middle(0));
		check(s.shown<WordField>() != nullptr, "a double click on a note writes there");
		s.type("the sil-ver wa-");
		preview(*s.editor, "voice-typing.png");
		s.type("_ter ");
		check(s.shown<WordField>() != nullptr, "and it goes on");
		s.type("till\n");
		check(s.shown<WordField>() == nullptr, "Enter puts the pen down");
		check(s.text() == "the sil-ver wa- _ ter till", "a space, a hyphen, an underscore: " + s.text());
		bool same = s.phrase().notes.size() == blank.notes.size();
		for (std::size_t i = 0; same && i < blank.notes.size(); ++i)
			same = s.phrase().notes[i].start == blank.notes[i].start && s.phrase().notes[i].length == blank.notes[i].length && s.phrase().notes[i].note == blank.notes[i].note;
		check(same, "and no note has moved");
		s.undo();
		check(s.text() == "the sil-ver wa- _ ter", "undone syllable by syllable");
		s.undo(true);
		check(s.text() == "the sil-ver wa- _ ter till", "and done again");

		auto *roll = s.shown<PhraseRoll>();
		s.twice(s.middle(1));
		s.type("gol");
		s.shown<WordField>()->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
		frames(*s.editor);
		check(s.shown<WordField>() == nullptr && s.text() == "the sil-ver wa- _ ter till", "Escape leaves everything as it was");

		// Pasted, a line goes note by note, and what has no note waits.
		s.write(blank);
		roll->chooseNote(0);
		roll->writeWords();
		s.shown<WordField>()->insertTextAtCaret("la ma na ta ka sa fa ra pa ba");
		frames(*s.editor);
		check(s.phrase().waiting.size() == 2 && s.text() == "la ma na ta ka sa fa ra", "a line that is pasted goes on its notes, and two words wait: " + s.text());
		preview(*s.editor, "voice-waiting.png");
		const auto &frame = roll->getFrame();
		const juce::Point<float> after(frame.x(7.85), frame.row(52).getCentreY());
		SongStudio::clickMouse(*roll, after, 1);
		frames(*s.editor);
		check(s.phrase().notes.size() == 9 && s.phrase().waiting.size() == 1 && s.text().endsWith("pa"), "a new note takes the first of them");
		check(s.phrase().notes.size() == 9 && s.shown<WordField>() == nullptr, "one click writes a note, and asks nothing");

		// Space in the middle of a word plays nothing.
		s.twice(s.middle(2));
		s.type("la ");
		check(!s.processor->getSequencerData().isPlaying.load(), "a space that is typed does not start the song");
		s.type("\n");
	}

	void edited()
	{
		SongStudio s;
		enterRoll(*s.editor, 0, "Voice roll");
		press(*s.editor, "Whole height");
		s.compose("the sil-ver wa- _ ter till day");
		auto *roll = s.shown<PhraseRoll>();
		auto *line = s.shown<SyllableLine>();
		auto *panel = s.shown<SingerPanel>();
		if (roll == nullptr || line == nullptr || panel == nullptr)
			return check(false, "nothing to look at");
		check(!line->sounds().empty(), "every sound is there");
		const auto find = [&](std::size_t note, SungSound::Part part)
		{
			for (const auto &sound : line->sounds())
				if (sound.note == note && sound.part == part)
					return line->boundsOf(sound).getCentre();
			return juce::Point<float>();
		};
		dragMouse(*line, find(1, SungSound::Part::Before), find(1, SungSound::Part::Before));
		frames(*s.editor, 20);
		check(roll->chosenNote() == std::optional<std::size_t>(1) && panel->place().part == SungSound::Part::Before, "a click on a sound chooses it, and its note");
		preview(*s.editor, "voice-roll.png");
		auto *shape = findVisible<juce::Slider>(*panel, [](const auto &dial) { return dial.getName() == "Shape"; });
		if (shape == nullptr || !shape->isEnabled())
			return check(false, "no pronunciation for s");
		const auto centre = shape->getLocalBounds().toFloat().getCentre();
		dragMouse(*shape, centre, centre.translated(0.0f, -55.0f));
		frames(*s.editor);
		const auto local = [&] { return s.phrase().notes[1].word.sounds.before[0].shape; };
		check(local() > 0 && s.phrase().notes[1].word.sounds.vowels[0].shape == -1, "the s alone takes its own pronunciation");
		preview(*s.editor, "voice-pronunciation.png");
		s.undo();
		check(local() == -1, "undo follows the voice again");
		s.undo(true);
		check(local() > 0, "redo restores just this s");
		static_cast<juce::Component *>(shape)->mouseDoubleClick(mouse(*shape, centre, centre, juce::ModifierKeys::leftButtonModifier, 2, false));
		frames(*s.editor);
		check(local() == -1, "a double click follows the voice again");
		auto *table = s.shown<ConsonantTable>();
		auto *map = s.shown<VowelBoard>();
		if (table == nullptr || map == nullptr)
			return check(false, "no table");
		const int shaped = SpokenSounds::find("\xca\x83");
		dragMouse(*table, table->boundsOf(shaped).getCentre(), table->boundsOf(shaped).getCentre());
		frames(*s.editor);
		auto word = s.phrase().notes[1].word;
		check(word.sounds.before[0].which == shaped && word.chosen && word.text == "sil" && word.joins, "another consonant takes its place, and the word keeps its spelling");
		s.undo();
		check(s.phrase().notes[1].word.sounds.before[0].which == SpokenSounds::find("s"), "undone in one step");
		const auto open = VowelMap::spotOf(SpokenSounds::find("a"));
		dragMouse(*map, map->placeOf(VowelMap::spotOf(SpokenSounds::find("i"))), map->placeOf(open));
		frames(*s.editor);
		check(s.phrase().notes[1].word.sounds.vowels[0].which == SpokenSounds::find("a"), "a finger over the map gives the vowel");
		s.undo();
		check(s.phrase().notes[1].word.sounds.vowels[0].which == SpokenSounds::find("i"), "the whole drag is undone at once");
		press(*s.editor, "Long");
		frames(*s.editor);
		check(s.phrase().notes[1].word.sounds.vowels[0].drawn, "Long is written");
		s.undo();

		// The words go one note further, and back.
		roll->chooseNote(0);
		press(*s.editor, "Vibrato");
		const auto &frame = roll->getFrame();
		const float y = s.middle(6).y;
		dragMouse(*roll, {frame.x(5.1), y}, {frame.x(6.4), y - 20.0f});
		frames(*s.editor, 5);
		check(s.phrase().notes[6].contour.size() > 20 && s.phrase().notes[6].word.text == s.sung()[6].text, "a vibrato is on its note, which keeps its word");
		press(*s.editor, "Vibrato");
		press(*s.editor, "Line");
		dragMouse(*roll, {frame.x(1.1), s.middle(1).y}, {frame.x(1.9), s.middle(1).y - 2.0f * frame.rowHeight()});
		frames(*s.editor, 20);
		check(s.phrase().notes[1].contour.size() >= 2 && std::abs(s.phrase().notes[1].contour.back().value - 2.0f) < 1.2f, "the line goes where the hand goes");
		preview(*s.editor, "voice-line.png");
		s.twice(s.middle(1));
		check(s.phrase().notes[1].contour.empty(), "a double click makes it straight again");
		press(*s.editor, "Line");

		juce::MemoryBlock saved;
		s.processor->getStateInformation(saved);
		SongStudio back;
		back.processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		frames(*back.editor);
		check(back.phrase().voice && back.text() == s.text() && back.phrase().notes.size() == s.phrase().notes.size(), "saved and opened again, the song is there");

		// Another roll keeps the words, and so does an instrument without a mouth.
		press(*s.editor, "Roll");
		frames(*s.editor);
		const auto text = s.text();
		const bool turned = press(*s.editor, "Use Piano roll");
		frames(*s.editor);
		check(turned && s.text() == text && s.shown<SingerPanel>() == nullptr, "a piano roll shows no mouth, and keeps the words");
		press(*s.editor, "Roll");
		frames(*s.editor);
		press(*s.editor, "Use Voice roll");
		frames(*s.editor);
		loadInstrument(*s.processor, "Bansuri");
		frames(*s.editor);
		check(s.text() == text, "neither does a flute take them");
	}

	void vowels()
	{
		SongStudio s;
		enterRoll(*s.editor, 0, "Voice roll");
		press(*s.editor, "Whole height");
		s.compose();
		auto phrase = s.phrase();
		phrase.spelling = Spelling::French;
		const auto words = WordReader::line("du lait du lait", phrase.spelling);
		for (std::size_t i = 0; i < words.size() && i < phrase.notes.size(); ++i)
			phrase.notes[i].word = words[i];
		s.write(phrase);
		set(s.processor->getAPVTS(), "m1_voice_e_close", 100.0f);
		flushChanges();
		frames(*s.editor);
		auto *line = s.shown<SyllableLine>();
		auto *panel = s.shown<SingerPanel>();
		if (!line || !panel)
			return check(false, "no singer for the French phrase");
		for (const auto &sound : line->sounds())
			if (sound.note == 1 && sound.part == SungSound::Part::Vowel)
			{
				SongStudio::clickMouse(*line, line->boundsOf(sound).getCentre(), 1);
				break;
			}
		frames(*s.editor);
		auto *shape = findVisible<juce::Slider>(*panel, [](const auto &dial) { return dial.getName() == "Shape"; });
		if (!shape || !shape->isEnabled())
			return check(false, "no vowel to open");
		shape->setValue(0.0, juce::sendNotificationSync);
		frames(*s.editor);
		preview(*s.editor, "voice-lait.png");
		juce::MemoryBlock saved;
		s.processor->getStateInformation(saved);
		SongStudio back;
		back.processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		frames(*back.editor);
		const auto opened = back.phrase();
		check(back.text() == "du lait du lait" && opened.notes.size() >= 4 && opened.notes[1].word.sounds.vowels[0].shape == 0
			&& opened.notes[3].word.sounds.vowels[0].shape == -1 && back.processor->getAPVTS().getRawParameterValue("m1_voice_e_close")->load() == 100.0f,
			"reopening keeps the first lait open and lets the second follow the singer");
	}

	void fits()
	{
		SongStudio s;
		enterRoll(*s.editor, 0, "Voice roll");
		s.compose("the sil-ver wa- _ ter till day");
		frames(*s.editor, 10);
		preview(*s.editor, "voice-low.png");
		for (const auto &[w, h] : {std::pair{1000, 640}, {1100, 700}, {2000, 1100}})
		{
			s.editor->setSize(w, h);
			frames(*s.editor);
			auto *roll = s.shown<PhraseRoll>();
			check(roll != nullptr && roll->getWidth() > 300 && roll->getHeight() > 60, "it fits in a window of any size");
			preview(*s.editor, ("voice-" + juce::String(w) + ".png").toRawUTF8());
		}
		s.editor->setSize(1500, 940);
		press(*s.editor, "Whole height");
		frames(*s.editor);
		const int before = s.shown<PhraseRoll>()->getWidth();
		press(*s.editor, "Mouth, words");
		frames(*s.editor);
		check(s.shown<SingerPanel>() == nullptr && s.shown<PhraseRoll>()->getWidth() > before + 200, "the mouth goes away, and the notes take its place");
		press(*s.editor, "Mouth, words");
		frames(*s.editor);
		check(s.shown<SingerPanel>() != nullptr, "and comes back");

		SongStudio sitar("Sitar");
		enterRoll(*sitar.editor, 0);
		press(*sitar.editor, "Roll");
		frames(*sitar.editor);
		auto *use = findVisible<juce::TextButton>(*sitar.editor, [](const auto &b) { return b.getName() == "Use Voice roll"; });
		check(use != nullptr && !use->isEnabled() && use->getButtonText() == "Needs a voice", "a sitar is told what it needs");
	}

	// Played by the sequencer, with real time going by.
	// The next note is as long as the last one a hand has pulled, and never goes over the one after it.
	void sized(const juce::String &name)
	{
		SongStudio s(name == "Voice roll" ? "Singer with Words" : "Man Singer");
		enterRoll(*s.editor, 0, name);
		press(*s.editor, "Whole height");
		auto bare = s.phrase();
		bare.notes.clear();
		bare.length = 8.0;
		s.write(bare);
		auto *roll = s.shown<PhraseRoll>();
		const auto at = [&](double time, int key) { return juce::Point<float>(roll->getFrame().x(time) + 1.0f, roll->getFrame().row(key).getCentreY()); };
		const auto click = [&](double time, int key)
		{
			SongStudio::clickMouse(*roll, at(time, key), 1);
			frames(*s.editor);
		};
		const auto lengthAt = [&](double time, int key)
		{
			for (const auto &n : s.phrase().notes)
				if (std::abs(n.start - time) < 1e-6 && n.note == key)
					return n.length;
			return 0.0;
		};
		const int key = static_cast<int>(roll->getFrame().note(static_cast<float>(roll->getHeight()) * 0.5f));
		click(0.0, key);
		const double grid = lengthAt(0.0, key);
		check(grid > 0.0 && grid < 0.5, name + ": the first note takes the length of the grid");
		// Written and pulled in one gesture.
		dragMouse(*roll, at(1.0, key), at(1.0, key).withX(roll->getFrame().x(1.0 + 1.5 - grid) + 1.0f));
		frames(*s.editor);
		const double pulled = lengthAt(1.0, key);
		check(pulled >= 1.0, name + ": one is pulled longer, " + juce::String(pulled, 3));
		click(4.0, key + 1);
		check(std::abs(lengthAt(4.0, key + 1) - pulled) < 1e-6, name + ": the next one is as long");
		click(3.5, key + 1);
		check(std::abs(lengthAt(3.5, key + 1) - 0.5) < 1e-6 && std::abs(lengthAt(4.0, key + 1) - pulled) < 1e-6, name + ": before another of its pitch, it stops where that one begins");
		click(3.0, key + 2);
		const double beside = lengthAt(3.0, key + 2);
		check(std::abs(beside - (s.phrase().together() ? pulled : 0.5)) < 1e-6, name + ": over another pitch, it rings where notes ring together, and stops in a line");
		click(6.0, key);
		check(std::abs(lengthAt(6.0, key) - std::min(pulled, 2.0)) < 1e-6, name + ": what was cut is not what is remembered");
		click(7.5, key + 3);
		check(std::abs(lengthAt(7.5, key + 3) - 0.5) < 1e-6, name + ": nor does it go past the end of the roll");
		s.undo();
		check(lengthAt(7.5, key + 3) == 0.0, name + ": undone in one step");
	}

	void heard()
	{
		SongStudio s;
		enterRoll(*s.editor, 0, "Voice roll");
		press(*s.editor, "Whole height");
		s.compose("ma li _ na so mi _ no");
		VirtualKeyboard hands(*s.processor);
		hands.settle();
		hands.listen();
		press(*s.editor, "Play");
		std::vector<int> said;
		for (double t = 0.0; t < 4.0; t += 0.02)
		{
			hands.wait(0.02);
			if (std::abs(t - 0.6) < 0.01)
			{
				frames(*s.editor, 3);
				preview(*s.editor, "voice-sings.png");
			}
			if (const int now = s.processor->says(0); now >= 0 && (said.empty() || said.back() != now))
				said.push_back(now);
		}
		press(*s.editor, "Play");
		juce::String all;
		for (const int sound : said)
			all << juce::String::fromUTF8(SpokenSounds::at(sound).symbol);
		check(all.startsWith("malina") && all.contains("somino"), "it sings what is written: " + all);
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	typed();
	edited();
	vowels();
	fits();
	sized("Voice roll");
	sized("Piano roll");
	heard();
	std::printf("%d failures\n", failures);
	return failures != 0;
}
