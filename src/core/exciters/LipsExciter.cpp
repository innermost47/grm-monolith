// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/LipsExciter.h"
#include "core/exciters/VoiceExciter.h"
#include <algorithm>
#include <cmath>
#include "core/player/BreathConstants.hpp"
#include <stdexcept>
#include "grm.hpp"
#include "models/DidjBreath.hpp"

namespace instrument
{
	namespace
	{
		// Pressure and flow bounds from Tarnopolsky et al. (2006), Fig. 10
		// discussion. Endpoint pairing and reservoir size are model assumptions.
		DidjBreath solveBreath(double pressure, double flow)
		{
			grm::Network net;
			for (const auto *name : {"P", "U", "jet", "pulse", "cheek", "aperture", "duration", "attack"})
				net.add_node(name, 1.0);
			net.add_log("pressure", {{"P", 1.0}}, std::log10(pressure), GRM_EXACT_SIGMA_DEX);
			net.add_log("flow", {{"U", 1.0}}, std::log10(flow), GRM_EXACT_SIGMA_DEX);
			// Upper scale for turbulent fluctuations from glottal dynamic pressure.
			net.add_log("dynamic pressure", {{"jet", 1.0}, {"P", 1.0}, {"U", -2.0}},
				std::log10(AIR_DENSITY / (2.0 * DIDJ_GLOTTAL_AREA * DIDJ_GLOTTAL_AREA)), GRM_EXACT_SIGMA_DEX);
			net.add_log("source", {{"pulse", 1.0}, {"P", 1.0}, {"U", -1.0}}, std::log10(LIPS_LUNG_RESISTANCE), GRM_EXACT_SIGMA_DEX);
			net.add_log("reservoir pressure", {{"cheek", 1.0}, {"P", 1.0}}, std::log10(DIDJ_PRESSURE_LOW), GRM_EXACT_SIGMA_DEX);
			// Bernoulli U proportional to A sqrt(P). Use the low-flow endpoint on cheek air.
			net.add_log("reservoir aperture", {{"aperture", 1.0}, {"cheek", 0.5}, {"U", 1.0}},
				std::log10(DIDJ_FLOW_LOW), GRM_EXACT_SIGMA_DEX);
			const double volume = LIPS_INHALE_SECONDS * std::sqrt(DIDJ_FLOW_LOW * DIDJ_FLOW_HIGH);
			net.add_log("air budget", {{"duration", 1.0}, {"U", 1.0}}, std::log10(volume), GRM_EXACT_SIGMA_DEX);
			// Scale one lip decay time by the pressure/flow ratio relative to the low endpoint.
			net.add_log("onset", {{"attack", 1.0}, {"U", 1.0}, {"P", -1.0}},
				std::log10(LIPS_QUALITY * DIDJ_FLOW_LOW / (PI * DIDJ_DRONE_HZ * DIDJ_PRESSURE_LOW)), GRM_EXACT_SIGMA_DEX);
			const auto r = net.solve();
			if (!r.converged)
				throw std::domain_error("Unsolved didgeridoo breath");
			return {r["jet"], r["pulse"], r["cheek"], r["aperture"], r["duration"], r["attack"]};
		}

		DidjBreath breathAt(double effort)
		{
			static const auto low = solveBreath(DIDJ_PRESSURE_LOW, DIDJ_FLOW_LOW);
			static const auto high = solveBreath(DIDJ_PRESSURE_HIGH, DIDJ_FLOW_HIGH);
			const auto interpolate = [effort](double a, double b) { return a * std::pow(b / a, effort); };
			return {interpolate(low.jetRatio, high.jetRatio), interpolate(low.pulseRatio, high.pulseRatio), interpolate(low.cheekRatio, high.cheekRatio),
				interpolate(low.apertureRatio, high.apertureRatio), interpolate(low.duration, high.duration), interpolate(low.attack, high.attack)};
		}
	}

