// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "models/BodyModuleParams.hpp"
#include "models/DrivePoint.hpp"
#include "models/ModeBuffer.hpp"

namespace instrument
{
	// Bank of second-order modal resonators representing one vibrating body.
	class ResonatorBank
	{
	public:
		void reset();

		// noteF0: frequency of the played note (Hz). The body sounds it when keytracked, its own pitch otherwise.
		void setup(const BodyModuleParams &params, double noteF0, double sampleRate, bool keepState = false);
		// exciterForce acts at the excitation point; couplingForce at the coupling (listening) point.
		double tick(double exciterForce, double couplingForce, double dt);

		int getModeCount() const { return count; }

		// Displacement of the coupling point (m), where sympathetic springs attach.
		double couplingDisplacement() const;

		// The excitation point for the coming sample, felt by self-sustained exciters.
		DrivePoint drivePoint(double dt) const;

		// Extra decay (1/s) on every mode, e.g. a damper touching the body when the note is released.
		void setExtraDamping(double decayPerSecond, double dt);

		double getMass() const { return mass; }
		double getOutputGain() const { return outputGain; }
		// Decay rate (1/s) of the lowest mode.
		double getLowestDamping() const { return lowestDamping; }
		// Squared shape of the lowest mode at the excitation point.
		double getLowestDriveCoupling() const { return count > 0 ? at_e[0] * at_e[0] : 0.0; }

		// Stiffness M (2 pi f1)^2 of the lowest mode (N/m), 0 when silent.
		double fundamentalStiffness() const;

	private:
		static void addDoublets(const ModeBuffer &in, double cents, ModeBuffer &out);
		void computeResidual(double sampleRate);
		void keepOutputContinuous(int previousCount, const double (&previousOmega)[MODES_PER_MODULE], double previousGain);
		double freeDisplacement(int k) const;

		int count = 0;
		double a1[MODES_PER_MODULE], a2[MODES_PER_MODULE], b[MODES_PER_MODULE];
		double q[MODES_PER_MODULE], q1[MODES_PER_MODULE];
		double at_e[MODES_PER_MODULE], at_p[MODES_PER_MODULE];
		double at_p_cur[MODES_PER_MODULE];
		double omega[MODES_PER_MODULE] = {}; // rad/s of each mode
		double residualAdmittance = 0.0;	  // m/(N.s): modes above the bank, at the drive point
		double residualPole = 0.0;			  // one-pole high-pass at the bank's top frequency
		double residualInput = 0.0, residualOutput = 0.0;
		double mass = 1.0;
		double outputGain = 1.0;
		double lowestFrequency = 0.0;
		double lowestDamping = 1.0;
		double damperRadius = 1.0; // exp(-extra decay * dt)
	};
}
