// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/strings/StringSetConstants.hpp"
#include "models/bodies/BodyKind.hpp"
#include "models/drums/DrumId.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "support/stage/EditorHarness.hpp"
#include "widgets/pages/ModulePages.h"
#include <cstdio>
#include <map>
#include <memory>
#include <set>

using namespace grmtest::editor;
using namespace instrument;

// Whatever height is left to a page of Focus, nothing on it covers anything else or is cut, and all of it can still be reached.
namespace
{
	constexpr int WIDTHS[] = {556, 900};							// px, the narrowest is that of a window
	constexpr int HEIGHTS[] = {198, 230, 270, 330, 400, 480, 600, 760}; // px, from the least the desk leaves to a page
	constexpr int CAPTION = 18;										// px over a list, for its name
	constexpr int LOWEST_KNOB = 44;

	struct Instrument
	{
		const char *name;
		std::vector<std::pair<const char *, float>> values;
	};
	const std::vector<Instrument> INSTRUMENTS{
		{"sitar", {{"geom", GEOM_STRING}, {"exciter", ExciterPluck}, {"keytrack", 1.0f}, {"string_set", Sitar}, {"tarab_enabled", 1.0f}, {"chikari_enabled", 1.0f}, {"voicing", 2.0f}, {"body_kind", BodySitar}}},
		{"tanpura", {{"string_set", Tanpura}, {"body_kind", BodyTanpura}}},
		{"piano", {{"exciter", ExciterStrike}, {"string_set", 0.0f}, {"body_kind", BodyNone}}},
		{"drum", {{"geom", GEOM_MEMBRANE}, {"drum", DrumDarbouka}}},
		{"drum by its strokes", {{"keytrack", 0.0f}}},
		{"snare", {{"keytrack", 1.0f}, {"drum", 0.0f}, {"snares", 0.5f}}},
		{"horn", {{"geom", GEOM_CONE}, {"exciter", ExciterLips}}},
		{"singer", {{"geom", GEOM_VOCAL_TRACT}, {"exciter", ExciterVoice}, {"voice_style", 2.0f}}},
	};

	struct Placed
	{
		juce::String name;
		juce::Rectangle<int> area;
	};

	std::vector<Placed> placed(const juce::Component &page)
	{
		std::vector<Placed> found;
		for (const auto *child : page.getChildren())
			if (child->isVisible() && !child->getBounds().isEmpty())
			{
				const auto *control = dynamic_cast<const ParamControl *>(child);
				found.push_back({control != nullptr ? control->getParameterId() : child->getName(), child->getBounds()});
			}
		return found;
	}

	bool laidWell(const ModulePage &page, const juce::String &where)
	{
		const auto parts = placed(page);
		const auto complain = [&where](const juce::String &what)
		{
			std::printf("  [FAIL] %s: %s\n", where.toRawUTF8(), what.toRawUTF8());
			return false;
		};
		bool well = true;
		for (std::size_t i = 0; i < parts.size(); ++i)
		{
			const auto &one = parts[i];
			if (!page.getLocalBounds().contains(one.area))
				well = complain(one.name + " is cut: " + one.area.toString());
			for (std::size_t j = i + 1; j < parts.size(); ++j)
				if (one.area.intersects(parts[j].area))
					well = complain(one.name + " and " + parts[j].name + " cover each other");
		}
		for (const auto *child : page.getChildren())
			if (const auto *knob = dynamic_cast<const ParamKnob *>(child); knob != nullptr && knob->isVisible() && knob->getHeight() < LOWEST_KNOB)
				well = complain(knob->getParameterId() + " is " + juce::String(knob->getHeight()) + " px high");
		return well;
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-pages");
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &state = processor->getAPVTS();
	GrmMonolithPluginEditor editor(*processor);
	processor->viewState().sequencer.store(false); // room for whole pages
	bool passed = true;
	for (const auto &instrument : INSTRUMENTS)
	{
		for (const auto &[id, value] : instrument.values)
			set(state, (juce::String("m1_") + id).toRawUTF8(), value);
		flushChanges();
		showView(*processor, editor, MainView::Focus);
		frames(editor);
		for (int topic = 0; named<Segments>(editor, "Pages") != nullptr && topic < named<Segments>(editor, "Pages")->size(); ++topic)
		{
			auto &tab = named<Segments>(editor, "Pages")->button(topic);
			const auto title = tab.getButtonText();
			tab.onClick();
			frames(editor);
			auto *page = named<ModulePage>(editor, "m1_page");
			if (page == nullptr)
				return missing(__LINE__);
			const auto whole = page->getBounds();
			const auto seen = [&page]
			{
				std::set<juce::String> names;
				for (const auto &one : placed(*page))
					names.insert(one.name);
				return names;
			};
			const auto all = seen();
			for (const int width : WIDTHS)
				for (const int height : HEIGHTS)
				{
					const auto where = juce::String(instrument.name) + ", " + title + ", " + juce::String(width) + " x " + juce::String(height);
					page->setSize(width, height);
					passed &= laidWell(*page, where);
					auto reached = seen();
					if (auto *parts = named<Segments>(*page, "Parts"))
						for (int part = 0; part < parts->size(); ++part)
						{
							if (height >= 760)
								return missing(__LINE__); // there is room for all of it
							parts->button(part).onClick();
							passed &= laidWell(*page, where + ", part " + parts->button(part).getButtonText());
							const auto more = seen();
							reached.insert(more.begin(), more.end());
						}
					for (const auto &name : all)
						if (name.isNotEmpty() && reached.count(name) == 0)
						{
							std::printf("  [FAIL] %s: no way to %s\n", where.toRawUTF8(), name.toRawUTF8());
							passed = false;
						}
				}
			page->setBounds(whole);
			if (seen() != all)
				return missing(__LINE__); // given its room back, it shows everything again
		}
	}
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	folder.deleteRecursively();
	return passed ? 0 : 1;
}
