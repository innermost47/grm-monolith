// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include <juce_audio_basics/juce_audio_basics.h>
#include "models/MidiPulse.hpp"
#include "models/TransportState.hpp"

namespace instrument
{
	// One continuous pulse count across blocks, scene tempo changes and pattern loops.
	class MidiClock
	{
	public:
		template <typename Send>
		void render(const TransportState &state, double rate, int start, int end, double time, Send send)
		{
			if (!state.playing || rate <= 0.0 || state.bpm <= 0.0)
			{
				if (running)
					send(MidiPulse{time, -1});
				running = false;
				return;
			}
			const double speed = state.bpm * MidiPulse::PER_QUARTER / (SECONDS_PER_MINUTE * rate);
			const double origin = state.ppq * MidiPulse::PER_QUARTER;
			if (!running)
				next = static_cast<std::int64_t>(std::ceil(origin + start * speed - ROUNDING));
			running = true;
			while (next < origin + end * speed - ROUNDING)
			{
				const double sample = (next - origin) / speed;
				send(MidiPulse{time + 1000.0 * sample / rate, next++});
			}
		}

		template <typename Send>
		static void deliver(MidiPulse pulse, bool transport, bool &started, const Send &send)
		{
			using Message = juce::MidiMessage;
			if (started && (!transport || pulse.tick < 0))
			{
				send(Message::midiStop());
				started = false;
			}
			if (pulse.tick < 0)
				return;
			if (transport && !started)
			{
				if (pulse.tick == 0)
					send(Message::midiStart());
				else
				{
					// A Song Position Pointer can address only whole sixteenths.
					if (pulse.tick % MidiPulse::PER_SIXTEENTH != 0)
						return;
					send(Message::songPositionPointer(static_cast<int>((pulse.tick / MidiPulse::PER_SIXTEENTH) & 0x3fff)));
					send(Message::midiContinue());
				}
				started = true;
			}
			send(Message::midiClock());
		}

	private:
		static constexpr double ROUNDING = 1e-8;
		std::int64_t next = 0;
		bool running = false;
	};
}
