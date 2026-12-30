// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/topologies/MembraneTopology.h"
#include <algorithm>
#include <cmath>
#include "core/bodies/Bessel.h"
#include "core/engine/CoreConstants.hpp"
#include "core/drums/DrumConstants.hpp"
#include "core/drums/Drums.h"
#include "core/drums/LoadedHead.h"

namespace instrument
{
	namespace
	{
		struct BesselMode
		{
			int m;	  // nodal diameters
			int n;	  // nodal circles (including the rim)
			double j; // n-th zero of J_m
		};

		// Zeros of the Bessel functions J_m (Abramowitz & Stegun, Handbook of Mathematical Functions, table 9.5),
		// in increasing order: the ideal membrane modes f_mn = f_01 * j_mn / j_01 (Morse & Ingard, ch. 5).
		constexpr BesselMode MODES[] = {
			{0, 1, 2.4048}, {1, 1, 3.8317}, {2, 1, 5.1356}, {0, 2, 5.5201}, {3, 1, 6.3802}, {1, 2, 7.0156},
			{4, 1, 7.5883}, {2, 2, 8.4172}, {0, 3, 8.6537}, {5, 1, 8.7715}, {3, 2, 9.7610}, {6, 1, 9.9361},
			{1, 3, 10.1735}, {4, 2, 11.0647}, {7, 1, 11.0864}, {2, 3, 11.6198}, {0, 4, 11.7915}, {8, 1, 12.2251},
			{5, 2, 12.3386}, {3, 3, 13.0152}, {1, 4, 13.3237}, {9, 1, 13.3543}, {6, 2, 13.5893}, {2, 4, 14.7960}};
		constexpr double J01 = 2.4048;
		// Listening angle away from the strike diameter, so that no nodal diameter hides every mode.
		constexpr double PICKUP_ANGLE = 0.6;
		// An air-loaded kettledrum brings its (m,1) modes close to ratios 1 : 1.5 : 2 : 2.5 ... of the (1,1) mode
		// (Rossing, "The physics of kettledrums", Scientific American 247, 1982; Fletcher & Rossing, ch. 18).
		constexpr double KETTLE_RATIO_STEP = 0.5;
		// Shape 0: dense membrane, the modal density of Weyl's law f_k = f_1 sqrt(k) (Weyl, Math. Ann. 71, 1911)
		// with every mode excited, as a large head struck and heard off-axis; this is the 0.1 membrane sound.
		// Shape 0.5: the exact ideal circular membrane. Shape 1: the air-loaded kettledrum.
		constexpr double BESSEL_SHAPE = 0.5;

		// The first eigenvalue of the head: a load at its centre lowers it.
		double lowest(const BodyModuleParams &p)
		{
			const auto *head = LoadedHead::of(p.drum);
			return head ? head->lowest() : J01;
		}
	}

	// c = sqrt(T / sigma), sigma = rho * h
	double MembraneTopology::waveSpeed(const BodyModuleParams &p)
	{
		return std::sqrt(p.tension / (p.density * p.thickness));
	}

	// f_01 = j_01 c / (2 pi a), a = diameter / 2
	double MembraneTopology::fundamental(const BodyModuleParams &p) const
	{
		return lowest(p) * waveSpeed(p) / (PI * p.size);
	}

	// Characteristic impedance sqrt(T sigma) over the diameter.
	double MembraneTopology::impedance(const BodyModuleParams &p) const
	{
		return std::sqrt(p.tension * p.density * p.thickness) * p.size;
	}

	// f_01 = j_01 c / (2 pi a)
	double MembraneTopology::radius(const BodyModuleParams &p, double f0)
	{
		return lowest(p) * waveSpeed(p) / (2.0 * PI * f0);
	}

	double MembraneTopology::surfaceArea(const BodyModuleParams &p, double f0) const
	{
		const double a = radius(p, f0);
		return PI * a * a;
	}

	double MembraneTopology::computeModes(const BodyModuleParams &p, double f0, ModeBuffer &modes) const
	{
		// The knob moves every stroke of the hand around the place it is written at.
		const double pos = Drums::landing(p.stroke, p.pos);
		const double bare = p.density * p.thickness * surfaceArea(p, f0);
		if (const auto *head = LoadedHead::of(p.drum))
		{
			const double mass = bare * head->meanDensity();
			auto stroke = p.stroke;
			if (Drums::struckByHand(p))
				stroke.palm = 0.0; // the hand itself is there (StrikeExciter)
			head->write(f0, p.size, mass, stroke, pos, Drums::patch(p), p.pickup, p.loss, modes);
			return mass;
		}

		const double f11 = f0 * MODES[1].j / J01;
		const double weylWeight = std::max(0.0, 1.0 - p.shape / BESSEL_SHAPE);
		const double kettleWeight = std::max(0.0, (p.shape - BESSEL_SHAPE) / (1.0 - BESSEL_SHAPE));

		int index = 0;
		for (const auto &mode : MODES)
		{
			// Exact Bessel mode: normalised shape J_m(j r) cos(m theta) / sqrt(<J_m^2 cos^2>), mean square 1.
			double f = f0 * mode.j / J01;
			const double angularMean = mode.m == 0 ? 1.0 : 0.5;
			const double norm = std::sqrt(angularMean) * std::abs(Bessel::firstKind(mode.m + 1, mode.j));
			double atE = Bessel::firstKind(mode.m, mode.j * pos) / norm;
			double atP = Bessel::firstKind(mode.m, mode.j * p.pickup) * std::cos(mode.m * PICKUP_ANGLE) / norm;
			// Mean over the disc: only the axisymmetric modes sweep a volume, int J_0(j r) 2 r dr = 2 J_1(j) / j.
			double atV = mode.m == 0 ? 2.0 * Bessel::firstKind(1, mode.j) / mode.j / norm : 0.0;

			// Towards the dense membrane: the k-th mode at f0 sqrt(k) (Weyl's asymptotic law), every mode reached.
			const int k = ++index;
			const double weylF = f0 * std::sqrt(static_cast<double>(k));
			f = std::exp((1.0 - weylWeight) * std::log(f) + weylWeight * std::log(weylF));
			atE = (1.0 - weylWeight) * atE + weylWeight * std::sin(k * PI * pos);
			atP = (1.0 - weylWeight) * atP + weylWeight * std::sin(k * PI * p.pickup);
			atV = (1.0 - weylWeight) * atV + weylWeight * (k % 2 == 1 ? 2.0 / (k * PI) : 0.0); // mean of sin(k pi x)

			// Towards the kettledrum: (m,1) modes pulled to near-harmonic ratios of the (1,1) mode.
			if (mode.n == 1 && mode.m >= 1)
			{
				const double kettle = f11 * (1.0 + KETTLE_RATIO_STEP * (mode.m - 1));
				f = std::exp((1.0 - kettleWeight) * std::log(f) + kettleWeight * std::log(kettle));
			}
			modes.push({f, atE, atP, p.stroke.palm, atV});
		}
		return bare;
	}

	// A set of timpani: the diameter follows the set, the head tension gives what the law asks, the film stays.
	ScalingLaw MembraneTopology::scaling() const
	{
		ScalingLaw law;
		law.size = DimensionScaling::scaled(SCALING_MEMBRANE_SIZE_EXPONENT, SCALING_MEMBRANE_SIZE_SPREAD);
		law.tension = DimensionScaling::free();
		return law;
	}
}
