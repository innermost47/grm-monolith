// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/mix/OutputBuses.hpp"
#include "models/sequencer/TransportState.hpp"

namespace instrument
{
	// The click of the standalone application: two small rosewood bars that the GRM solves and strikes once, the shorter one
	// on the first beat of the bar. Added after the master, so that nothing of it reaches a sound.
	class Metronome
	{
	public:
		void prepare(double sampleRate); // solves and renders the clicks; not on the audio thread
		// `transport` is the place of the first sample. A click already started goes on when the song stops.
		void render(const OutputBuses &buses, const TransportState &transport, int samples, bool on);

		static constexpr float LEVEL = 0.25f; // peak

	private:
		static std::vector<float> strike(int note, double sampleRate);
		double rate = 0.0;
		std::vector<float> first, other;
		const std::vector<float> *sounding = nullptr;
		std::size_t position = 0;
	};
}
