// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "widgets/ParamPanel.hpp"
#include "models/ExciterType.hpp"
#include "models/ModuleGeom.hpp"
#include <cstdio>

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-lips");
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &state = processor->getAPVTS();
	const auto set = [&](const char *id, int choice)
	{
		auto &p = *state.getParameter(id);
		p.setValueNotifyingHost(p.convertTo0to1(static_cast<float>(choice)));
	};
	set("m1_exciter", instrument::ExciterLips);
	bool ok = true;
	for (auto body : {instrument::GEOM_CLOSED_TUBE, instrument::GEOM_MEMBRANE})
	{
		set("m1_geom", body);
		ParamPanel panel(state, "m1_", "Alpha", juce::Colours::gold, ParamPanel::moduleSections("m1_"));
		panel.setSize(195, panel.contentHeight());
		int count = 0;
		for (auto &item : panel.getControls())
			if (item->paramId.startsWith("m1_lip_"))
			{
				++count;
				ok &= item->control->isVisible() && item->control->isEnabled()
					&& panel.getLocalBounds().contains(item->control->getBounds()) && item->label->getWidth() >= 32;
			}
		ok &= count == 6;
		for (int width : {195, 247, 310})
		{
			panel.setSize(width, panel.contentHeight());
			int switchBottom = 0;
			for (auto &item : panel.getControls())
				if (item->paramId == "m1_lip_toot" || item->paramId == "m1_lip_nose")
					switchBottom = juce::jmax(switchBottom, item->control->getBottom());
			ok &= switchBottom > 0;
			std::vector<juce::Rectangle<int>> row;
			for (auto &item : panel.getControls())
				if (item->paramId == "m1_hardness" || (item->paramId.startsWith("m1_lip_") && dynamic_cast<juce::Slider *>(item->control.get())))
				{
					// The editor restores displayName() after MIDI Learn and during idle refresh.
					const auto name = item->displayName();
					ok &= item->label->getText() == name && item->label->getY() >= switchBottom + 7;
					if (item->paramId == "m1_hardness") ok &= name == "Tension";
					if (item->paramId == "m1_lip_amount") ok &= name == "Amount";
					if (item->paramId == "m1_lip_interval") ok &= name == "Pitch";
					const auto box = item->control->getBounds();
					ok &= box.getWidth() >= 32 && panel.getLocalBounds().contains(box);
					for (const auto other : row)
						ok &= other.getY() == box.getY() && !other.intersects(box);
					row.push_back(box);
				}
			ok &= row.size() == 5;
		}
		bool foundPage = false;
		for (auto *child : panel.getChildren())
			if (auto *page = dynamic_cast<juce::TextButton *>(child); page && page->getButtonText().contains("Snares"))
			{
				foundPage = true;
				ok &= page->isVisible() == instrument::drivesSnareUnit(body);
				if (page->isVisible())
				{
					page->onClick();
					for (auto &item : panel.getControls())
						if (item->paramId.startsWith("m1_lip_"))
							ok &= !item->control->isVisible();
				}
			}
		ok &= foundPage;
	}
	std::printf("[%s] Lips controls and membrane page\n", ok ? "PASS" : "FAIL");
	return ok ? 0 : 1;
}
