// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/LipsExciter.h"
#include "core/exciters/VoiceExciter.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	void LipsExciter::noteOn(const ExcitationContext &c)
	{
		tract.reset();
		opening = speed = phase = 0.0;
		breathing = false;
		cheeks = inhalation = 0.0;
		update(c);
		rotation = targetRotation;
		call = targetCall;
		amount = targetAmount;
		envelope.start(REED_ATTACK_SECONDS, REED_RELEASE_SECONDS, c.sampleRate);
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
		phaseStep = std::min(c.frequency * std::exp2(c.lips.interval / SEMITONES_PER_OCTAVE) / c.sampleRate, LIPS_MAX_RATE);
		smoothing = -std::expm1(-1.0 / (c.sampleRate * LIPS_MOTION_SECONDS));
		inhaleStep = 1.0 / (c.sampleRate * LIPS_INHALE_SECONDS);
		if (c.lips.nose && !breathing)
			inhalation = 0.0;
		breathing = c.lips.nose;
		tract.tune(c.lips.nose ? 0.0 : c.lips.vowel, c.sampleRate);
	}

	// Adapted from GRM Studio's DidgeridooLoop and LipValve (Fletcher et al., JASA 119,
	// 1205-1213, 2006, equations 9, 16 and 28). Monolith uses normalised mechanical velocity
	// and admittance at the drive point in place of bore pressure and acoustic impedance.
	double LipsExciter::next(const DrivePoint &point)
	{
		const double gain = envelope.next();
		if (gain <= 0.0)
			return 0.0;
		rotation += smoothing * (targetRotation - rotation);
		call += smoothing * (targetCall - call);
		amount += smoothing * (targetAmount - amount);
		cheeks += smoothing * ((breathing ? 1.0 : 0.0) - cheeks);
		phase += phaseStep;
		phase -= std::floor(phase);
		const double folds = VoiceExciter::glottalFlow(phase, GLOTTAL_CLOSING_PRESSED);
		const double area = std::max(0.0, opening + LIPS_REST) * (1.0 - call * (1.0 - folds));
		const double inhale = breathing && inhalation < 1.0 ? std::sin(PI * inhalation) : 0.0;
		inhalation = std::min(1.0, inhalation + inhaleStep);
		const double turbulence = noise(rng);
		const double jet = (LIPS_NOISE * area + LIPS_NASAL_NOISE * inhale) * turbulence
			+ amount * LIPS_ASPIRATION * tract.aspiration(area * turbulence);
		// Both ports see this sample's flow U. Their pressure drops are affine in U,
		// so eliminate both before solving Bernoulli (Fletcher 2006, eqs. 14-16).
		const double mouth = gain * blowing * (1.0 - 0.35 * cheeks + jet) - amount * tract.history();
		const double known = mouth - point.freeVelocity / scale;
		const double load = amount * tract.impedance() + std::max(0.0, point.admittance) * gain * drive / scale;
		// Solve flow^2 = area^2 (known - load * flow), including reversed flow.
		const double half = 0.5 * area * load;
		const double root = std::sqrt(half * half + std::abs(known)) + half;
		const double flow = root > 0.0 ? area * known / root : 0.0;
		tract.advance(flow);

		// Outward spring with bounded aerodynamic feedback. Integrate the damped rotation
		// by the trapezoidal rule, retaining displacement and speed through register changes.
		const double pressure = std::clamp(known - load * flow, -LIPS_PRESSURE_LIMIT, LIPS_PRESSURE_LIMIT);
		const double force = pressure + LIPS_FEEDBACK * blowing * gain * std::tanh(speed);
		const double h = 0.5 * rotation;
		const double mid = (speed + h * (force - opening)) / (1.0 + h * (h + 1.0 / LIPS_QUALITY));
		opening += rotation * mid;
		speed = 2.0 * mid - speed;
		return gain * drive * flow;
	}
}
