// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "core/LfoGenerator.h"
#include "core/ResonatorBank.h"
#include "models/Model.hpp"
#include "models/StereoOutput.hpp"

namespace instrument
{
	// One polyphonic voice: the four coupled bodies, their exciters and their LFOs.
	class ModularVoice
	{
	public:
		void start(const Model &model, int note, double velocity, double sampleRate);
		void updateLiveParams(const Model &model, double sampleRate);
		void triggerModule(int moduleIdx, int exciterType, int noteNum, double velocity, const Model &model, double sampleRate);
		void release();
		StereoOutput tick(const Model &model);

		bool isActive() const { return active; }
		int getNote() const { return note; }
		double getAge() const { return age; }
		double getModuleOutput(int moduleIdx) const { return modOut[moduleIdx]; }

	private:
		double computeSustainedExcitation(int moduleIdx);
		void applyLfoModulation(int moduleIdx, const Model &model, double lfoVal, double moduleForces[]);
		double tickBody(int moduleIdx, double force);

		bool active = false;
		bool held = true;
		int note = -1;
		double age = 0.0;
		double dt = 1.0 / 48000.0;
		double velocity = 1.0;

		ResonatorBank bodies[NUM_MODULES];
		LfoGenerator lfos[NUM_MODULES];
		double moduleF0[NUM_MODULES] = {440.0, 440.0, 440.0, 440.0};
		double strikeForces[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};
		int activeExciterType[NUM_MODULES] = {0, 0, 0, 0};
		int bowActiveSamples[NUM_MODULES] = {0, 0, 0, 0};
		double bowForce[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};
		double modOut[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};
	};
}
