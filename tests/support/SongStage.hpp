// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <stdexcept>
#include "support/EditorHarness.hpp"
#include "support/VirtualKeyboard.hpp"
#include "core/PatternBank.h"
#include "widgets/MidiButtonMenu.h"

namespace grmtest::editor
{
	using namespace instrument;

	inline std::vector<instrument::PhraseNote> notesOf(const SequencerData &data, PatternId id)
	{
		const auto phrase = data.phrases.get(id);
		return phrase != nullptr ? std::vector<PhraseNote>(phrase->notes.begin(), phrase->notes.end()) : std::vector<PhraseNote>{};
	}

	// The application on its desk, hands on controllers, and time that goes by for the song, for the window and for the timer of the processor.
	struct SongStage
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-song-stage"));
		std::unique_ptr<GrmMonolithPluginEditor> editor;
		SequencerData &data = processor->getSequencerData();
		MidiButtons &buttons = processor->getMidiLearnManager().buttons();
		VirtualKeyboard hands{*processor}, others{*processor, 5};

		SongStage()
		{
			open();
			hands.settle(300);
		}
		void open()
		{
			editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
			openAside(*editor);
			showView(*processor, *editor, MainView::Overview);
		}
		// Time goes by for the song, for the window, and for the timer of the processor, which may have no window.
		void wait(double seconds)
		{
			for (double left = seconds; left > 1e-6; left -= 0.02)
			{
				hands.wait(juce::jmin(left, 0.02));
				refresh();
			}
		}
		void refresh()
		{
			if (editor != nullptr)
				frames(*editor, 1);
			else
				flushChanges();
			processor->followTake();
			processor->dicePads().advance();
			processor->autoDice().advance();
		}
		void hit(int pad, double held = 0.06)
		{
			hands.down(pad);
			wait(held);
			hands.up(pad);
			wait(0.03);
		}
		void turn(int cc, int value)
		{
			hands.control(cc, value);
			wait(0.02);
		}
		// Select only actions actually offered by the menu, including the remembered mode.
		bool chooseMidi(juce::Component &target, int button, const juce::String &text, bool requireTick = false)
		{
			const auto items = MidiButtonMenu::extra(context(), target, target.getLocalBounds(), button);
			juce::PopupMenu menu;
			items.add(menu);
			for (juce::PopupMenu::MenuItemIterator it(menu); it.next();)
			{
				const auto &item = it.getItem();
				if (item.isEnabled && item.text.startsWith(text) && item.itemID > 0 && (!requireTick || item.isTicked))
				{
					items.act(item.itemID);
					return true;
				}
			}
			return false;
		}
		void learn(int button, int pad)
		{
			const bool modes = midibutton::isLasting(button);
			const bool reassign = buttons.isLinked(button);
			const auto choice = !modes ? "MIDI Learn" : reassign ? "Reassign" : buttons.triggers(button) ? "Learn as Trigger" : "Learn as Latch";
			if (!chooseMidi(*editor, button, choice, modes && !reassign))
				throw std::runtime_error("Missing MIDI Learn option");
			wait(0.02);
			hit(pad);
		}
		void trigger(int button, bool on) { buttons.setTriggers(button, on); }
		UiContext &context() { return editor->shared(); }
		void playing(bool on)
		{
			if (data.isPlaying.load() != on)
				press(*editor, "Play");
			wait(0.02);
		}
	};

	inline std::vector<instrument::StepValues> stepsOf(const SequencerData &data, PatternId id)
	{
		std::vector<StepValues> all;
		for (const auto &one : data.steps(id))
			all.push_back(PatternBank::read(one));
		return all;
	}
}