	LipsExciter::LipsExciter()
	{
		(void)breathAt(0.0); // Warm both GRM endpoints during voice pool construction.
	}

	void LipsExciter::noteOn(const ExcitationContext &c)
	{
		player.take(c.singer, breath::FULL, c.sampleRate);
		tract.reset();
		opening = speed = phase = 0.0;
		breathing = false;
		cheeks = inhalation = 0.0;
		gate = 1.0;
		update(c);
		rotation = targetRotation;
		call = targetCall;
		amount = targetAmount;
		phaseStep = targetStep;
		envelope.start(attackSeconds, REED_RELEASE_SECONDS, c.sampleRate);
	}

	void LipsExciter::update(const ExcitationContext &c)
	{
		scale = std::max(c.targetVelocity() * LIPS_LEVEL, 1e-12);
		drive = c.targetVelocity() * LIPS_LEVEL * c.resistance() * LIPS_DRIVE;
		blowing = std::sqrt(c.effort());
		const double drone = c.lipFrequency > 0.0 ? c.lipFrequency : c.frequency;
		const double tension = std::exp2((c.hardness - 0.5) / SEMITONES_PER_OCTAVE);
		targetRotation = 2.0 * std::tan(PI * std::min(drone * tension / c.sampleRate, LIPS_MAX_RATE));
		targetCall = c.lips.call;
		targetAmount = c.lips.vowelAmount;
		phonation = c.lips.phonation;
		targetStep = std::min((phonation ? drone * c.lipPull : c.frequency) * std::exp2(c.lips.interval / SEMITONES_PER_OCTAVE) / c.sampleRate, LIPS_MAX_RATE);
		const auto between = [&c](double low, double high) { return low * std::pow(high / low, c.effort()); };
		player.breathe(c.breathing);
		player.blow(between(DIDJ_PRESSURE_LOW, DIDJ_PRESSURE_HIGH), between(DIDJ_FLOW_LOW, DIDJ_FLOW_HIGH));
		smoothing = -std::expm1(-1.0 / (c.sampleRate * LIPS_MOTION_SECONDS));
		if (phonation)
		{
			const auto breath = breathAt(c.effort());
			jetRatio = breath.jetRatio;
			sourceDepth = breath.pulseRatio;
			cheekDrop = 1.0 - breath.cheekRatio;
			apertureDrop = 1.0 - breath.apertureRatio;
			attackSeconds = breath.attack;
			inhaleStep = 1.0 / (c.sampleRate * breath.duration);
		}
		else
		{
			phaseStep = targetStep;
			jetRatio = 1.0;
			cheekDrop = 0.35;
			apertureDrop = 0.0;
			attackSeconds = REED_ATTACK_SECONDS;
			inhaleStep = 1.0 / (c.sampleRate * LIPS_INHALE_SECONDS);
		}
		if (c.lips.nose && !breathing)
			inhalation = 0.0;
		breathing = c.lips.nose;
		tract.tune(c.lips.nose && !phonation ? 0.0 : c.lips.vowel, c.sampleRate, c.lips.didgeridoo, c.lips.mouth);
	}

