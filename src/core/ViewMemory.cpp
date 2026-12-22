// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ViewMemory.h"

namespace instrument
{
	namespace
	{
		constexpr const char *TAG = "VIEW";

		// The single list of what is kept, walked by both directions.
		template <class Number, class Flag>
		void visit(const ViewState &shape, Number number, Flag flag)
		{
			auto &s = const_cast<ViewState &>(shape);
			number("view", s.view, static_cast<int>(MainView::Count));
			number("module", s.module, NUM_MODULES);
			number("side", s.side, static_cast<int>(FocusSide::Count));
			for (int m = 0; m < NUM_MODULES; ++m)
				number(("gesture" + juce::String(m + 1)).toRawUTF8(), s.gesture[static_cast<size_t>(m)], LFOS_PER_MODULE);
			number("skin", s.look.skin, SkinCount);
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				number(("skin" + juce::String(m + 1)).toRawUTF8(), s.look.skins[static_cast<size_t>(m)], SkinCount + 1);
				number(("character" + juce::String(m + 1)).toRawUTF8(), s.look.characters[static_cast<size_t>(m)], CharacterCount);
			}
			flag("sequencer", s.sequencer);
			flag("keyboard", s.keyboard);
			flag("mixer", s.mixer);
			flag("player", s.player);
			flag("musicians", s.musicians);
		}
	}

	std::unique_ptr<juce::XmlElement> ViewMemory::toXml(const ViewState &state)
	{
		auto xml = std::make_unique<juce::XmlElement>(TAG);
		visit(state, [&](const char *name, std::atomic<int> &value, int) { xml->setAttribute(name, value.load()); },
			  [&](const char *name, std::atomic<bool> &value) { xml->setAttribute(name, value.load()); });
		return xml;
	}

	void ViewMemory::fromXml(const juce::XmlElement &xml, ViewState &state)
	{
		visit(state, [&](const char *name, std::atomic<int> &value, int end)
			  {
				  const int kept = xml.getIntAttribute(name, value.load());
				  if (kept >= 0 && kept < end)
					  value.store(kept);
			  },
			  [&](const char *name, std::atomic<bool> &value) { value.store(xml.getBoolAttribute(name, value.load())); });
	}
}
