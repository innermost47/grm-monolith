// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/Theme.hpp"
#include "PluginProcessor.h"
#include "widgets/LfoBank.hpp"
#include <cstdio>

namespace
{
	bool layoutFits(LfoBank &bank, int width, int height)
	{
		bank.setSize(width, height);
		for (auto *page : bank.getChildren())
		{
			auto *card = dynamic_cast<LfoComponent *>(page);
			if (!card)
				continue;
			auto *targets = card->findChildWithID("destinations");
			if (!targets)
				return false;
			int waveBottom = 0, centre = 0, knobs = 0, tabs = 0;
			for (auto *child : card->getChildren())
			{
				if (!card->getLocalBounds().contains(child->getBounds()))
					return false;
				if (dynamic_cast<IconChoiceSelector *>(child) && child != targets)
					waveBottom = child->getBottom();
				if (dynamic_cast<AnalogSwitch *>(child))
					centre = child->getBounds().getCentreY();
			}
			for (auto *child : card->getChildren())
			{
				if (dynamic_cast<LfoTab *>(child))
				{
					++tabs;
					if (child->getY() - waveBottom < 4 || targets->getY() - child->getBottom() < 4)
						return false;
				}
				if (dynamic_cast<juce::Slider *>(child))
				{
					++knobs;
					if (child->getHeight() != ui::PANEL_KNOB_HEIGHT || child->getBounds().getCentreY() != centre)
						return false;
				}
			}
			if (waveBottom == 0 || tabs != 2 || knobs != 3)
				return false;
		}
		return true;
	}

	bool eightTabs()
	{
		const auto folder = juce::File::createTempFile("grm-tabs");
		const instrument::PresetLibrary library(folder, instrument::PresetLibrary::Removal::Permanently);
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
		auto &state = processor->getAPVTS();
		auto legacy = state.copyState().createXml();
		auto *missing = legacy->getChildByAttribute("id", "m1_4_lfo_depth");
		if (!missing)
			return false;
		legacy->removeChildElement(missing, true);
		LfoBank bank(state, 0, "LFO ALPHA", juce::Colours::gold, {});
		bool ok = layoutFits(bank, 195, 142) && layoutFits(bank, 310, 164) && layoutFits(bank, 515, 299);
		std::printf("[%s] shared knob height, sync alignment and tab spacing at three sizes\n", ok ? "PASS" : "FAIL");
		int count = 0;
		for (auto *child : bank.getChildren())
			if (auto *tab = dynamic_cast<juce::TextButton *>(child))
			{
				tab->onClick();
				const auto slot = tab->getButtonText().getIntValue() - 1;
				const auto prefix = instrument::ParameterRegistry::lfoPrefix("m1_", slot);
				state.getParameter(prefix + "lfo_depth")->setValueNotifyingHost(0.125f * (slot + 1));
				int visible = 0;
				for (auto *page : bank.getChildren())
					if (auto *card = dynamic_cast<LfoComponent *>(page); card && card->isVisible())
					{
						++visible;
						ok &= card->settings().depth == 0.125 * (slot + 1);
					}
				ok &= visible == 1 && tab->getToggleState();
				++count;
			}
		using namespace instrument;
		std::vector<IconChoiceSelector *> targets;
		for (auto *child : bank.getChildren())
			if (auto *card = dynamic_cast<LfoComponent *>(child))
				targets.push_back(dynamic_cast<IconChoiceSelector *>(card->findChildWithID("destinations")));
		if (targets.size() != LFOS_PER_MODULE || std::find(targets.begin(), targets.end(), nullptr) != targets.end())
			return false;
		const auto route = [&](int slot, int target)
		{
			auto *param = state.getParameter(ParameterRegistry::lfoPrefix("m1_", slot) + "lfo_target");
			param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(target)));
		};
		route(1, LfoPan);
		route(2, LfoDepthBase + 1);
		route(3, LfoRateBase + 2);
		ok &= !targets[7]->getChoices()[LfoPan].active && !targets[7]->getChoices()[LfoDepthBase + 1].active
			&& !targets[1]->getChoices()[LfoDepthBase + 3].active && !targets[7]->getChoices()[LfoRateBase + 7].active;
		route(1, LfoNone);
		ok &= targets[7]->getChoices()[LfoPan].active;
		juce::MemoryBlock snapshot;
		processor->getStateInformation(snapshot);
		ok &= library.write("Legacy", *legacy) && processor->getPresetManager().loadUser("Legacy");
		auto *fourth = state.getParameter("m1_4_lfo_depth");
		ok &= fourth->getValue() == 0.0f;
		processor->setStateInformation(snapshot.getData(), static_cast<int>(snapshot.getSize()));
		ok &= fourth->getValue() == 0.5f && state.getParameter("m1_lfo_depth")->getValue() == 0.125f
			&& state.getParameter("m1_8_lfo_depth")->getValue() == 1.0f;
		library.remove("Legacy");
		return folder.deleteFile() && ok && count == instrument::LFOS_PER_MODULE;
	}

	bool modulationCycle(juce::Slider &knob, juce::Component &control)
	{
		using Theme = grm::CustomLookAndFeel;
		Theme::setModulation(knob, 0.25f);
		if (Theme::modulation(knob) != 0.25f)
			return false;

		control.setEnabled(false);
		if (Theme::modulation(knob))
			return false; // A paint can precede the next animation frame.
		for (float amount : {0.5f, 0.0f, -0.5f})
		{
			Theme::setModulation(knob, amount);
			if (Theme::modulation(knob))
				return false;
		}

		control.setEnabled(true);
		if (Theme::modulation(knob))
			return false; // No stale position before the first fresh frame.
		Theme::setModulation(knob, 0.0f);
		if (Theme::modulation(knob) != 0.0f)
			return false;
		Theme::setModulation(knob, -0.25f);
		if (Theme::modulation(knob) != -0.25f)
			return false;
		Theme::setModulation(knob, std::nullopt);
		return !Theme::modulation(knob);
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::Component panel;
	juce::Slider knob(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
	panel.addAndMakeVisible(knob);
	const bool direct = modulationCycle(knob, knob);
	const bool inherited = modulationCycle(knob, panel);
	std::printf("[%s] disable and restore the knob\n", direct ? "PASS" : "FAIL");
	std::printf("[%s] disable and restore the parent panel\n", inherited ? "PASS" : "FAIL");
	const bool tabs = eightTabs();
	std::printf("[%s] eight tabs, legacy preset and session restore\n", tabs ? "PASS" : "FAIL");
	return direct && inherited && tabs ? 0 : 1;
}
