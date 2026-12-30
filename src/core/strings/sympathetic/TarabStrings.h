// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/exciters/PluckExciter.h"
#include <memory>
#include "core/bodies/PassiveModes.h"
#include "models/light/SoundLight.hpp"
#include "models/strings/SoundPath.hpp"
#include "models/strings/TarabPlan.hpp"

namespace instrument
{
	class TarabStrings
	{
	public:
		void configure(const TarabPlan &design, double sampleRate);
		// Whether one of its wires that rings gives way to another: a hand stills it first (`still`, sample by sample), then configure().
		bool replaces(const TarabPlan &design) const;
		void still(const TarabPlan &design, double left);
		void reset();
		void pluck(int key, double velocity);
		bool enabled() const { return plan.count > 0; }
		void advance(double &force, double &weight);
		void move(double distance);
		double energy() const;
		double sample() const { return output; }
		void shine(ModuleLight &light, const SoundPath &path) const;

	private:
		void string(int row, bool rings); // as long and as tight as its peg leaves it
		void turnPegs();
		void touch(int row, double velocity);
		void startSweep(int direction, double velocity);
		void advanceSweep();
		void seekWire();
		int nextRow = -1, step = 1, firstRow = 0, elapsed = 0;
		double gapSamples = 0.0, sweepVelocity = 0.0;
		static constexpr int CAPACITY = tarab::CAPACITY * MODES_PER_MODULE;
		PassiveModes modes{CAPACITY};
		std::unique_ptr<double[]> pickups = std::make_unique<double[]>(CAPACITY);
		std::unique_ptr<double[]> drives = std::make_unique<double[]>(CAPACITY);
		std::array<PluckExciter, tarab::CAPACITY> nails;
		double output = 0.0;
		TarabPlan plan;
		double rate = 0.0;
		std::array<double, tarab::CAPACITY> pegs{}, weights{}; // the pitch each one has now, against its own; how much it holds the bridge
		std::array<int, tarab::CAPACITY> counts{};
		int untilTurn = 0; // samples
		bool turning = false;
		bool moving = false;
	};
}
