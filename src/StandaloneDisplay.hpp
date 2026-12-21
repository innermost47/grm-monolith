// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace standaloneDisplay
{
	inline constexpr auto windowStateKey = "displayWindowState";
	inline constexpr auto fullScreenKey = "displayFullScreen";

	inline void fitWorkArea(juce::DocumentWindow &window)
	{
#if JUCE_WINDOWS
		const auto bounds = window.getBounds();
		const auto *display = juce::Desktop::getInstance().getDisplays().getDisplayForRect(bounds);
		if (!display || window.isMinimised())
			return;

		const auto area = display->userArea;
		if (!window.isFullScreen())
			window.setBounds(bounds.constrainedWithin(area));
		else if (bounds != area)
		{
			// A custom title bar can make Windows maximise over the taskbar.
			// Component::setBounds would also clear the peer's maximised state.
			if (auto *peer = window.getPeer())
				peer->setBounds((area.toFloat() * window.getDesktopScaleFactor()).toNearestInt(), true);
		}
#else
		juce::ignoreUnused(window);
#endif
	}

	inline void toggle(juce::DocumentWindow &window)
	{
		auto &properties = window.getProperties();
		if (!window.isFullScreen())
		{
			// Snapshot before the native peer processes any maximisation resize events.
			properties.set(windowStateKey, window.getWindowStateAsString());
			window.setFullScreen(true);
		}
		else
		{
			window.setFullScreen(false);
#if JUCE_WINDOWS
			if (properties.contains(windowStateKey))
				window.restoreWindowStateFromString(properties[windowStateKey].toString());
#endif
			properties.remove(windowStateKey);
		}
		fitWorkArea(window);
	}

	inline juce::String normalState(const juce::String &state)
	{
		return state.startsWith("fs ") ? state.substring(3) : state;
	}

	inline void save(juce::DocumentWindow &window, juce::PropertySet &settings)
	{
		const auto &properties = window.getProperties();
		const bool full = window.isFullScreen();
		const auto state = full && properties.contains(windowStateKey)
			? properties[windowStateKey].toString() : window.getWindowStateAsString();
		settings.setValue(windowStateKey, normalState(state));
		settings.setValue(fullScreenKey, full);
	}

	inline void restore(juce::DocumentWindow &window, const juce::PropertySet &settings)
	{
		const auto state = settings.getValue(windowStateKey);
#if JUCE_WINDOWS
		const auto initial = window.getBounds();
#endif
		if (state.isNotEmpty())
			window.restoreWindowStateFromString(normalState(state));
		fitWorkArea(window);
#if JUCE_WINDOWS
		// Older builds sometimes persisted the maximised work area as normal bounds.
		if (!settings.containsKey(fullScreenKey))
			if (const auto *display = juce::Desktop::getInstance().getDisplays().getDisplayForRect(window.getBounds()))
				if (window.getBounds() == display->userArea)
					window.setBounds(initial.withCentre(display->userArea.getCentre()).constrainedWithin(display->userArea));
#endif
		if (settings.getBoolValue(fullScreenKey, state.startsWith("fs ")) && !window.isFullScreen())
			toggle(window);
	}
}
