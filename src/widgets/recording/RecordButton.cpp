// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/RecordButton.h"

RecordButton::RecordButton() : RoundButton("Record the master") { show(false); }

void RecordButton::show(bool recording)
{
	setToggleState(recording, juce::dontSendNotification);
	setTitle(recording ? "Stop recording the master" : "Record the master");
	setTooltip(recording ? "Stop here. The take is already saved." : "Record what is heard, in stereo, without the metronome");
}
