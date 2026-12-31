// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "support/stage/EditorHarness.hpp"
#include "core/player/speech/WordReader.h"
#include "widgets/rolls/phrase/PhraseEditor.h"
#include "widgets/rolls/voice/WordField.h"

namespace grmtest::editor
{
	using namespace instrument;

	// A window where a song is written: a singer who says words, their roll, and the hands of whoever writes.
	struct SongStudio
	{
		explicit SongStudio(const juce::String &sound = "Singer with Words")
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
}
