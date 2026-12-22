// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "MixerPanel.h"
#include "../PluginProcessor.h"

MixerPanel::MixerPanel(juce::AudioProcessorValueTreeState& apvts, GrmMonolithAudioProcessor& p)
	: processor(p)
{
	const std::vector<std::tuple<juce::String, juce::String, juce::Colour>> modChannels = {
		{ "m1_", "ALP", juce::Colour(palette.terracotta) },
		{ "m2_", "BET", juce::Colour(palette.teal) },
		{ "m3_", "GAM", juce::Colour(palette.emerald) },
		{ "m4_", "DEL", juce::Colour(palette.mauve) }
	};

	auto& lf = grm::CustomLookAndFeel::getInstance();

	for (const auto& [prefix, title, col] : modChannels)
	{
		auto ch = std::make_unique<ChannelStrip>();
		ch->name = title;
		ch->colour = col;
		for (const auto &[suffix, shortName] : {std::pair<const char *, const char *>{"pan", "PAN"}, {"distance", "DIST"}})
		{
			ch->place.push_back(std::make_unique<MixerKnob>(apvts, prefix + suffix, shortName, col));
			addAndMakeVisible(*ch->place.back());
		}
		ch->fader = std::make_unique<juce::Slider>(juce::Slider::LinearVertical, juce::Slider::NoTextBox);
		ch->fader->setColour(juce::Slider::thumbColourId, col);
		ch->fader->getProperties().set(lf.getDrawTicksPropertyId(), 9);
		ch->fader->getProperties().set(lf.getDrawTicksSmallPropertyId(), true);
		ch->faderAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, prefix + "out_mix", *ch->fader);
		addAndMakeVisible(*ch->fader);

		ch->meter = std::make_unique<VuMeter>();
		addAndMakeVisible(*ch->meter);

		ch->label = std::make_unique<juce::Label>("", title);
		ch->label->setFont(juce::FontOptions(10.0f, juce::Font::bold));
		ch->label->setJustificationType(juce::Justification::centred);
		ch->label->setColour(juce::Label::textColourId, col);
		addAndMakeVisible(*ch->label);

		if (processor.isHostDriven())
		{
			ch->output = std::make_unique<juce::TextButton>("Dry");
			auto &output = *ch->output;
			output.setClickingTogglesState(true);
			output.setColour(juce::TextButton::buttonOnColourId, col);
			output.setColour(juce::TextButton::textColourOnId, juce::Colour(palette.obsidian));
			output.setTooltip("What this module's separate output carries when the host enables it: the module dry, or in the room");
			output.onStateChange = [&output] { output.setButtonText(output.getToggleState() ? "Room" : "Dry"); };
			ch->outputAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, prefix + instrument::STEM_ROOM_ID, output);
			addAndMakeVisible(output);
		}

		channels.push_back(std::move(ch));
	}

	masterChannel = std::make_unique<ChannelStrip>();
	masterChannel->name = "MST";
	masterChannel->colour = juce::Colour(palette.gold);

	masterChannel->fader = std::make_unique<juce::Slider>(juce::Slider::LinearVertical, juce::Slider::NoTextBox);
	masterChannel->fader->setColour(juce::Slider::thumbColourId, juce::Colour(palette.gold));
	masterChannel->fader->getProperties().set(lf.getDrawTicksPropertyId(), 9);
	masterChannel->fader->getProperties().set(lf.getDrawTicksSmallPropertyId(), true);
	masterChannel->faderAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "coup_level", *masterChannel->fader);
	addAndMakeVisible(*masterChannel->fader);

	masterChannel->meter = std::make_unique<VuMeter>();
	addAndMakeVisible(*masterChannel->meter);

	masterChannel->label = std::make_unique<juce::Label>("", "MST");
	masterChannel->label->setFont(juce::FontOptions(10.0f, juce::Font::bold));
	masterChannel->label->setJustificationType(juce::Justification::centred);
	masterChannel->label->setColour(juce::Label::textColourId, juce::Colour(palette.gold));
	addAndMakeVisible(*masterChannel->label);

	roomMode = std::make_unique<RoomModeWatcher>(apvts,
		[this](bool, bool keyed)
		{
			for (auto &channel : channels)
				for (auto &knob : channel->place)
					if (knob->getParameterId().endsWith("_distance"))
						knob->setEnabled(!keyed);
		});
}

std::vector<std::pair<juce::String, juce::Slider *>> MixerPanel::modulatableSliders() const
{
	std::vector<std::pair<juce::String, juce::Slider *>> sliders;
	for (const auto &ch : channels)
		for (const auto &knob : ch->place)
			sliders.push_back({knob->getParameterId(), &knob->getSlider()});
	return sliders;
}

void MixerPanel::updateMeters()
{
	for (size_t i = 0; i < channels.size(); ++i)
	{
		float pL = processor.getModulePeakL(static_cast<int>(i));
		float pR = processor.getModulePeakR(static_cast<int>(i));
		channels[i]->meter->setPeaks(pL, pR);
	}

	masterChannel->meter->setPeaks(processor.getMasterPeakL(), processor.getMasterPeakR());
}

void MixerPanel::paint(juce::Graphics& g)
{
	auto bounds = getLocalBounds().toFloat();

	ui::drawPanelFrame(g, bounds);

	auto headerArea = bounds.removeFromTop(20.0f);
	g.setColour(juce::Colour(palette.charcoalDark));
	g.fillRoundedRectangle(headerArea.reduced(1.0f), 3.0f);

	g.setColour(juce::Colour(palette.gold));
	g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
	g.drawText("MIXER", headerArea, juce::Justification::centred);
}

void MixerPanel::resized()
{
	auto bounds = getLocalBounds().reduced(4);
	bounds.removeFromTop(22.0f);

	const int numStrips = 5;
	float stripW = bounds.getWidth() / static_cast<float>(numStrips);

	for (int i = 0; i < 4; ++i)
	{
		auto r = bounds.removeFromLeft(stripW).reduced(1.0f, 0.0f);

		auto placeRow = r.removeFromBottom(static_cast<float>(MixerKnob::PREFERRED_HEIGHT));
		const float knobW = placeRow.getWidth() / static_cast<float>(channels[i]->place.size());
		for (auto &knob : channels[i]->place)
			knob->setBounds(placeRow.removeFromLeft(knobW).toNearestInt());
		r.removeFromBottom(4.0f);

		if (channels[i]->output)
		{
			channels[i]->output->setBounds(r.removeFromBottom(OUTPUT_HEIGHT).reduced(3.0f, 0.0f).toNearestInt());
			r.removeFromBottom(2.0f);
		}
		channels[i]->label->setBounds(r.removeFromBottom(16.0f).toNearestInt());
		r.removeFromBottom(2.0f);

		float faderW = r.getWidth() * 0.58f;
		channels[i]->fader->setBounds(r.removeFromLeft(faderW).toNearestInt());
		r.removeFromLeft(2.0f);

		auto meterArea = r.reduced(0.0f, 4.0f);
		channels[i]->meter->setBounds(meterArea.toNearestInt());
	}

	auto rM = bounds.reduced(1.0f, 0.0f);
	masterChannel->label->setBounds(rM.removeFromBottom(16.0f).toNearestInt());
	rM.removeFromBottom(2.0f);

	float faderW = rM.getWidth() * 0.55f;
	masterChannel->fader->setBounds(rM.removeFromLeft(faderW).toNearestInt());
	rM.removeFromLeft(2.0f);

	auto masterMeterArea = rM.reduced(0.0f, 4.0f);
	masterChannel->meter->setBounds(masterMeterArea.toNearestInt());
}
