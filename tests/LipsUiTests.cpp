// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "support/EditorHarness.hpp"
#include "widgets/ParamPanel.hpp"
#include "core/MouthConstants.hpp"
#include "models/ExciterType.hpp"
#include "models/ModuleGeom.hpp"
#include <cstdio>

// Both pages of the Alpha panel side by side, as the real editor draws them on a membrane.
static bool writePreview(GrmMonolithAudioProcessor &processor)
{
	GrmMonolithPluginEditor editor(processor);
	auto *page = grmtest::editor::button(editor, "Mouth");
	auto *panel = page != nullptr ? page->getParentComponent() : nullptr;
	if (panel == nullptr)
		return false;
	const auto lips = panel->createComponentSnapshot(panel->getLocalBounds(), true, 2.0f);
	page->onClick();
	const auto mouth = panel->createComponentSnapshot(panel->getLocalBounds(), true, 2.0f);
	juce::Image both(juce::Image::RGB, lips.getWidth() * 2, lips.getHeight(), true);
	{
		juce::Graphics g(both);
		g.drawImageAt(lips, 0, 0);
		g.drawImageAt(mouth, lips.getWidth(), 0);
	}
	juce::MemoryOutputStream png;
	const auto file = juce::File::getCurrentWorkingDirectory().getChildFile("lips-preview.png");
	return juce::PNGImageFormat().writeImageToStream(both, png) && file.replaceWithData(png.getData(), png.getDataSize());
}

int main(int argc, char **argv)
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
	if (argc == 2 && juce::String(argv[1]) == "--preview")
	{
		set("m1_geom", instrument::GEOM_MEMBRANE);
		return writePreview(*processor) ? 0 : 1;
	}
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
		ok &= count == 5;
		for (int width : {195, 247, 310})
		{
			panel.setSize(width, panel.contentHeight());
			int switchBottom = 0;
			for (auto &item : panel.getControls())
				if (item->paramId == "m1_lip_toot" || item->paramId == "m1_lip_nose" || item->paramId == "m1_lip_shut")
					switchBottom = juce::jmax(switchBottom, item->control->getBottom());
			ok &= switchBottom > 0;
			std::vector<juce::Rectangle<int>> row;
			for (auto &item : panel.getControls())
				if (item->paramId.startsWith("m1_lip_") && dynamic_cast<juce::Slider *>(item->control.get()))
				{
					// The editor restores displayName() after MIDI Learn and during idle refresh.
					const auto name = item->displayName();
					ok &= item->label->getText() == name && item->label->getY() >= switchBottom + 7;
					if (item->paramId == "m1_lip_interval") ok &= name == "Pitch";
					const auto box = item->control->getBounds();
					ok &= box.getWidth() >= 32 && panel.getLocalBounds().contains(box);
					for (const auto other : row)
						ok &= other.getY() == box.getY() && !other.intersects(box);
					row.push_back(box);
				}
			ok &= row.size() == 2;
		}
		// The mouth has a page of its own, and the snares of a membrane theirs: the button names the next one.
		juce::TextButton *page = nullptr;
		for (auto *child : panel.getChildren())
			if (auto *button = dynamic_cast<juce::TextButton *>(child); button && button->getButtonText() == "Mouth")
				page = button;
		ok &= page != nullptr && page->isVisible();
		if (page == nullptr)
			break;
		ok &= page->getBottom() < panel.getHeight() / 4 && page->getWidth() < panel.getWidth() / 2;
		const auto shown = [&panel](const char *prefix)
		{
			int visible = 0;
			for (auto &item : panel.getControls())
				visible += item->paramId.startsWith(prefix) && item->control->isVisible();
			return visible;
		};
		page->onClick();
		ok &= shown("m1_mouth_") == instrument::mouth::COUNT && shown("m1_lip_") == 0;
		if (instrument::drivesSnareUnit(body))
		{
			ok &= page->getButtonText() == "Snares";
			page->onClick();
			ok &= shown("m1_snare") > 0 && shown("m1_mouth_") == 0;
		}
		ok &= page->getButtonText() == "Lips";
		page->onClick();
		ok &= page->getButtonText() == "Mouth" && shown("m1_lip_") == 5;
	}
	std::printf("[%s] Lips controls and membrane page\n", ok ? "PASS" : "FAIL");
	return ok ? 0 : 1;
}
