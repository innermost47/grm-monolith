// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <memory>
#include "models/PassiveMode.hpp"
#include "models/TarabPlan.hpp"

namespace instrument
{
	class TarabStrings
	{
	public:
		void configure(const TarabPlan &design, double sampleRate);
		void reset();
		bool enabled() const { return plan.count > 0; }
		void advance(double &force, double &weight);
		void move(double distance);
		double energy() const;
		double sample() const { return output; }

	private:
		static constexpr int CAPACITY = tarab::CAPACITY * MODES_PER_MODULE;
		std::unique_ptr<PassiveMode[]> modes = std::make_unique<PassiveMode[]>(CAPACITY);
		std::unique_ptr<double[]> pickups = std::make_unique<double[]>(CAPACITY);
		double output = 0.0;
		TarabPlan plan;
		double rate = 0.0, stiffness = 0.0;
		std::array<int, tarab::CAPACITY> counts{};
		bool moving = false;
	};
}
