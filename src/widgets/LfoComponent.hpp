// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <cmath>
#include "../models/ui.hpp"
#include "../core/ParameterRegistry.h"
#include "../models/ChoiceIconSet.hpp"
#include "../models/LfoTarget.hpp"
#include "../models/LfoParams.hpp"
#include "AnalogSwitch.h"
#include "LfoTab.hpp"
#include "../core/LfoRouting.hpp"
#include "../style/Theme.hpp"
#include "IconChoiceSelector.h"
#include "ModuleControlWatcher.h"

// A module's LFO card: wave and target selectors, a free or BPM-synced rate, and modulation depth.
class LfoComponent : public juce::Component
{
public:
	LfoComponent(juce::AudioProcessorValueTreeState &apvts, const juce::String &module, const juce::String &prefix, const juce::String &title, juce::Colour accentColour, std::function<void(const juce::String &, juce::Component *)> rightClickCb = {})
		: cardTitle(title), modPrefix(prefix), cardColour(accentColour),
		  waveSelector(apvts, prefix + "lfo_wave", accentColour), targetSelector(apvts, prefix + "lfo_target", accentColour),
		  syncButton(accentColour),
		  onRightClick(rightClickCb), watcher(apvts, module, [this]
											  { updateEnabledState(); })
	{
		setupChoice(waveSelector, waveLabel, "Wave");
		setupChoice(targetSelector, targetLabel, "Target");

		rateLabel.setText("Rate", juce::dontSendNotification);
		rateLabel.setFont(juce::FontOptions(9.0f, juce::Font::bold));
		rateLabel.setJustificationType(juce::Justification::centred);
		rateLabel.addMouseListener(this, true);
		addAndMakeVisible(rateLabel);

		syncButton.setTooltip("Synchronize the LFO to the DAW tempo");
		syncButton.onStateChange = [this] { updateRateModeVisibility(); };
		syncButton.addMouseListener(this, true);
		syncAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, prefix + "lfo_sync", syncButton);
		addAndMakeVisible(syncButton);
		triplet.setClickingTogglesState(true);
		triplet.setTooltip("Triplet: three cycles in the time of two");
		triplet.onStateChange = [this] { refreshRateText(); };
		triplet.addMouseListener(this, true);
		addChildComponent(triplet);
		tripletAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, prefix + instrument::LFO_TRIPLET_ID, triplet);
		syncLabel.setText("SYNC", juce::dontSendNotification);
		syncLabel.setFont(juce::FontOptions(8.5f, juce::Font::bold));
		syncLabel.setJustificationType(juce::Justification::centred);
		syncLabel.setColour(juce::Label::textColourId, cardColour.brighter(0.25f));
		syncLabel.addMouseListener(this, true);
		addAndMakeVisible(syncLabel);

		rateSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
		rateSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
		rateSlider.setColour(juce::Slider::rotarySliderFillColourId, cardColour);
		rateAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, prefix + "lfo_rate", rateSlider);
		rateSlider.addMouseListener(this, true);
		addAndMakeVisible(rateSlider);

		syncRateSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
		syncRateSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
		syncRateSlider.setColour(juce::Slider::rotarySliderFillColourId, cardColour);
		syncRateSlider.setRange(0, instrument::LFO_SYNC_DIVISION_COUNT - 1, 1);
		syncRateSlider.getProperties().set(juce::Identifier("lfoSyncRate"), true);
		syncRateAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, prefix + "lfo_sync_division", syncRateSlider);
		syncRateSlider.addMouseListener(this, true);
		addAndMakeVisible(syncRateSlider);
		rateSlider.onValueChange = [this] { refreshRateText(); };
		syncRateSlider.onValueChange = [this] { refreshRateText(); };

		depthSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
		depthSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
		depthSlider.setColour(juce::Slider::rotarySliderFillColourId, cardColour);
		depthAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, prefix + "lfo_depth", depthSlider);
		depthSlider.addMouseListener(this, true);
		addAndMakeVisible(depthSlider);

		depthLabel.setText("LFO Depth", juce::dontSendNotification);
		depthLabel.setFont(juce::FontOptions(10.0f, juce::Font::bold));
		depthLabel.setJustificationType(juce::Justification::centred);
		depthLabel.addMouseListener(this, true);
		addAndMakeVisible(depthLabel);

		updateEnabledState();
		updateRateModeVisibility();
		targetSelector.setRows(2);
		targetSelector.setComponentID("destinations");
		for (auto *button : {&bodyTab, &modTab})
		{
			button->setColour(juce::TextButton::buttonOnColourId, cardColour);
			button->setColour(juce::TextButton::textColourOnId, juce::Colours::black);
			addAndMakeVisible(button);
		}
		bodyTab.setButtonText("Body");
		modTab.setButtonText("LFO");
		bodyTab.setTooltip("Module targets and None");
		modTab.setTooltip("R = rate or synced division, D = depth");
		bodyTab.onClick = [this] { showModTargets(false); };
		modTab.onClick = [this] { showModTargets(true); };
		showModTargets(targetSelector.getSelectedIndex() >= instrument::LfoRateBase);
	}

	void listen(std::function<void()> changed)
	{
		targetSelector.onSelection = [this, changed]
		{
			showModTargets(targetSelector.getSelectedIndex() >= instrument::LfoRateBase);
			changed();
		};
	}

	void setRouting(const instrument::LfoRouting &routing, int slot)
	{
		for (int t = 0; t < instrument::LFO_TARGET_COUNT; ++t)
			blocked[t] = !routing.available(slot, t);
		refreshTargets();
	}

	void showInputs(const instrument::LfoRouting &routing, int slot)
	{
		const auto swing = [&](int t) -> std::optional<float>
		{
			if (!routing.active(t))
				return std::nullopt;
			return static_cast<float>(routing.amount(t)) * 0.35f;
		};
		auto &speed = syncButton.getToggleState() ? syncRateSlider : rateSlider;
		grm::CustomLookAndFeel::setModulation(speed, swing(instrument::LfoRateBase + slot));
		grm::CustomLookAndFeel::setModulation(depthSlider, swing(instrument::LfoDepthBase + slot));
	}

	// The card follows its module: greyed with no body, each target named, drawn and dimmed as the knob it moves.
	void updateEnabledState()
	{
		const bool enabled = !watcher.bodyOff() && watcher.hasDirectInput();
		moduleEnabled = enabled;
		refreshTargets();

		waveSelector.setEnabled(enabled);
		targetSelector.setEnabled(enabled);
		rateSlider.setEnabled(enabled);
		syncRateSlider.setEnabled(enabled);
		syncButton.setEnabled(enabled);
		triplet.setEnabled(enabled);
		syncLabel.setEnabled(enabled);
		depthSlider.setEnabled(enabled);
		waveLabel.setEnabled(enabled);
		targetLabel.setEnabled(enabled);
		rateLabel.setEnabled(enabled);
		depthLabel.setEnabled(enabled);
		repaint();
	}

	instrument::LfoParams settings() const
	{
		instrument::LfoParams p;
		p.target = targetSelector.getSelectedIndex();
		p.wave = waveSelector.getSelectedIndex();
		p.depth = moduleEnabled ? depthSlider.getValue() : 0.0;
		p.rate = rateSlider.getValue();
		p.syncToBpm = syncButton.getToggleState();
		p.triplet = triplet.getToggleState();
		p.syncDivision = juce::roundToInt(syncRateSlider.getValue());
		return p;
	}

	void paint(juce::Graphics &g) override
	{
		auto bounds = getLocalBounds().toFloat();
		ui::Palette palette;

		g.setColour(juce::Colour(palette.charcoalDark));
		g.fillRoundedRectangle(bounds, 4.0f);

		g.setColour(juce::Colour(palette.darkGrey).withAlpha(0.8f));
		g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);

		auto headerArea = bounds.removeFromTop(18.0f);
		g.setColour(juce::Colour(palette.charcoal));
		g.fillRoundedRectangle(headerArea.reduced(1.0f), 3.0f);

		g.setColour(moduleEnabled ? cardColour : cardColour.withAlpha(0.35f));
		g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
		g.drawText(cardTitle, headerArea.reduced(6.0f, 0.0f), juce::Justification::centredLeft);
	}

	void resized() override
	{
		auto bounds = getLocalBounds().reduced(5, 1);
		bounds.removeFromTop(HEADER_HEIGHT);

		// Keep the control row fixed and share extra height between the icon rows.
		const int controlHeight = LABEL_HEIGHT + ui::PANEL_KNOB_HEIGHT;
		const int fixedHeight = LABEL_HEIGHT + TAB_HEIGHT + 2 * TAB_GAP + controlHeight;
		const int iconSpace = bounds.getHeight() - fixedHeight;
		if (iconSpace <= 0)
			return;
		const int extra = juce::jmax(0, iconSpace - MAX_WAVE_HEIGHT - MAX_TARGET_HEIGHT);
		bounds.removeFromTop(extra / 3);
		waveLabel.setBounds(bounds.removeFromTop(LABEL_HEIGHT));
		waveSelector.setBounds(bounds.removeFromTop(juce::jmin(MAX_WAVE_HEIGHT, (iconSpace + 2) / 3)));
		bounds.removeFromTop(TAB_GAP);
		auto destinations = bounds.removeFromTop(TAB_HEIGHT);
		modTab.setBounds(destinations.removeFromRight(32).reduced(1, 0));
		bodyTab.setBounds(destinations.removeFromRight(36).reduced(1, 0));
		targetLabel.setBounds(destinations);
		bounds.removeFromTop(TAB_GAP);
		targetSelector.setBounds(bounds.removeFromTop(juce::jmin(MAX_TARGET_HEIGHT, bounds.getHeight() - controlHeight)));
		bounds = bounds.withSizeKeepingCentre(bounds.getWidth(), controlHeight);

		const int columnWidth = (bounds.getWidth() - ROW_GAP * 2) / 3;
		auto rateArea = bounds.removeFromLeft(columnWidth);
		bounds.removeFromLeft(ROW_GAP);
		auto syncArea = bounds.removeFromLeft(columnWidth);
		bounds.removeFromLeft(ROW_GAP);
		rateLabel.setBounds(rateArea.removeFromTop(LABEL_HEIGHT));
		rateSlider.setBounds(rateArea);
		syncRateSlider.setBounds(rateArea);
		syncLabel.setBounds(syncArea.removeFromTop(LABEL_HEIGHT));
		auto switches = syncArea.withSizeKeepingCentre(SYNC_SWITCH_WIDTH + 24, SYNC_CONTROL_HEIGHT);
		triplet.setBounds(switches.removeFromRight(21));
		syncButton.setBounds(switches.removeFromLeft(SYNC_SWITCH_WIDTH));
		depthLabel.setBounds(bounds.removeFromTop(LABEL_HEIGHT));
		depthSlider.setBounds(bounds);
	}

	void mouseDown(const juce::MouseEvent &e) override
	{
		if (e.mods.isPopupMenu())
		{
			juce::String paramId = "";
			juce::Component *target = nullptr;

			if (e.eventComponent == &waveSelector || e.eventComponent == &waveLabel)
			{
				paramId = modPrefix + "lfo_wave";
				target = &waveSelector;
			}
			else if (e.eventComponent == &targetSelector || e.eventComponent == &targetLabel)
			{
				paramId = modPrefix + "lfo_target";
				target = &targetSelector;
			}
			else if (e.eventComponent == &triplet)
			{
				paramId = modPrefix + instrument::LFO_TRIPLET_ID;
				target = &triplet;
			}
			else if (e.eventComponent == &syncButton || e.eventComponent == &syncLabel)
			{
				paramId = modPrefix + "lfo_sync";
				target = &syncButton;
			}
			else if (e.eventComponent == &rateSlider || e.eventComponent == &syncRateSlider || e.eventComponent == &rateLabel)
			{
				const bool isSync = syncButton.getToggleState();
				paramId = modPrefix + (isSync ? "lfo_sync_division" : "lfo_rate");
				target = isSync ? static_cast<juce::Component *>(&syncRateSlider) : static_cast<juce::Component *>(&rateSlider);
			}
			else if (e.eventComponent == &depthSlider || e.eventComponent == &depthLabel)
			{
				paramId = modPrefix + "lfo_depth";
				target = &depthSlider;
			}

			if (paramId.isNotEmpty() && onRightClick)
			{
				onRightClick(paramId, target);
			}
		}
	}

