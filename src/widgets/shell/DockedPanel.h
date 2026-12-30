// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <JuceHeader.h>
#include "widgets/shell/DockGrip.h"

// What is docked under a view: as tall as usual, or as its upper edge was pulled. The heights are in px.
class DockedPanel : public juce::Component
{
public:
	DockedPanel(const juce::String &name, const std::atomic<bool> &isDocked) : docked(isDocked)
	{
		setName(name);
		edge.setName(name + " edge");
	}

	bool isDocked() const { return docked.load(); }
	DockGrip &getEdge() { return edge; }

	virtual int leastHeight() const = 0;
	virtual int usualHeight(int shared, int panels) const = 0; // of what it shares with the view, when so many are docked
	virtual std::atomic<int> &chosenHeight() const = 0;		   // kept with the session, 0 for the usual one

private:
	const std::atomic<bool> &docked;
	DockGrip edge;
};
