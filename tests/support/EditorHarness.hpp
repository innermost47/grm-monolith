// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "JuceHeader.h"

// Defined by juce_events on Windows and Linux (the desktop targets of the editor tests).
namespace juce::detail
{
	bool dispatchNextMessageOnSystemQueue(bool returnIfNoPendingMessages);
}

namespace grmtest::editor
{
	template <typename T, typename Match>
	T *findVisible(juce::Component &parent, Match match)
	{
		for (auto *child : parent.getChildren())
		{
			if (!child->isVisible())
				continue;
			if (auto *item = dynamic_cast<T *>(child); item && match(*item))
				return item;
			if (auto *item = findVisible<T>(*child, match))
				return item;
		}
		return nullptr;
	}

	template <typename T>
	T *named(juce::Component &parent, const juce::String &name)
	{
		return findVisible<T>(parent, [&](const T &item) { return item.getName() == name; });
	}

	inline juce::TextButton *button(juce::Component &parent, const juce::String &caption)
	{
		return findVisible<juce::TextButton>(parent, [&](const auto &item) { return item.getButtonText() == caption; });
	}

	inline void set(juce::AudioProcessorValueTreeState &state, const juce::String &id, float value)
	{
		auto &p = *state.getParameter(id);
		p.setValueNotifyingHost(p.convertTo0to1(value));
	}

	// Delivers every pending message. Stopping the dispatch loop instead would post a quit that JUCE never
	// clears, and every later asynchronous update (attachments, watchers) would be dropped.
	inline void flushChanges()
	{
		while (juce::detail::dispatchNextMessageOnSystemQueue(true))
		{
		}
	}

	// A button that shows at the next screen refresh: waits for it, for a second at most.
	inline juce::TextButton *awaitButton(juce::Component &parent, const juce::String &caption)
	{
		for (int i = 0; i < 100; ++i)
		{
			flushChanges();
			if (auto *found = button(parent, caption))
				return found;
			juce::Thread::sleep(10);
		}
		return nullptr;
	}

	inline bool preview(juce::Component &component, const juce::String &fileName)
	{
		const auto image = component.createComponentSnapshot(component.getLocalBounds());
		juce::MemoryOutputStream png;
		const auto file = juce::File::getCurrentWorkingDirectory().getChildFile(fileName);
		return juce::PNGImageFormat().writeImageToStream(image, png) && file.replaceWithData(png.getData(), png.getDataSize());
	}
}