private:
	static constexpr int HEADER_HEIGHT = 18;
	static constexpr int LABEL_HEIGHT = 12;
	static constexpr int MAX_WAVE_HEIGHT = 24;
	static constexpr int MAX_TARGET_HEIGHT = 48;
	static constexpr int ROW_GAP = 3;
	static constexpr int TAB_HEIGHT = 13;
	static constexpr int TAB_GAP = 4;
	static constexpr int SYNC_SWITCH_WIDTH = 54;
	static constexpr int SYNC_CONTROL_HEIGHT = 18;

	void refreshRateText()
	{
		const juce::String valueText = syncButton.getToggleState()
			? juce::String(instrument::lfoSyncDivisionLabel(static_cast<int>(std::lround(syncRateSlider.getValue())))) + (triplet.getToggleState() ? " T" : "")
			: juce::String(rateSlider.getValue(), 2) + " Hz";
		if (rateLabel.getText() != valueText)
			rateLabel.setText(valueText, juce::dontSendNotification);
	}

	void updateRateModeVisibility()
	{
		const bool sync = syncButton.getToggleState();
		triplet.setVisible(sync);
		rateSlider.setVisible(!sync);
		syncRateSlider.setVisible(sync);
		refreshRateText();
	}

	void showModTargets(bool mods)
	{
		bodyTab.setToggleState(!mods, juce::dontSendNotification);
		modTab.setToggleState(mods, juce::dontSendNotification);
		targetSelector.setRange(mods ? instrument::LfoRateBase : 0,
			mods ? instrument::LFO_TARGET_COUNT : instrument::LfoRateBase);
	}

	void refreshTargets()
	{
		auto targets = targetSelector.getChoices();
		for (int t = instrument::LfoNone + 1; t < static_cast<int>(targets.size()); ++t)
		{
			auto &item = targets[static_cast<size_t>(t)];
			if (t >= instrument::LfoRateBase)
			{
				const bool speed = t < instrument::LfoDepthBase;
				const juce::String number(1 + (t - instrument::LfoRateBase) % instrument::LFOS_PER_MODULE);
				item.symbol = (speed ? "R" : "D") + number;
				item.name = "LFO " + number + (speed ? " Rate / Division" : " Depth");
				item.active = !blocked[t];
			}
			else
			{
				const auto view = watcher.view(instrument::ParameterRegistry::lfoTargetSuffix(t));
				item = {juce::String(view.label), ui::targetIcon(view.meaning), view.heard && !blocked[t]};
			}
		}
		targetSelector.setChoices(std::move(targets));
	}

	void setupChoice(IconChoiceSelector &selector, juce::Label &label, const juce::String &name)
	{
		const auto refresh = [&selector, &label, name]
		{ label.setText(selector.caption(name), juce::dontSendNotification); };
		selector.onChange = refresh;
		selector.addMouseListener(this, true);
		addAndMakeVisible(selector);

		label.setFont(juce::FontOptions(10.0f, juce::Font::bold));
		label.setJustificationType(juce::Justification::centredLeft);
		label.addMouseListener(this, true);
		addAndMakeVisible(label);
		refresh();
	}

	juce::String cardTitle, modPrefix;
	juce::Colour cardColour;
	IconChoiceSelector waveSelector, targetSelector;
	LfoTab bodyTab, modTab;
	bool blocked[instrument::LFO_TARGET_COUNT]{};
	AnalogSwitch syncButton;
	juce::TextButton triplet{"T"};
	juce::Slider rateSlider, syncRateSlider, depthSlider;
	juce::Label waveLabel, targetLabel, rateLabel, depthLabel, syncLabel;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rateAttach, syncRateAttach, depthAttach;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttach, tripletAttach;
	std::function<void(const juce::String &, juce::Component *)> onRightClick;
	ModuleControlWatcher watcher;
	bool moduleEnabled = true;
};
