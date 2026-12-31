// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// A song is written as it is sung: a syllable on each note, its sounds under it, and the mouth beside.
#include "support/stage/EditorHarness.hpp"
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

	struct Studio
	{
		explicit Studio(const juce::String &sound = "Singer with Words")
		{
			openAside(*editor);
			editor->setSize(1500, 940);
			showView(*processor, *editor, MainView::Overview);
			loadInstrument(*processor, sound);
			set(processor->getAPVTS(), "coup_room_on", 0.0f);
			frames(*editor);
		}
		SequencerData &data() { return processor->getSequencerData(); }
		Phrase phrase() { return data().phrases.edit(data().shown(0)); }
		void write(Phrase now)
		{
			now.arrange();
			data().phrases.set(data().shown(0), std::move(now));
			frames(*editor);
		}
		// Eight notes without a word, on two bars.
		void compose(const char *words = "")
		{
			Phrase p = phrase();
			p.enabled = p.voice = true;
			p.length = p.loopEnd = 8.0;
			p.notes = {{0.5, 0.5, 52, 0.7f}, {1.0, 1.0, 55, 0.7f}, {2.0, 0.5, 57, 0.7f}, {2.5, 1.0, 55, 0.7f}, {4.0, 0.5, 52, 0.7f}, {4.5, 0.5, 50, 0.7f}, {5.0, 1.5, 48, 0.7f}, {7.0, 0.8, 50, 0.7f}};
			const auto said = WordReader::line(juce::String::fromUTF8(words));
			for (std::size_t i = 0; i < p.notes.size() && i < said.size(); ++i)
				p.notes[i].word = said[i];
			write(p);
			press(*editor, "Whole phrase");
			frames(*editor, 5);
		}
		juce::String text() { return WordReader::text(sung()); }
		std::vector<SungWord> sung()
		{
			std::vector<SungWord> all;
			for (const auto &n : phrase().notes)
				all.push_back(n.word);
			while (!all.empty() && all.back().none())
				all.pop_back();
			return all;
		}
		template <typename Part> Part *shown() { return findVisible<Part>(*editor, [](const Part &c) { return c.isShowing(); }); }
		juce::Point<float> middle(std::size_t note) { return shown<PhraseRoll>()->boundsOf(phrase().notes[note]).getCentre(); }
		void twice(juce::Point<float> at)
		{
			auto *roll = shown<PhraseRoll>();
			clickMouse(*roll, at, 1);
			clickMouse(*roll, at, 2);
			frames(*editor);
		}
		void type(const char *text)
		{
			for (const auto c : juce::String::fromUTF8(text))
				if (auto *field = shown<WordField>())
					field->keyPressed(juce::KeyPress(c == '\n' ? juce::KeyPress::returnKey : static_cast<int>(c), {}, c == '\n' ? 0 : c));
			frames(*editor);
		}
		void undo(bool redo = false)
		{
			processor->edits().move(redo);
			frames(*editor);
		}
		static void clickMouse(juce::Component &c, juce::Point<float> at, int clicks)
		{
			dragMouse(c, at, at, 0, clicks);
		}
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-voice-roll"));
		std::unique_ptr<GrmMonolithPluginEditor> editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
	};

	void typed()
	{
		Studio s;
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
		Studio::clickMouse(*roll, after, 1);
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
		Studio s;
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
		Studio back;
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

	void fits()
	{
		Studio s;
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
		press(*s.editor, "Mouth");
		frames(*s.editor);
		check(s.shown<SingerPanel>() == nullptr && s.shown<PhraseRoll>()->getWidth() > before + 200, "the mouth goes away, and the notes take its place");
		press(*s.editor, "Mouth");
		frames(*s.editor);
		check(s.shown<SingerPanel>() != nullptr, "and comes back");

		Studio sitar("Sitar");
		enterRoll(*sitar.editor, 0);
		press(*sitar.editor, "Roll");
		frames(*sitar.editor);
		auto *use = findVisible<juce::TextButton>(*sitar.editor, [](const auto &b) { return b.getName() == "Use Voice roll"; });
		check(use != nullptr && !use->isEnabled() && use->getButtonText() == "Needs a voice", "a sitar is told what it needs");
	}

	// Played by the sequencer, with real time going by.
	void heard()
	{
		Studio s;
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
	fits();
	heard();
	std::printf("%d failures\n", failures);
	return failures != 0;
}
