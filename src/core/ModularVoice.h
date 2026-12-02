// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "core/LfoGenerator.h"
#include "core/ResonatorBank.h"
#include "core/SympatheticCoupling.h"
#include "core/exciters/StrikePulse.h"
#include "models/Model.hpp"
#include "models/StereoOutput.hpp"

namespace instrument
{
	// One polyphonic voice: the four coupled bodies, their exciters and their LFOs.
	// LFO modulation runs at control rate (every LFO_CONTROL_INTERVAL_SAMPLES samples).
	class ModularVoice
	{
	public:
		ModularVoice();

		void start(const Model &model, int note, double velocity, double sampleRate);
		void updateLiveParams(const Model &model, double sampleRate);
		void triggerModule(int moduleIdx, int exciterType, int noteNum, double velocity, const Model &model, double sampleRate);
		void release();
		StereoOutput tick(const Model &model);

		bool isActive() const { return active; }
		int getNote() const { return note; }
		double getAge() const { return age; }
		double getModuleOutputLeft(int moduleIdx) const { return modOutL[moduleIdx]; }
		double getModuleOutputRight(int moduleIdx) const { return modOutR[moduleIdx]; }

	private:
		void setTiming(double sampleRate);
		void strike(int moduleIdx, double force, double hardness, double velocity);
		double computeSustainedExcitation(int moduleIdx);
		void updateModulation(const Model &model);
		void applyLfoModulation(int moduleIdx, const Model &model, double lfoVal);
		void restoreBody(int moduleIdx, const Model &model);
		double tickBody(int moduleIdx, double exciterForce, double couplingForce);

		bool active = false;
		bool held = true;
		int note = -1;
		double age = 0.0;
		double sampleRate = 48000.0;
		double dt = 1.0 / 48000.0;
		double velocity = 1.0;
		int controlCountdown = 0;

		ResonatorBank bodies[NUM_MODULES];
		SympatheticCoupling sympathy;
		LfoGenerator lfos[NUM_MODULES];
		double moduleF0[NUM_MODULES] = {440.0, 440.0, 440.0, 440.0};
		StrikePulse strikes[NUM_MODULES];
		int activeExciterType[NUM_MODULES] = {0, 0, 0, 0};
		int bowActiveSamples[NUM_MODULES] = {0, 0, 0, 0};
		double bowForce[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};

		double lfoForce[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};
		double panOffset[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};
		bool bodyModulated[NUM_MODULES] = {false, false, false, false};

		double modOutL[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};
		double modOutR[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};
	};
}
