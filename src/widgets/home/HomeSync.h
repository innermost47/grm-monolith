// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/home/HomeRows.h"
#include "core/projects/StandaloneSession.h"
#include "widgets/shell/FrameClock.h"

class HomeSync final : public HomeRows, private FrameClock::Listener
{
public:
	HomeSync(instrument::StandaloneSession &session, FrameClock &frames);
	~HomeSync() override;

private:
	void refresh();
	void frame(double) override;
	instrument::StandaloneSession &alone;
	instrument::MidiSync &sync;
	FrameClock &frames;
	AnalogSwitch *link = nullptr, *startStop = nullptr;
	juce::Label *status = nullptr;
	int shownPeers = -2, shownTempo = -1;
};
