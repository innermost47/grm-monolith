// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <memory>
#include "models/sequencer/TransportState.hpp"

namespace instrument
{
	// Implemented only in the standalone executable. The shared processor has no SDK dependency.
	class LinkClock
	{
	public:
		static std::unique_ptr<LinkClock> create();
		virtual ~LinkClock() = default;
		virtual void enable(bool on, double bpm, bool playing) = 0;
		virtual bool enabled() const = 0;
		virtual int peers() const = 0;
		virtual void syncTransport(bool on) = 0;
		virtual bool syncTransport() const = 0;
		virtual double tempo() const = 0;
		virtual void setTempo(double bpm) = 0;

		// The driver is queried on the message thread. Only advance and reset run on the audio thread.
		std::atomic<int> latencySamples{0};
		std::atomic<bool> waiting{false};
		virtual void reset() = 0;
		virtual void advance(TransportState &block, std::atomic<bool> &request, double rate, int samples) = 0;
	};
}
