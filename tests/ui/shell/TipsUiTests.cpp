// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The words that help, and those that can be hidden; the two words of the top bar that only a host needs (FINISHING).
#include "support/stage/EditorHarness.hpp"
#include "widgets/home/HomePanel.h"
#include "widgets/knobs/ParamKnob.h"
#include "widgets/knobs/Segments.h"
#include "widgets/shell/NavRail.h"
#include "widgets/shell/SideTip.h"
#include "widgets/mix/LoadView.h"
#include "widgets/shell/TipWindow.h"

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

	TipWindow *tipsOf(juce::Component &editor)
	{
		for (auto *layer : editor.getChildren())
			for (auto *child : layer->getChildren())
				if (auto *found = dynamic_cast<TipWindow *>(child))
					return found;
		return nullptr;
	}

	void hidden()
	{
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
		const auto folder = juce::File::createTempFile("grm-tips");
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
		auto editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
		openAside(*editor);
		showView(*processor, *editor, MainView::Overview);
		auto *tips = tipsOf(*editor);
		auto *play = named<juce::Button>(*editor, "Play");
		auto *rail = findVisible<NavRail>(*editor, [](const auto &) { return true; });
		if (tips == nullptr || play == nullptr || rail == nullptr)
			return check(false, "the window");
		juce::TextButton grey("grey");
		grey.setTooltip("Why it is grey");
		grey.setEnabled(false);
		const auto side = [&]
		{
			auto *item = named<juce::Button>(*rail, "Mixer");
			const auto centre = item->getLocalBounds().getCentre().toFloat();
			static_cast<juce::Component *>(item)->mouseEnter(mouse(*item, centre, centre, {}, 0, false));
			const bool there = findVisible<SideTip>(*editor, [](const auto &) { return true; }) != nullptr;
			static_cast<juce::Component *>(item)->mouseExit(mouse(*item, centre, centre, {}, 0, false));
			return there;
		};
		const auto says = [&](juce::Component &one) { return static_cast<juce::TooltipWindow *>(tips)->getTipFor(one).isNotEmpty(); };
		const bool able = says(*play);
		if (!able)
			std::printf("  (the window has no focus here: what JUCE itself refuses to say is not looked at)\n");
		check(processor->preferences().showsTips() && side(), "at first, the words are there");
		const auto toggle = [&]
		{
			press(*editor, "Home");
			frames(*editor);
			for (const char *tab : {"Display", "Window", "General"})
				if (named<juce::Button>(*editor, "Show tooltips") == nullptr)
					press(*editor, tab);
			auto *lever = named<juce::Button>(*editor, "Show tooltips");
			const bool there = lever != nullptr;
			if (there)
				lever->setToggleState(!lever->getToggleState(), juce::sendNotificationSync);
			frames(*editor);
			if (there && !processor->preferences().showsTips())
				preview(*editor, "home-tooltips.png");
			editor->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
			frames(*editor);
			return there;
		};
		check(toggle() && !processor->preferences().showsTips(), "a switch in Home hides them");
		rail = findVisible<NavRail>(*editor, [](const auto &) { return true; });
		check(!says(*play) && !side(), "at once, the names beside the rail too");
		check(!able || says(grey), "what is grey still says why");
		{
			auto other = std::make_unique<GrmMonolithAudioProcessor>(folder);
			auto again = std::make_unique<GrmMonolithPluginEditor>(*other);
			check(!again->shared().tips, "another project, another window: they stay hidden");
		}
		check(toggle() && processor->preferences().showsTips() && says(*play) == able && side(), "and the same switch brings them back");
		folder.deleteRecursively();
	}

	void notesOrScenes()
	{
		juce::MemoryBlock saved;
		{
			juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
			auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-keys-host"));
			GrmMonolithPluginEditor editor(*processor);
			openAside(editor);
			frames(editor);
			auto *keys = named<Segments>(editor, "Keys play");
			auto *words = named<juce::Label>(editor, "What the keys play");
			if (keys == nullptr || words == nullptr)
				return check(false, "in a host, the two words and what they mean are there");
			check(words->getText().contains("play the notes") && keys->button(0).getTooltip() != keys->button(1).getTooltip() && keys->button(1).getTooltip().contains("C1"), "in a host, each choice says what it does: " + words->getText());
			preview(editor, "keys-play-notes.png");
			check(press(editor, "Scenes") && processor->keysPlayScenes(), "a click: the keys launch scenes");
			frames(editor);
			check(words->getText().contains("launch the scenes") && words->getText().contains("C1"), "and the words follow: " + words->getText());
			preview(editor, "keys-play-scenes.png");
			bool tidy = true;
			for (const auto &[wide, high] : {std::pair{600, 420}, {1000, 700}, {1500, 940}, {1900, 1060}})
			{
				editor.setSize(wide, high);
				frames(editor);
				auto *load = findVisible<LoadView>(editor, [](const auto &) { return true; });
				if (words->isVisible() && load != nullptr)
					tidy &= !words->getBounds().intersects(load->getBounds()) && !words->getBounds().intersects(keys->getBounds());
				tidy &= keys->isVisible() && (load == nullptr || !keys->getBounds().intersects(load->getBounds()));
			}
			check(tidy, "in any window, nothing is over them");
			processor->getStateInformation(saved);
		}
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-keys-alone"));
		processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		GrmMonolithPluginEditor editor(*processor);
		openAside(editor);
		frames(editor);
		check(named<Segments>(editor, "Keys play") == nullptr && named<juce::Label>(editor, "What the keys play") == nullptr, "the application has neither");
		check(processor->getAPVTS().getRawParameterValue(SEQ_MIDI_MODE_ID)->load() > 0.5f && !processor->keysPlayScenes(), "a project that was left on scenes in a host plays notes here");
		processor->setRateAndBufferSizeDetails(48000.0, 512);
		processor->prepareToPlay(48000.0, 512);
		auto &data = processor->getSequencerData();
		data.selectScene(5);
		juce::AudioBuffer<float> audio(juce::jmax(2, processor->getTotalNumOutputChannels()), 512);
		juce::MidiBuffer midi;
		midi.addEvent(juce::MidiMessage::noteOn(1, SEQ_SCENE_KEY_FIRST, 0.8f), 0);
		for (int i = 0; i < 20; ++i)
		{
			audio.clear();
			processor->processBlock(audio, midi);
			midi.clear();
		}
		frames(editor);
		check(data.editedScene.load() == 5 && !data.isPlaying.load(), "and its keys launch nothing");
		juce::MemoryBlock back;
		processor->getStateInformation(back);
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
		auto host = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-keys-back"));
		host->setStateInformation(back.getData(), static_cast<int>(back.getSize()));
		check(host->keysPlayScenes(), "back in a host, its choice is there");
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	hidden();
	notesOrScenes();
	std::printf("%d failures\n", failures);
	return failures != 0;
}
