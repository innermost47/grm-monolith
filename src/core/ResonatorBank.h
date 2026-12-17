// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "models/BodyModuleParams.hpp"
#include "models/ContactPoints.hpp"
#include "models/ContactResidual.hpp"
#include "models/DrivePoint.hpp"
#include "models/ModeBuffer.hpp"
#include "models/NoteMap.hpp"
#include "core/topologies/Topology.h"

namespace instrument
{
	// Bank of second-order modal resonators representing one vibrating body.
	class ResonatorBank
	{
	public:
		void reset();

		// noteF0: frequency of the played note (Hz). The body sounds it when keytracked, its own pitch otherwise.
		// A keytracked body takes the shape the note map gives for its note (none: the knobs as they are).
		void setup(const BodyModuleParams &params, double noteF0, double sampleRate, bool keepState = false,
				   const NoteMap *noteMap = nullptr);
		// exciterForce acts at the excitation point, couplingForce at the coupling (listening) point, and
		// contactForces (one per contact point, or none) at the contact points. All also drive the modes above
		// the bank (modal truncation residual).
		double tick(double exciterForce, double couplingForce, double dt, const double *contactForces = nullptr);

		int getModeCount() const { return count; }
		double lipResonance(bool overblow, double fallback) const;

		// Displacement of the coupling point (m), where sympathetic springs attach.
		double couplingDisplacement() const;
		// Volume the body sweeps (m^3), what pushes the air behind it (0 for bodies that do not push air as a piston).
		double volumeDisplacement() const;

		// The excitation point for the coming sample, felt by self-sustained exciters.
		DrivePoint drivePoint(double dt) const;

		// Contact points along the listening line, set up with the modes from the next setup on (snare wires).
		void enableContactPoints(bool enabled) { contactPointsEnabled = enabled; }
		// The exciter's force as a pressure over the whole surface instead of at the excitation point: the body is
		// driven by the air behind it (from the next setup on). The force is then the pressure times the area.
		void enablePressureDrive(bool enabled) { pressureDriven = enabled; }
		// The contact points for the coming sample, the coupling springs having pushed with couplingForce and
		// the drive point's force left to solve: what a contact (snare wires) needs to be solved implicitly
		// against the body. None unless enabled.
		ContactPoints contactPoints(double couplingForce, double dt) const;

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
		// The topology's modes sorted by frequency (stable, so every listening position keeps the same order),
		// split into doublets when detuned.
		// Returns the modal mass (kg).
		static double collectModes(const Topology &topology, const BodyModuleParams &params, double f0, ModeBuffer &sorted);
		void computeContactShapes(const Topology &topology, const BodyModuleParams &params, double f0, const int (&kept)[MODES_PER_MODULE]);
		void computeResidual(double sampleRate);
		void keepOutputContinuous(int previousCount, const double (&previousOmega)[MODES_PER_MODULE], double previousGain);
		double freeDisplacement(int k) const;

		int count = 0;
		double a1[MODES_PER_MODULE], a2[MODES_PER_MODULE], b[MODES_PER_MODULE];
		double q[MODES_PER_MODULE], q1[MODES_PER_MODULE];
		double at_e[MODES_PER_MODULE], at_p[MODES_PER_MODULE];
		double at_p_cur[MODES_PER_MODULE];
		double at_v[MODES_PER_MODULE] = {}; // mean of each mode over the surface
		bool contactPointsEnabled = false;
		bool pressureDriven = false;
		int contactCount = 0;
		double at_c[SNARE_CONTACT_POINTS][MODES_PER_MODULE] = {}; // mode shapes at the contact points
		ContactResidual contactResidual[SNARE_CONTACT_POINTS];
		double omega[MODES_PER_MODULE] = {}; // rad/s of each mode
		double residualAdmittance = 0.0;	  // m/(N.s): modes above the bank, at the drive point
		double contactResidualAdmittance = 0.0; // m/(N.s): the same at the contact points
		double residualPole = 0.0;			  // one-pole high-pass at the bank's top frequency
		double residualInput = 0.0, residualOutput = 0.0;
		double mass = 1.0;
		double surfaceArea = 0.0; // m^2, see Topology::surfaceArea
		double outputGain = 1.0;
		double lowestFrequency = 0.0;
		double lowestDamping = 1.0;
		double damperRadius = 1.0; // exp(-extra decay * dt)
	};
}
