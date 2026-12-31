// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <utility>
#include "core/bodies/ModeTail.h"
#include "core/engine/CoreConstants.hpp"
#include "core/strings/JawariContact.h"
#include "models/bodies/BodyModuleParams.hpp"
#include "models/bodies/ContactPoints.hpp"
#include "models/bodies/ContactResidual.hpp"
#include "models/bodies/DrivePoint.hpp"
#include "models/engine/ModeBuffer.hpp"
#include "models/bodies/NoteMap.hpp"
#include "models/light/SoundLight.hpp"
#include "models/strings/SoundPath.hpp"
#include "core/bodies/topologies/Topology.h"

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
				   const NoteMap *noteMap = nullptr, bool solvedOpenWire = false);
		// exciterForce acts at the excitation point, couplingForce at the coupling (listening) point, and
		// contactForces (one per contact point, or none) at the contact points. All also drive the modes above
		// the bank (modal truncation residual).
		double tick(double exciterForce, double couplingForce, double dt, const double *contactForces = nullptr);

		// A force that leaves by the body's second way out over the coming sample (RawMode::at_s).
		void drawAside(double force) { aside = force; }

		// Orthogonal transverse port of a round piano wire. Call once per sample
		// when driving this plane. A vertical strike alone leaves it at rest.
		double tickHorizontal(double force, double dt);
		int getCourseSize() const { return courseSize; }
		int getModeCount() const { return count; }
		int getSteps() const { return steps; } // within a sample
		double lipResonance(bool overblow, double fallback) const;

		// Displacement of the coupling point (m), where sympathetic springs attach.
		double couplingDisplacement() const;

		// Mechanical interface at the string termination, independent of the pickup.
		int pianoKey() const { return keyIndex; }
		// The sitar pull the bank was last set up with (BodyModuleParams::meend).
		double bore() const { return builtThickness; } // m, BodyModuleParams::thickness of the body it plays
		double meend() const { return builtMeend; }
		double bend() const { return builtBend; } // likewise, BodyModuleParams::bend
		double playedFrequency() const { return builtFrequency; }
		double reedPull() const { return builtPull; }		 // semitones, NoteScaling::pull as it sounds
		double askedFrequency() const { return askedHz; } // the note before it
		bool undamped() const;
		void acceptMotion(int order, double x, double v, double dt);
		double bridgeForce() const;
		double bridgeWeight() const { return grip * grip * terminationWeight; }
		void hold(double share) { grip = share; } // the bridge: less and less as the sound fades, or its push would stop at once
		// The breath leaps to another register of the pipe, which speaks that many times higher from its next setup, or lower: what swings at a
		// pitch the new note has too goes on as one of its own.
		void leap(int times, bool up, bool keepsDown);
		void soften(double by);					  // the whole motion, for a microphone that is brought nearer or set further
		void moveBridge(double distance);
		// What the string gave back to the bridge by touching it since the last call (N s): the tension at its end is only
		// half of what a jawari feels. 0 without a body to feel it.
		double takeBridgePush() { return grip * std::exchange(bridgePush, 0.0); }
		double transverseEnergy(double dt) const;
		// Volume the body sweeps (m^3), what pushes the air behind it (0 for bodies that do not push air as a piston).
		double volumeDisplacement() const;
		double airSqueeze() const; // of the air under a pipe's film, as a share of its volume
		// Adds each mode, as loud as it is heard. Where the air is pushed rather than moved (`pushes`), highs carry further.
		double shine(ModuleLight &light, double dt, const SoundPath &path, bool pushes) const;

		// The excitation point for the coming sample, felt by self-sustained exciters.
		DrivePoint drivePoint(double dt, double couplingForce = 0.0) const;
		const HammerSpec &hammerSpec() const { return hammer; }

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
		// Of the output, what is no acceleration of the head of a drum: setup kept that one through a change, and its pickups slide.
		double takeSpeedShift() { return std::exchange(speedShift, 0.0); }
		static double gainForMass(double effectiveMass);
		// Decay rate (1/s) of the lowest mode.
		double getLowestDamping() const { return lowestDamping; }
		double getLowestFrequency() const { return lowestFrequency; }
		// The same once its strings lean on `board` (none: they lean on nothing that moves): what the bridge takes besides.
		double getLowestFade(const Soundboard *board) const;
		// Squared shape of the lowest mode at the excitation point.
		// The bell of a set of jingles the exciter now drives; -1 for all of them. Other bodies ignore it.
		void strikeBell(int index);
		bool hasBells() const { return cluster; }
		int bellCount() const { return bells; }
		int geometry() const { return builtGeom; } // of the body it was last set up as
		double getLowestDriveCoupling() const { return count > 0 ? courseSize * at_e[0] * at_e[0] : 0.0; }

		// Stiffness M (2 pi f1)^2 of the lowest mode (N/m), 0 when silent.
		double fundamentalStiffness() const;

	private:
		int builtGeom = GEOM_OFF;
		double builtMeend = 0.0, builtBend = 0.0;
		double builtFrequency = 0.0, builtThickness = 0.0, builtPull = 0.0, askedHz = 0.0;
		static void addDoublets(const ModeBuffer &in, double cents, ModeBuffer &out);
		// The topology's modes sorted by frequency (stable, so every listening position keeps the same order),
		// split into doublets when detuned.
		// Returns the modal mass (kg).
		static double collectModes(const Topology &topology, const BodyModuleParams &params, double f0, ModeBuffer &sorted);
		static void name(ModeBuffer &modes); // those the topology has not named
		void computeContactShapes(const Topology &topology, const BodyModuleParams &params, double f0, const int (&kept)[BANK_MODE_CAPACITY]);
		void computeResidual(double sampleRate);
		// How a mode turned at each sample before the body changed.
		struct Turn
		{
			double reaction[BANK_MODE_CAPACITY], omega[BANK_MODE_CAPACITY];
			double step;	   // s, between two of its steps
			double headRadius; // m
		};
		static bool holdsAir(int geom);
		void leaveBehind(const ModeBuffer &sorted, const int (&kept)[BANK_MODE_CAPACITY], int next, int previousCount, double gain, double step);
		double tailUnit() const { return blown && centred ? 1.0 : outputGain; } // what the sound keeps the same over a change (keepOutputContinuous)
		enum class Heard
		{
			Speed,
			Push,		 // on a bridge, by the body that carries it
			Acceleration // in the air
		};
		void keepOutputContinuous(int previousCount, const Turn &before, double step, double gainRatio, Heard heard);
		// Each vibration keeps its own motion when another one passes it on the way up, or when it splits in two that beat.
		void followKin(const ModeBuffer &sorted, const int (&kept)[BANK_MODE_CAPACITY], int next, int &previousCount, Turn &before);
		double freeDisplacement(int k) const;
		// Where mode k is after the coming sample, moved by `push` (m) at each of its steps, and how far a newton on it takes it.
		struct Ahead
		{
			double next, given;
		};
		Ahead ahead(int k, double push) const;
		double advance(double exciterForce, double couplingForce, double dt, const double *contactForces, int contacts);

		int count = 0;
		int heard = 0; // of those modes: the finer ones only meet a jawari
		short kin[BANK_MODE_CAPACITY] = {}, half[BANK_MODE_CAPACITY] = {}; // see RawMode
		int steps = 1; // of the bank within a sample
		int courseSize = 1, halves = 1; // wires per note, and modes per wire once split
		int terminationCount = 0;
		double terminationWeight = 0.0, grip = 1.0;
		bool leansOnBody = false; // the bridge stands on a body that is heard: it feels every contact
		double bridgePush = 0.0;
		double reaction[BANK_MODE_CAPACITY], motion[BANK_MODE_CAPACITY];
		double projection[BANK_MODE_CAPACITY / 2] = {};
		template <int Size>
		double tickCourse(double *now, double *previous, double force, double coupling, double dt, bool smooth);
		bool steadyPickup = true;
		bool piano = false;
		HammerSpec hammer{};
		double horizontal[BANK_MODE_CAPACITY] = {}, previousHorizontal[BANK_MODE_CAPACITY] = {};
		double tickPlane(double *now, double *previous, double force, double dt) const;
		double a1[BANK_MODE_CAPACITY], a2[BANK_MODE_CAPACITY], b[BANK_MODE_CAPACITY];
		double q[BANK_MODE_CAPACITY], q1[BANK_MODE_CAPACITY];
		double at_whole[MODES_PER_MODULE] = {}; // at_e with every bell of a set struck
		int bell[MODES_PER_MODULE] = {};
		bool cluster = false;
		int bells = 0;
		bool blown = false, centred = false; // a bore with lips on it; what lips feel, of any body
		bool leaping = false, forgets = false; // to another register; whoever blows no longer feels the one before
		ModeTail tail;
		bool slides = false; // what blows it moves along the bore without a step
		int struckBell = -1;
		double at_e[BANK_MODE_CAPACITY], at_p[BANK_MODE_CAPACITY];
		double at_e_to[BANK_MODE_CAPACITY] = {}; // where at_e slides to, under lips or a reed
		double at_p_cur[BANK_MODE_CAPACITY];
		double at_v[BANK_MODE_CAPACITY] = {}; // RawMode::at_v
		double at_s[MODES_PER_MODULE] = {};	  // RawMode::at_s
		double aside = 0.0;
		bool contactPointsEnabled = false;
		bool pressureDriven = false;
		int contactCount = 0;
		JawariContact jawari;
		// A string and a snare never share a topology. Reuse the contact storage.
		static constexpr int CONTACT_CAPACITY = bridge::CONTACTS > SNARE_CONTACT_POINTS ? bridge::CONTACTS : SNARE_CONTACT_POINTS;
		JawariContact::Row at_c[CONTACT_CAPACITY]{};
		ContactResidual contactResidual[SNARE_CONTACT_POINTS];
		double omega[BANK_MODE_CAPACITY] = {}; // rad/s of each mode
		double residualAdmittance = 0.0;	  // m/(N.s): modes above the bank, at the drive point
		double unsent = 0.0, unsentVelocity = 0.0; // of a drum, the share of its volume its modes leave out (1/kg), and its motion
		double contactResidualAdmittance = 0.0; // m/(N.s): the same at the contact points
		double residualPole = 0.0;			  // one-pole high-pass at the bank's top frequency
		double residualInput = 0.0, residualOutput = 0.0;
		double mass = 1.0;
		double surfaceArea = 0.0; // m^2, see Topology::surfaceArea
		double outputGain = 1.0, speedShift = 0.0;
		double headRadius = 0.0; // m, of a drum, heard by the acceleration of its head: the wider, the louder (HeadRadiation)
		double heardSpeed(double step) const; // of the output, over the last step
		double lowestFrequency = 0.0;
		double lowestDamping = 1.0, lowestShared = 0.0; // of it, what a course of strings gives to its bridge
		int keyIndex = -1;
		const double *pad = nullptr;
		double amount = 0.0, extraDecay = 0.0;
		double damperRadius[BANK_MODE_CAPACITY]{};
	};
}
