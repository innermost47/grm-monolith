// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/exciters/PluckExciter.h"
#include <memory>
#include "models/PassiveMode.hpp"
#include "models/SoundLight.hpp"
#include "models/SoundPath.hpp"
#include "models/TarabPlan.hpp"

namespace instrument
{
	class TarabStrings
	{
	public:
		void configure(const TarabPlan &design, double sampleRate);
		void reset();
		void pluck(int key, double velocity);
		bool enabled() const { return plan.count > 0; }
		void advance(double &force, double &weight);
		void move(double distance);
		double energy() const;
		double sample() const { return output; }
		void shine(ModuleLight &light, const SoundPath &path) const;

	private:
		void touch(int row, double velocity);
		void startSweep(int direction, double velocity);
		void advanceSweep();
		void seekWire();
		int nextRow = -1, step = 1, firstRow = 0, elapsed = 0;
		double gapSamples = 0.0, sweepVelocity = 0.0;
		static constexpr int CAPACITY = tarab::CAPACITY * MODES_PER_MODULE;
		std::unique_ptr<PassiveMode[]> modes = std::make_unique<PassiveMode[]>(CAPACITY);
		std::unique_ptr<double[]> pickups = std::make_unique<double[]>(CAPACITY);
		std::unique_ptr<double[]> drives = std::make_unique<double[]>(CAPACITY);
		std::array<PluckExciter, tarab::CAPACITY> nails;
		double output = 0.0;
		TarabPlan plan;
		double rate = 0.0, stiffness = 0.0;
		std::array<int, tarab::CAPACITY> counts{};
		bool moving = false;
	};
}