	// Adapted from GRM Studio's DidgeridooLoop and LipValve (Fletcher et al., JASA 119,
	// 1205-1213, 2006, equations 9, 16 and 28). Monolith uses normalised mechanical velocity
	// and admittance at the drive point in place of bore pressure and acoustic impedance.
	double LipsExciter::next(const DrivePoint &point)
	{
		double gain = envelope.next();
		if (gain <= 0.0)
		{
			player.rest();
			return 0.0;
		}
		const double breath = player.blown();
		const bool sniff = player.chest().sniffing();
		if (sniff && !sniffing)
			inhalation = 0.0;
		sniffing = sniff;
		if (!sniff) // else the cheeks below hold the pressure
			gain *= breath;
		rotation += smoothing * (targetRotation - rotation);
		call += smoothing * (targetCall - call);
		amount += smoothing * (targetAmount - amount);
		const bool inhaling = (breathing || sniff) && inhalation < 1.0;
		const bool reservoir = phonation ? inhaling || sniff : breathing || sniff;
		cheeks += smoothing * ((reservoir ? 1.0 : 0.0) - cheeks);
		phaseStep += smoothing * (targetStep - phaseStep);
		phase += phaseStep;
		phase -= std::floor(phase);
		// Fletcher et al. (2006), eq. 28. Subtract the half-wave mean so
		// changing Call does not also change the supplied DC pressure.
		const double folds = phonation ? std::max(0.0, std::sin(2.0 * PI * phase))
			: VoiceExciter::glottalFlow(phase, GLOTTAL_CLOSING_PRESSED);
		const double voiced = phonation ? call * (1.0 - cheeks) : call;
		const double voice = phonation ? gain * blowing * voiced * sourceDepth * (PI * folds - 1.0) : 0.0;
		// Product of the two valve apertures in addition to the upstream pressure fluctuation.
		const double aperture = 1.0 - voiced * (1.0 - folds);
		// Mean square of the half-wave aperture over a voice period: folds average 1/pi, their square 1/4.
		const double closed = 1.0 - voiced;
		gate = phonation ? aperture / std::sqrt(closed * closed + 2.0 * voiced * closed / PI + 0.25 * voiced * voiced) : 1.0;
		const double area = std::max(0.0, opening + LIPS_REST) * aperture * (1.0 - cheeks * apertureDrop);
		const double inhale = inhaling ? std::sin(PI * inhalation) : 0.0;
		inhalation = std::min(1.0, inhalation + inhaleStep);
		const double turbulence = jetRatio * noise(rng);
		const double aspiration = amount * LIPS_ASPIRATION * tract.aspiration(area * turbulence);
		const double jet = (LIPS_NOISE * area + LIPS_NASAL_NOISE * inhale) * turbulence
			+ (phonation ? 0.0 : aspiration);
		// Glottal turbulence sees the same RL inlet and oral load as the folds.
		// The separate lip jet remains downstream of the tract.
		const double upstream = voice + (phonation ? gain * blowing * (1.0 - cheeks) * aspiration : 0.0);
		// Both ports see this sample's flow U. Their pressure drops are affine in U,
		// so eliminate both before solving Bernoulli (Fletcher 2006, eqs. 14-16).
		const double coupling = phonation ? amount * (1.0 - cheeks) : amount;
		const double mouth = gain * blowing * (1.0 - cheekDrop * cheeks + jet)
			+ (1.0 - coupling) * voice - coupling * tract.history(upstream);
		const double known = mouth - point.freeVelocity / scale;
		const double load = coupling * tract.impedance() + std::max(0.0, point.admittance) * gain * drive / scale;
		// Solve flow^2 = area^2 (known - load * flow), including reversed flow.
		const double half = 0.5 * area * load;
		const double root = std::sqrt(half * half + std::abs(known)) + half;
		const double flow = root > 0.0 ? area * known / root : 0.0;
		tract.advance(flow);

		// Outward spring with bounded aerodynamic feedback. Integrate the damped rotation
		// by the trapezoidal rule, retaining displacement and speed through register changes.
		const double pressure = std::clamp(known - load * flow, -LIPS_PRESSURE_LIMIT, LIPS_PRESSURE_LIMIT);
		const double supply = phonation ? blowing * (1.0 - cheekDrop * cheeks) : blowing;
		const double force = pressure + LIPS_FEEDBACK * supply * gain * std::tanh(speed);
		const double h = 0.5 * rotation;
		const double mid = (speed + h * (force - opening)) / (1.0 + h * (h + 1.0 / LIPS_QUALITY));
		opening += rotation * mid;
		speed = 2.0 * mid - speed;
		return gain * drive * flow;
	}
}
