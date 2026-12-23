// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::midiroute
{
	// The channel a module listens to; its choice 0 is every one of them.
	constexpr const char *CHANNEL_ID = "midi_channel";
	constexpr const char *SESSION_TAG = "MIDI_ROUTES";
	constexpr int CHANNELS = 16, EVERY_CHANNEL = 0;
	constexpr int MOST_DEVICES = 24; // controllers told apart; the next ones play every module that asks for none
}
