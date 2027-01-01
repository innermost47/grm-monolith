// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/home/HomeDisplay.h"
#include "style/Skins.h"

namespace
{
	juce::String percent(float scale) { return juce::String(juce::roundToInt(100.0f * scale)) + " %"; }
}

HomeDisplay::HomeDisplay(const WindowSize &size, instrument::Preferences &preferences, bool &shown, std::function<void()> showLook) : window(size), kept(preferences), tips(shown), look(std::move(showLook)) { refresh(); }

void HomeDisplay::refresh()
{
	clear();
	menu("Size of the window", percent(window.scale()), [this](juce::PopupMenu &list)
	{
		for (const float scale : {0.5f, 0.6f, 0.75f, 0.9f, 1.0f, 1.1f, 1.25f, 1.5f, 1.75f, 2.0f, 2.5f, 3.0f})
			if (scale <= window.largest())
				list.addItem(percent(scale), true, std::abs(scale - window.scale()) < 0.005f, [this, scale]
				{
					window.setScale(scale);
					refresh();
				});
	});
	if (window.isFullScreen)
		toggle("Full screen", window.isFullScreen(), [this](bool) { window.toggleFullScreen(); }).setTooltip("F11");
	line("Look of this project", Skins::current().name);
	button("Change it", look);
	toggle("Ask before deleting", kept.asksForDetails(), [this](bool on) { kept.askForDetails(on); }).setTooltip("A note, a step or a point of a curve. Anything larger always asks.");
	toggle("Show tooltips", tips, [this](bool on)
	{
		tips = on;
		kept.showTips(on);
	}).setTooltip("The words beside what the mouse is on. Without them, what is grey still says why.");
	resized();
	repaint();
}
