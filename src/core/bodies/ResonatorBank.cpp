// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/ResonatorBank.h"
#include "core/simd/ModalKernels.h"
#include "core/bodies/BodyConstants.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <numeric>
#include "core/bodies/NoteScaling.h"
#include "core/piano/PianoUnison.h"
#include "core/piano/DamperConstants.hpp"
#include "core/drums/Drums.h"
#include "core/winds/Reeds.h"
#include "core/drums/JingleCluster.h"
#include "core/bodies/topologies/AirColumn.h"
#include "core/bodies/topologies/TopologyRegistry.h"
#include "core/bodies/topologies/StringTopology.h"

namespace instrument
{
	namespace
	{
		constexpr double HEARD_BY_BODY = 0.5;			  // from that share of what a body sends, a string is heard by it more than by itself
		constexpr double UNSEEN = 1e-16;				  // mean square under which a mode sends no light
		constexpr int NOBODY = MAX_RAW_MODES;			  // the place of what has none in the next body
		constexpr double PUSHING_FROM = 2.0 * PI * 1000.0; // rad/s, where a source that pushes the air is as loud as one that moves it

		// 1 for a mode in the band, down to 0 at its end.
		double leaving(double frequency, double sampleRate)
		{
			const double left = std::clamp((MODE_NYQUIST_RATIO - frequency / sampleRate) / (MODE_NYQUIST_RATIO - MODE_LEAVES_RATIO), 0.0, 1.0);
			return left * left * (3.0 - 2.0 * left);
		}
	}

	double ResonatorBank::gainForMass(double effectiveMass)
	{
		return std::clamp(effectiveMass / OUTPUT_REFERENCE_MASS, OUTPUT_GAIN_MIN, OUTPUT_GAIN_MAX);
	}

	void ResonatorBank::reset()
	{
		builtFrequency = builtMeend = builtBend = aside = 0.0;
		count = heard = 0;
		steps = 1;
		piano = false;
		keyIndex = -1;
		pad = nullptr;
		extraDecay = 0.0;
		hammer = {};
		courseSize = 1;
		terminationWeight = 0.0;
		terminationCount = 0;
		leansOnBody = false;
		bridgePush = 0.0;
		jawari.reset();
		tail.clear();
		leaping = false;
		contactCount = 0;
		for (auto &r : contactResidual)
			r = ContactResidual{};
		for (int k = 0; k < BANK_MODE_CAPACITY; ++k)
		{
			horizontal[k] = previousHorizontal[k] = q[k] = q1[k] = 0.0;
			a1[k] = a2[k] = b[k] = 0.0;
			at_e[k] = at_p[k] = at_p_cur[k] = at_v[k] = 0.0;
		}
	}

	// Splits each mode into two halves detuned by +/- cents/2: the beating of degenerate modes in real drums,
	// bells and plates, or of the unison strings of a piano course.
	void ResonatorBank::addDoublets(const ModeBuffer &in, double cents, ModeBuffer &out)
	{
		const double up = std::pow(2.0, 0.5 * cents / CENTS_PER_OCTAVE);
		for (const auto &m : in)
		{
			out.push({m.f / up, m.at_e / SQRT2, m.at_p / SQRT2, m.extraDecay, m.at_v / SQRT2, m.group, m.solid, 0.0, m.kin, 1});
			out.push({m.f * up, m.at_e / SQRT2, m.at_p / SQRT2, m.extraDecay, m.at_v / SQRT2, m.group, m.solid, 0.0, m.kin, 2});
		}
	}

	void ResonatorBank::name(ModeBuffer &modes)
	{
		for (int i = 0; i < modes.count; ++i)
			if (modes.items[i].kin < 0)
				modes.items[i].kin = i;
	}

	double ResonatorBank::collectModes(const Topology &topology, const BodyModuleParams &params, double f0, ModeBuffer &sorted)
	{
		// Modes are usually already ordered. Keep ties stable without a temporary heap buffer.
		auto order = [](ModeBuffer &buffer)
		{
			for (int i = 1; i < buffer.count; ++i)
			{
				const auto mode = buffer.items[i];
				int j = i;
				while (j > 0 && mode.f < buffer.items[j - 1].f)
				{
					buffer.items[j] = buffer.items[j - 1];
					--j;
				}
				buffer.items[j] = mode;
			}
		};
		if (params.piano.strings > 1)
		{
			ModeBuffer wire;
			wire.upperHz = sorted.upperHz;
			const double mass = topology.computeModes(params, f0, wire);
			PianoUnison::expand(params, wire, sorted);
			name(sorted);
			return mass;
		}
		if (params.detune <= 0.0 || !topology.hasDoublets())
		{
			const double mass = topology.computeModes(params, f0, sorted);
			name(sorted);
			order(sorted);
			return mass;
		}
		// Doublets are built from the lowest modes first, so the bank keeps the lowest pairs.
		ModeBuffer raw;
		raw.stringLimit = sorted.stringLimit;
		raw.upperHz = sorted.upperHz * std::pow(2.0, 0.5 * params.detune / CENTS_PER_OCTAVE);
		const double mass = topology.computeModes(params, f0, raw);
		name(raw);
		order(raw);
		addDoublets(raw, params.detune, sorted);
		order(sorted);
		return mass;
	}

	// The shapes along the pickup line, one point per segment of the snare set: the same modes listened to
	// elsewhere, so the same order, frequencies and kept indices.
	void ResonatorBank::computeContactShapes(const Topology &topology, const BodyModuleParams &params, double f0,
											 const int (&kept)[BANK_MODE_CAPACITY])
	{
		BodyModuleParams atPoint = params;
		for (int g = 0; g < SNARE_CONTACT_POINTS; ++g)
		{
			atPoint.pickup = (g + 0.5) / SNARE_CONTACT_POINTS;
			ModeBuffer sorted;
			collectModes(topology, atPoint, f0, sorted);
			for (int k = 0; k < count; ++k)
				at_c[g][k] = sorted.items[kept[k]].at_p;
		}
		contactCount = SNARE_CONTACT_POINTS;
	}

	// A mode that pushes a bridge of admittance Y gives it half its coupling squared times Re Y, a second, of its amplitude
	// (first order: the power of its force over twice its energy). The strings of a course push together.
	double ResonatorBank::getLowestFade(const Soundboard *board) const
	{
		if (board == nullptr || terminationCount == 0)
			return lowestDamping;
		const double coupling = 2.0 * reaction[0] * motion[0], w = omega[0];
		double conductance = 0.0;
		for (int b = 0; b < board->count; ++b)
		{
			const double wb = 2.0 * PI * board->frequency[b], loss = 2.0 * board->loss[b] * w, detuned = wb * wb - w * w;
			conductance += board->port[b] * board->port[b] * w * loss / (detuned * detuned + loss * loss);
		}
		return lowestDamping - lowestShared + 0.5 * courseSize * coupling * conductance;
	}

	void ResonatorBank::setup(const BodyModuleParams &knobs, double noteF0, double sr, bool keepState, const NoteMap *noteMap,
		bool solvedOpenWire)
	{
		// Reject corrupt input before the passive bridge loss partition can
		// turn a negative or NaN decay into a valid-looking lossless mode.
		if (!std::isfinite(knobs.loss) || knobs.loss < 0.0)
		{
			reset();
			residualInput = residualOutput = 0.0;
			return;
		}
		if (!keepState)
			reset();

		const bool leaning = leansOnBody;
		const bool held = keepState && holdsAir(builtGeom) && holdsAir(knobs.geom);
		builtGeom = knobs.geom;
		terminationCount = 0;
		terminationWeight = 0.0;
		leansOnBody = false;
		jawari.reset();
		const Topology *topology = TopologyRegistry::forGeometry(knobs.geom);
		if (topology == nullptr)
		{
			count = 0;
			return;
		}

		const bool keytracked = knobs.keytrack && topology->followsNote();
		const bool vocalSource = knobs.geom == GEOM_VOCAL_TRACT && knobs.exciter == ExciterVoice
			&& knobs.vocal.style != vocal::Legacy;
		const double baseF0 = keytracked || vocalSource ? noteF0 : topology->fundamental(knobs);
		const bool cane = keytracked && noteMap != nullptr && Reeds::is(knobs);
		askedHz = baseF0 * std::exp2(knobs.pitchOffset / SEMITONES_PER_OCTAVE);
		const double pull = cane ? NoteScaling::pull(*noteMap, askedHz, knobs.lipsFreed) + knobs.pullLeft : keytracked ? knobs.lipPull() : 0.0;
		builtPull = cane ? pull : 0.0;
		double f0 = baseF0 * std::pow(2.0, (knobs.pitchOffset - pull) / SEMITONES_PER_OCTAVE);
		// The solver scales dimensions by the interval from the body's own pitch. A geometry LFO
		// moves that origin, so read the equivalent interval without changing the played frequency.
		BodyModuleParams p = knobs;
		if (keytracked && noteMap != nullptr && noteMap->active && !solvedOpenWire)
		{
			const double ownF0 = topology->fundamental(knobs);
			p = NoteScaling::pulled(knobs, *noteMap, f0, ownF0 > 0.0 && noteMap->referenceF0 > 0.0 ? noteMap->referenceF0 / ownF0 : 1.0);
		}
		NoteScaling::bend(p, noteMap, f0);
		Reeds::seat(knobs, p);
		builtMeend = knobs.meend;
		builtBend = knobs.bend;
		builtFrequency = f0;
		builtThickness = p.thickness;

		// Changing the number of wires invalidates the old group stride.
		if (contactPointsEnabled)
			p.piano.strings = 1;
		if (courseSize != p.piano.strings && count > 0)
		{
			count = PianoUnison::remap(count, courseSize, p.piano.strings, {omega},
									   {at_p_cur, reaction, q, q1, horizontal, previousHorizontal});
			std::iota(kin, kin + count, static_cast<short>(0));
			std::fill_n(half, count, static_cast<short>(0));
		}
		courseSize = p.piano.strings;
		hammer = p.piano.hammer;
		keyIndex = p.piano.key;
		pad = keyIndex >= 0 && noteMap ? noteMap->damperWeights : nullptr;
		amount = p.shape;
		int previousCount = count;
		const double previousGain = outputGain;
		Turn before;
		before.step = 1.0 / (sr * steps);
		before.headRadius = headRadius;
		for (int k = 0; k < previousCount; ++k)
		{
			before.reaction[k] = reaction[k];
			before.omega[k] = omega[k];
		}

		ModeBuffer sorted;
		sorted.upperHz = MODE_NYQUIST_RATIO * sr;
		const bool threaded = !contactPointsEnabled && keytracked && noteMap && noteMap->active
			&& noteMap->jawari && noteMap->jawari->spring > 0.0 && p.geom == GEOM_STRING;
		// Wrapping on a jawari, a string makes partials as high as the ear goes: none may be missing once a body sends them.
		const bool wrapped = !contactPointsEnabled && keytracked && noteMap && noteMap->active && noteMap->bodied()
			&& noteMap->jawari && p.geom == GEOM_STRING;
		if (threaded || wrapped)
		{
			sorted.stringLimit = JIVA_MODE_CAPACITY;
			sorted.upperHz = std::min(sorted.upperHz, wrapped ? body::STRING_BAND_HZ : bridge::THREAD_BAND_HZ);
		}
		const double heardHz = sorted.upperHz;
		steps = 1;
		if (wrapped)
		{
			double dispersion = 0.0;
			StringTopology::modalProperties(p, f0, dispersion);
			const double finest = StringTopology::partial(f0, dispersion, body::WRAP_MODES + 1), step = MODE_NYQUIST_RATIO * sr;
			steps = std::clamp(static_cast<int>(std::ceil(finest / step)), 1, body::MAX_WRAP_STEPS);
			sorted.upperHz = std::max(heardHz, std::min(finest, step * steps));
		}
		mass = collectModes(*topology, p, f0, sorted);
		surfaceArea = topology->surfaceArea(p, f0);
		outputGain = gainForMass(mass * p.piano.gainRatio);

		const double tailGain = blown && centred ? 1.0 : previousGain;
		blown = AirColumn::modes(p) > MODES_PER_MODULE;
		const bool slid = keepState && slides;
		centred = p.exciter == ExciterLips;
		slides = centred || Reeds::is(p);
		const double dt = 1.0 / (sr * steps);
		const double lowest = sorted.count > 0 ? sorted.items[0].f : 1.0;
		lowestFrequency = lowest;

		// Contact matrices retain the original snare dimensions.
		piano = p.piano.decay > 0.0 && !contactPointsEnabled;
		const int budget = threaded || wrapped ? JIVA_MODE_CAPACITY : (piano ? BANK_MODE_CAPACITY : p.geom == GEOM_MEMBRANE && p.drum > DrumZones && !contactPointsEnabled ? DRUM_MODE_CAPACITY
			: AirColumn::modes(p) * (p.detune > 0.0 ? 2 : 1));
		const bool instrumentBridge = !piano && !contactPointsEnabled && noteMap && noteMap->active
			&& p.geom == GEOM_STRING && keytracked && (!noteMap->pianoKeys || noteMap->bodied());
		const bool guitar = instrumentBridge && noteMap->board();
		// The string of a piano that has left its table, or its steel: what it loses and what its support takes are solved apart.
		const bool carried = piano && p.wire.known();
		leansOnBody = (guitar || carried) && noteMap->bodied();
		const bool doublets = p.detune > 0.0 && topology->hasDoublets();
		halves = doublets && courseSize == 1 ? 2 : 1;
		const double length = instrumentBridge ? mass / StringTopology::linearDensity(p) : p.piano.length;
		const double support = carried ? instrument::piano::BRIDGE_MOBILITY * 4.0 * mass * f0 * f0 : 0.0; // of a table as wide as its own
		if (threaded && sorted.count > 0 && length > noteMap->jawari->distance[0])
			JawariContact::tune(*noteMap->jawari, sorted, length, mass, doublets);
		if (p.piano.peg != 1.0)
			for (auto &mode : sorted)
				mode.f *= p.piano.peg;
		steadyPickup = true;
		int newCount = 0;
		heard = 0;
		int kept[BANK_MODE_CAPACITY] = {}; // index in sorted of each mode the bank keeps
		for (int index = 0; index < sorted.count && newCount < budget && sorted.items[index].f < MODE_NYQUIST_RATIO * sr * steps; ++index)
			if (sorted.items[index].f > 0.0)
				kept[newCount++] = index;
		if (held && courseSize == 1 && before.step == dt)
			leaveBehind(sorted, kept, newCount, previousCount, tailGain, dt);
		followKin(sorted, kept, newCount, previousCount, before);
		leaping = forgets = false;
		for (int k = 0; k < newCount; ++k)
		{
			const RawMode &r = sorted.items[kept[k]];
			const bool silent = r.f >= heardHz;
			if (!silent)
				heard = k + 1;
			// A mouth that shrinks sends its formants up, one after the other: each has left before the band ends, over what anyone hears.
			const double edge = p.geom == GEOM_VOCAL_TRACT ? leaving(r.f, sr) : 1.0;
			at_e_to[k] = edge * (pressureDriven ? r.at_v : r.at_e);
			if (!(slid && slides) || k >= previousCount)
				at_e[k] = at_e_to[k];
			if (k < MODES_PER_MODULE)
			{
				at_whole[k] = at_e[k];
				bell[k] = r.group;
				at_s[k] = r.at_s;
			}
			at_v[k] = r.at_v;
			at_p[k] = silent ? 0.0 : edge * r.at_p;
			if (!keepState || (piano && k >= previousCount))
				at_p_cur[k] = at_p[k];
			steadyPickup &= at_p_cur[k] == at_p[k];

			// Loss: 1/Q of the lowest mode, scaled by (f / f_lowest)^tilt, plus supports and the topology's own losses.
			const int group = k - k % courseSize;
			const double tilt = std::pow(sorted.items[group].f / lowest, p.tilt);
			const bool boardPort = piano && noteMap && (leansOnBody || (noteMap->soundboard && sorted.items[group + courseSize - 1].f < board::LIMIT_HZ));
			const double shared = !(courseSize > 1 || boardPort) ? 0.0 : leansOnBody ? support : carried ? support * p.shape : p.piano.sharedDecay * tilt;
			if (courseSize > 1 && group == k)
				projection[k / courseSize] = boardPort ? 0.0 : PianoUnison::projection(shared, dt, courseSize);
			const double generic = PI * r.f * p.loss * tilt + MODE_BASE_DAMPING;
			// The piano fit already includes support losses. Never add those losses twice.
			double sigma = p.piano.decay > 0.0 ? (1.0 - p.shape) * generic + tilt * r.extraDecay : r.solid * generic + r.extraDecay;
			// On a body the supports are solved: the wire loses what its metal and the air take, and no more.
			if (carried)
				sigma = (1.0 - p.shape) * generic + p.shape * p.wire.rate(r.f) * tilt * p.loss / DEFAULT_BODY_LOSS + support * (leansOnBody ? 1.0 : p.shape);
			else if (leansOnBody && p.wire.known())
				sigma = p.wire.rate(r.f) * tilt * p.loss / DEFAULT_BODY_LOSS;
			else if (threaded)
			{
				const double beta = PI * (1 + (doublets ? k / 2 : k)) / length;
				sigma = (bridge::SIGMA_0 + beta * (bridge::SIGMA_1 + bridge::SIGMA_3 * beta * beta))
					* tilt * p.loss / DEFAULT_BODY_LOSS;
			}
			if (k == 0)
			{
				lowestDamping = sigma;
				lowestShared = shared;
			}
			const double local = std::max(0.0, sigma - shared);
			const double w = 2.0 * PI * r.f;
			omega[k] = w;
			// Project the centered displacement onto the normalized potential
			// energy coordinate of the discrete oscillator. Slopes alternate at L.
			if (silent)
				reaction[k] = motion[k] = 0.0;
			else if (boardPort || guitar)
			{
				const double norm = 2.0 * std::sqrt(mass) * std::sin(0.5 * w * dt) / dt;
				const int harmonic = 1 + (guitar && doublets ? k / 2 : group / courseSize);
				// Slopes alternate at the far end. A body is drawn whole: its strings end where they are plucked and wrapped.
				const double sign = leansOnBody || harmonic % 2 == 1 ? 1.0 : -1.0;
				// The guitar port is T times the string slope at the end,
				// divided by the normalization for modal potential energy.
				const double coupling = guitar
					? sign * (doublets ? 1.0 : SQRT2) * harmonic * PI * p.tension / (length * w * std::sqrt(mass))
					: sign * std::sqrt(2.0 * shared / instrument::piano::BRIDGE_MOBILITY);
				reaction[k] = 0.5 * coupling * norm;
				motion[k] = coupling / norm;
				terminationWeight += coupling * coupling;
				terminationCount = k + 1;
			}
			const double wd = std::sqrt(std::max(w * w - local * local, MIN_DAMPED_OMEGA_SQUARED));
			const double radius = std::exp(-local * dt);

			a1[k] = 2.0 * radius * std::cos(wd * dt);
			a2[k] = radius * radius;
			b[k] = (dt * dt) / mass;
			// Sample the damped impulse response for F dt, including the sinc
			// factor that the low-frequency approximation drops.
			if (piano)
				b[k] *= 1.0 + p.shape * (radius * std::sin(wd * dt) / (wd * dt) - 1.0);
			else if (blown)
				b[k] *= radius * std::sin(wd * dt) / (wd * dt);
		}
		for (int k = newCount; k < count; ++k)
			horizontal[k] = previousHorizontal[k] = q[k] = q1[k] = 0.0;
		count = newCount;
		cluster = knobs.geom == GEOM_BELL && knobs.jingles != JingleNone;
		bells = cluster ? JingleCluster::of(knobs.jingles)->bells : 0;
		if (cluster)
			strikeBell(struckBell);
		setExtraDamping(extraDecay, 1.0 / sr);
		if (contactPointsEnabled)
			computeContactShapes(*topology, p, f0, kept);
		else
			contactCount = 0;
		if ((instrumentBridge || carried) && noteMap->jawari)
			jawari.configure(noteMap->jawari->upNeck(p.shorter), count, length, doublets, at_c, dt * dt / mass, dt);
		computeResidual(sr);
		// The vocal filter ends at F5. Coincident formants cannot be
		// extrapolated into a high-frequency bath of mechanical modes.
		// A jingle's partials are all there too, and what lips blow into a bore must travel it before it is heard.
		if (vocalSource || cluster || blown)
			residualAdmittance = 0.0;
		// Struck, a drum's head first moves as a mere mass: together its modes send F / M. Those above the bank send what
		// its own leave out.
		unsent = 0.0;
		headRadius = Drums::radius(p);
		if (headRadius > 0.0)
		{
			double sum = 0.0;
			for (int k = 0; k < count; ++k)
				sum += at_e[k] * at_p[k];
			unsent = std::clamp(1.0 - sum, 0.0, 1.0) / mass;
			residualAdmittance = 0.0;
		}
		// No unresolved in-band tail for a complete piano spectrum.
		if (piano && count + courseSize <= budget)
			residualAdmittance *= 1.0 - p.shape;
		if (!keepState)
			residualInput = residualOutput = unsentVelocity = 0.0;
		else
			unsentVelocity *= previousGain / outputGain; // heard as before too
		if (keepState)
			keepOutputContinuous(previousCount, before, dt, blown && centred ? 1.0 : previousGain / outputGain, // a bore with lips on it is heard through its bell
								 leaning && leansOnBody && noteMap->listen > HEARD_BY_BODY ? Heard::Push : headRadius > 0.0 && before.headRadius > 0.0 ? Heard::Acceleration : Heard::Speed);
	}

	void ResonatorBank::strikeBell(int index)
	{
		struckBell = index;
		if (!cluster)
			return;
		for (int k = 0; k < count; ++k)
			at_e[k] = index < 0 || bell[k] == index ? at_whole[k] : 0.0;
	}

	void ResonatorBank::computeResidual(double sampleRate)
	{
		const int span = std::min(RESIDUAL_DENSITY_MODES, heard);
		if (span < 2)
		{
			residualAdmittance = contactResidualAdmittance = 0.0;
			return;
		}
		const double topHz = omega[heard - 1] / (2.0 * PI);
		const double bandHz = (omega[heard - 1] - omega[heard - span]) / (2.0 * PI);
		double shape = 0.0;
		for (int k = heard - span; k < heard; ++k)
			shape += at_e[k] * at_e[k];
		shape /= span;
		const double density = bandHz > 0.0 ? (span - 1) / bandHz : 0.0;
		residualAdmittance = density * shape / (4.0 * mass);
		residualPole = std::exp(-2.0 * PI * topHz / sampleRate);

		// at the contact points, the same density through their own shapes
		double contactShape = 0.0;
		for (int g = 0; g < contactCount; ++g)
			for (int k = heard - span; k < heard; ++k)
				contactShape += at_c[g][k] * at_c[g][k];
		contactResidualAdmittance = contactCount > 0 ? density * contactShape / (span * contactCount * 4.0 * mass) : 0.0;
	}

	bool ResonatorBank::holdsAir(int geom) { return isAirColumn(geom) || geom == GEOM_VOCAL_TRACT; }

	void ResonatorBank::leap(int times, bool up, bool keepsDown)
	{
		if (!isAirColumn(builtGeom) || times < 2)
			return;
		const int step = builtGeom == GEOM_CLOSED_TUBE ? 2 : 1; // a closed tube has one harmonic in two
		for (int k = 0; k < count; ++k)
		{
			if (kin[k] >= NOBODY)
				continue;
			const int harmonic = 1 + step * kin[k];
			const bool goesOn = up ? harmonic % times == 0 : keepsDown;
			kin[k] = static_cast<short>(goesOn ? std::min(NOBODY, ((up ? harmonic / times : harmonic * times) - 1) / step) : NOBODY);
		}
		leaping = true;
		forgets = up || !keepsDown;
	}

	// What the new bank has no place for.
	void ResonatorBank::leaveBehind(const ModeBuffer &sorted, const int (&kept)[BANK_MODE_CAPACITY], int next, int previousCount, double gain, double step)
	{
		bool there[NOBODY + 1] = {};
		for (int k = 0; k < next; ++k)
			there[sorted.items[kept[k]].kin] = true;
		there[NOBODY] = false;
		for (int k = 0; k < previousCount; ++k)
			if (!there[kin[k]] && (q[k] != 0.0 || q1[k] != 0.0))
			{
				// What is left of a register rings. A mode that has climbed out of the band was not: far over what plays it, it leaned on it, and
				// let go from there it would ring ten times as loud. Only its speed goes on.
				const double leant = leaping ? 0.0 : q[k];
				tail.take({a1[k], a2[k], q[k] - leant, q1[k] - leant, gain * at_p_cur[k], forgets ? 0.0 : gain * at_e[k], gain * at_v[k]}, step);
			}
	}

	void ResonatorBank::followKin(const ModeBuffer &sorted, const int (&kept)[BANK_MODE_CAPACITY], int next, int &previousCount, Turn &before)
	{
		bool same = true;
		for (int k = 0; k < next; ++k)
		{
			const auto &mode = sorted.items[kept[k]];
			same &= k >= previousCount || (kin[k] == mode.kin && half[k] == mode.half);
		}
		if (!same)
		{
			// Where each vibration was in the bank: whole, then its two halves.
			constexpr int NOWHERE = -1, PLACES = NOBODY + 1;
			short was[PLACES][3];
			std::fill_n(&was[0][0], PLACES * 3, static_cast<short>(NOWHERE));
			for (int k = 0; k < previousCount; ++k)
				was[kin[k]][half[k]] = static_cast<short>(k);
			struct Motion
			{
				double q, q1, across, acrossBefore, at_p, at_e, reaction, omega;
			};
			Motion moved[BANK_MODE_CAPACITY];
			for (int k = 0; k < next; ++k)
			{
				const auto &mode = sorted.items[kept[k]];
				const auto *from = was[mode.kin];
				const auto read = [&](int j, double share) { return Motion{share * q[j], share * q1[j], share * horizontal[j], share * previousHorizontal[j], at_p_cur[j], at_e[j], before.reaction[j], before.omega[j]}; };
				if (from[mode.half] != NOWHERE)
					moved[k] = read(from[mode.half], 1.0);
				else if (mode.half != 0 && from[0] != NOWHERE) // it splits: each half takes its share of the motion, and of the sound
				{
					moved[k] = read(from[0], 1.0 / SQRT2);
					moved[k].at_p /= SQRT2;
					moved[k].at_e /= SQRT2;
				}
				else if (mode.half == 0 && from[1] != NOWHERE && from[2] != NOWHERE)
				{
					moved[k] = read(from[1], 1.0 / SQRT2);
					const auto other = read(from[2], 1.0 / SQRT2);
					moved[k].q += other.q;
					moved[k].q1 += other.q1;
					moved[k].across += other.across;
					moved[k].acrossBefore += other.acrossBefore;
					moved[k].at_p *= SQRT2;
					moved[k].at_e *= SQRT2;
				}
				else
					moved[k] = {0.0, 0.0, 0.0, 0.0, mode.at_p, pressureDriven ? mode.at_v : mode.at_e, 0.0, 0.0};
			}
			// The same swing, seen from a pipe whose open end answers the other way round: the sound goes on, the breath turns with it.
			for (int k = 0; leaping && k < next; ++k)
				if (moved[k].at_p * sorted.items[kept[k]].at_p < 0.0)
					for (double *each : {&moved[k].q, &moved[k].q1, &moved[k].at_p})
						*each = -*each;
			for (int k = 0; k < next; ++k)
			{
				q[k] = moved[k].q;
				q1[k] = moved[k].q1;
				horizontal[k] = moved[k].across;
				previousHorizontal[k] = moved[k].acrossBefore;
				at_p_cur[k] = moved[k].at_p;
				at_e[k] = moved[k].at_e;
				before.reaction[k] = moved[k].reaction;
				before.omega[k] = moved[k].omega;
			}
			previousCount = next;
		}
		for (int k = 0; k < next; ++k)
		{
			const auto &mode = sorted.items[kept[k]];
			kin[k] = static_cast<short>(mode.kin);
			half[k] = static_cast<short>(mode.half);
		}
	}

	// A body changed while it rings (material, size, tension, an LFO...): each mode goes on from the point of its swing where
	// it was, with the velocity it gives the output. The sound changes colour without a jump; the new body's own level comes
	// with the next strike. The output is outputGain x velocity (`gainRatio`: the previous gain against the new one). The air of
	// a bore whose walls move keeps its own velocity instead: its pressure leans on the lips, and what leaves the bell is its
	// acceleration.
	// A string heard through its body keeps the force each mode puts on the bridge instead, and the head of a drum its
	// acceleration, which the air carries: that is what sounds.
	// Over its last step a mode swinging as A cos(phi) went by 2 A sin(theta / 2) sin(phi) around A cos(theta / 2) cos(phi): the way
	// it went is its velocity, the last one heard, where it was is its force, and the tangent of theta / 2 links the two.
	// Finer steps have their middle later.
	void ResonatorBank::keepOutputContinuous(int previousCount, const Turn &before, double step, double gainRatio, Heard heard)
	{
		if (heard == Heard::Acceleration)
			speedShift -= gainRatio * heardSpeed(before.step);
		for (int k = 0; k < std::min(previousCount, count); ++k)
		{
			const bool byForce = heard == Heard::Push && before.reaction[k] != 0.0 && reaction[k] != 0.0;
			const double same = byForce ? before.reaction[k] / reaction[k] : heard == Heard::Acceleration ? gainRatio * before.headRadius / headRadius : gainRatio;
			if (before.omega[k] == 0.0 || (same == 1.0 && omega[k] == before.omega[k] && step == before.step))
				continue; // it was not there, or nothing has changed for it
			const double half = 0.5 * omega[k] * step, wasHalf = 0.5 * before.omega[k] * before.step;
			const double wasSlope = std::tan(wasHalf), stiffer = std::tan(half) / wasSlope;
			const double quicker = std::sin(half) * before.step / (std::sin(wasHalf) * step); // its speed for the same swing
			const double around = byForce ? same : heard == Heard::Acceleration ? same / (quicker * quicker) : same * step / (before.step * stiffer);
			const double moved = around * stiffer, later = step == before.step ? 0.0 : 0.5 * before.omega[k] * (before.step - step);
			const double ahead = std::cos(later), turned = std::sin(later);
			const auto follow = [&](double &now, double &previous)
			{
				const double wasWay = 0.5 * (now - previous), wasMiddle = 0.5 * (now + previous);
				const double way = moved * (ahead * wasWay - turned * wasSlope * wasMiddle), middle = around * (ahead * wasMiddle + turned / wasSlope * wasWay);
				now = middle + way;
				previous = middle - way;
			};
			follow(q[k], q1[k]);
			follow(horizontal[k], previousHorizontal[k]);
		}
		if (heard == Heard::Acceleration)
			speedShift += heardSpeed(step);
	}

	double ResonatorBank::heardSpeed(double step) const
	{
		const auto &kernels = ModalKernels::get();
		return outputGain * (kernels.dot(count, at_p_cur, q) - kernels.dot(count, at_p_cur, q1)) / step;
	}

	bool ResonatorBank::undamped() const
	{
		return keyIndex >= 0 && keyIndex + instrument::piano::FIRST_NOTE > damper::LAST_DAMPED;
	}

	void ResonatorBank::acceptMotion(int order, double x, double v, double dt)
	{
		const double scale = dt / (2.0 * std::sqrt(mass * courseSize));
		for (int k = order * courseSize; k < (order + 1) * courseSize && k < terminationCount; ++k)
		{
			const double angle = omega[k] * dt * 0.5;
			const double position = scale * x / std::sin(angle);
			const double speed = scale * v / std::cos(angle);
			q[k] += position + speed;
			q1[k] += position - speed;
		}
	}

	double ResonatorBank::bridgeForce() const
	{
		const auto &kernels = ModalKernels::get();
		return grip * (kernels.dot(terminationCount, reaction, q) + kernels.dot(terminationCount, reaction, q1));
	}

	void ResonatorBank::moveBridge(double distance)
	{
		ModalKernels::get().shift(terminationCount, motion, grip * distance, q, q1);
	}

	void ResonatorBank::soften(double by)
	{
		for (double *motions : {q, q1, horizontal, previousHorizontal})
			for (int k = 0; k < count; ++k)
				motions[k] *= by;
	}

	double ResonatorBank::transverseEnergy(double dt) const
	{
		double sum = 0.0;
		dt /= steps;
		for (int k = 0; k < count; ++k)
		{
			const double angle = omega[k] * dt * 0.5;
			const double x = std::sin(angle) * (q[k] + q1[k]);
			const double y = std::cos(angle) * (q[k] - q1[k]);
			sum += x * x + y * y;
		}
		return 0.5 * mass * sum / (dt * dt) + jawari.storedEnergy(count, q, q1);
	}

	double ResonatorBank::couplingDisplacement() const { return ModalKernels::get().dot(count, at_p_cur, q); }

	double ResonatorBank::volumeDisplacement() const { return surfaceArea * airSqueeze(); }

	double ResonatorBank::airSqueeze() const { return ModalKernels::get().dot(count, at_v, q) + tail.squeezed() / tailUnit(); }

	double ResonatorBank::shine(ModuleLight &light, double dt, const SoundPath &path, bool pushes) const
	{
		double whole = 0.0;
		for (int k = 0; k < count; ++k)
		{
			const double hz = omega[k] / (2.0 * PI), speed = std::hypot((q[k] - q1[k]) * steps / dt, omega[k] * q[k]);
			const double taken = outputGain * at_p_cur[k] * (pushes ? omega[k] / PUSHING_FROM : 1.0) * speed;
			const double push = k < terminationCount ? 2.0 * reaction[k] * speed / omega[k] : 0.0;
			if (const double power = path.power(hz, taken, push); power > UNSEEN)
			{
				light.add(hz, power, k / (courseSize * halves));
				whole += power;
			}
		}
		return whole;
	}

	double ResonatorBank::lipResonance(bool overblow, double fallback) const
	{
		if (!count)
			return fallback;
		if (overblow)
			for (int k = 1; k < count; ++k)
				if (omega[k] > omega[0] * LIPS_MIN_MODE_RATIO)
					return omega[k] / (2.0 * PI);
		return omega[0] / (2.0 * PI);
	}

	// q_next = a1 q - a2 q1 + b at_e F: the free part gives the free velocity, b at_e^2 / dt the admittance.
	DrivePoint ResonatorBank::drivePoint(double dt, double couplingForce) const
	{
		DrivePoint point;
		if (courseSize == 1)
		{
			const auto felt = ModalKernels::get().look({count, steps, a1, a2, b, damperRadius, at_e, q, q1, at_p_cur, couplingForce});
			point.displacement = felt.displacement;
			// Over the two samples around this one, a force gives the modes exactly the work it does: lips and a bore that lean
			// hard on each other never make energy between them.
			const double share = centred ? 0.5 : 1.0;
			point.freeVelocity = share * (felt.moved + (centred ? felt.came * steps : 0.0)) / dt + tail.felt() / tailUnit();
			point.admittance = share * felt.yields / dt;
			return point;
		}
		for (int k = 0; k < count; k += courseSize)
		{
			double free = 0.0, sum = 0.0, compliance = 0.0;
			for (int j = k; j < k + courseSize; ++j)
			{
				const auto [next, given] = ahead(j, b[j] * at_p_cur[j] * couplingForce);
				free += next - q[j];
				sum += next - damperRadius[j] * damperRadius[j] * q1[j];
				compliance += given;
				point.displacement += at_e[j] * q[j];
			}
			const double feedback = courseSize * projection[k / courseSize];
			point.freeVelocity += at_e[k] * (free - feedback * sum);
			point.admittance += at_e[k] * at_e[k] * compliance * (1.0 - feedback);
		}
		point.freeVelocity /= dt;
		point.admittance /= dt;
		return point;
	}

	// Same step as tick (q_next = free + b (at_e Fe + at_p Fc + sum at_c Fg)), read at the contact points and at
	// the drive point, Fe and Fg left to solve.
	ContactPoints ResonatorBank::contactPoints(double couplingForce, double dt) const
	{
		ContactPoints points;
		points.count = contactCount;
		// Each point also yields through the modes above the bank, a resistance (residual admittance) the
		// high-passed force drives: it bounds how hard a contact can hit the head.
		const double residualStep = dt * contactResidualAdmittance;
		for (int g = 0; g < contactCount; ++g)
		{
			points.displacement[g] = contactResidual[g].displacement;
			points.freeDisplacement[g] = contactResidual[g].displacement + residualStep * residualPole * (contactResidual[g].output - contactResidual[g].input);
			points.compliance[g][g] = residualStep * residualPole;
		}
		for (int k = 0; k < count; ++k)
		{
			const double next = freeDisplacement(k) + b[k] * at_p_cur[k] * couplingForce;
			points.driveFreeDisplacement += at_e[k] * next;
			points.driveCompliance += at_e[k] * at_e[k] * b[k];
			for (int g = 0; g < contactCount; ++g)
			{
				points.driveContactCompliance[g] += at_e[k] * at_c[g][k] * b[k];
				points.displacement[g] += at_c[g][k] * q[k];
				points.freeDisplacement[g] += at_c[g][k] * next;
				for (int h = 0; h <= g; ++h)
					points.compliance[g][h] += at_c[g][k] * at_c[h][k] * b[k];
			}
		}
		for (int g = 0; g < contactCount; ++g)
			for (int h = 0; h < g; ++h)
				points.compliance[h][g] = points.compliance[g][h];
		return points;
	}

	double ResonatorBank::fundamentalStiffness() const
	{
		if (count == 0)
			return 0.0;
		const double w = 2.0 * PI * lowestFrequency;
		return mass * w * w;
	}

	// Both transverse planes have identical poles for fixed isotropic supports.
	// Keep displacement histories independent. Accumulate displacement differences
	// before converting to velocity so the inner loop has no division.
	double ResonatorBank::tickPlane(double *now, double *previous, double force, double dt) const
	{
		double sum = 0.0;
		for (int k = 0; k < count; ++k)
		{
			const double old = now[k];
			double next = damperRadius[k] * (a1[k] * old - damperRadius[k] * a2[k] * previous[k]);
			if (force != 0.0)
				next += b[k] * (at_e[k] * force);
			sum += at_p_cur[k] * (next - old);
			previous[k] = old;
			now[k] = next;
		}
		return sum / dt;
	}

	template <int Size>
	double ResonatorBank::tickCourse(double *now, double *previous, double force, double coupling, double dt, bool smooth)
	{
		double sum = 0.0;
		for (int k = 0; k < count; k += Size)
		{
			const double drive = at_e[k] * force + at_p_cur[k] * coupling;
			const double delta = PianoUnison::step<Size>(now + k, previous + k, a1 + k, a2 + k,
														b + k, drive, damperRadius[k], projection[k / Size]);
			if (smooth && !steadyPickup)
				for (int j = k; j < k + Size; ++j)
					at_p_cur[j] += PICKUP_SMOOTHING * (at_p[j] - at_p_cur[j]);
			sum += at_p_cur[k] * delta;
		}
		return sum / dt;
	}

	double ResonatorBank::tickHorizontal(double force, double dt)
	{
		if (courseSize == 2)
			return tickCourse<2>(horizontal, previousHorizontal, force, 0.0, dt, false) * outputGain;
		if (courseSize == 3)
			return tickCourse<3>(horizontal, previousHorizontal, force, 0.0, dt, false) * outputGain;
		return piano ? tickPlane(horizontal, previousHorizontal, force, dt) * outputGain : 0.0;
	}

	double ResonatorBank::tick(double exciterForce, double couplingForce, double dt, const double *contactForces)
	{
		if (count == 0)
			return 0.0;

		const int contacts = contactForces != nullptr ? contactCount : 0;

		double v_p = 0.0;
		if (courseSize == 2)
			v_p = tickCourse<2>(q, q1, exciterForce, couplingForce, dt, true);
		else if (courseSize == 3)
			v_p = tickCourse<3>(q, q1, exciterForce, couplingForce, dt, true);
		else if (piano && steadyPickup && couplingForce == 0.0 && !jawari.active())
			v_p = tickPlane(q, q1, exciterForce, dt);
		else
		{
			bridgePush = 0.0; // that of the last sample was for the bridge, or lost if the string had left it
			for (int s = 0; s < steps; ++s)
				v_p += advance(exciterForce, couplingForce, dt, contactForces, contacts);
			aside = 0.0;
			if (headRadius > 0.0 && !steadyPickup)
			{
				const auto &kernels = ModalKernels::get();
				const double left = kernels.dot(count, at_p, q) - kernels.dot(count, at_p, q1) - kernels.dot(count, at_p_cur, q) + kernels.dot(count, at_p_cur, q1);
				speedShift += outputGain * PICKUP_SMOOTHING / (1.0 - PICKUP_SMOOTHING) * left / dt; // how far they have just gone, at that speed
			}
		}

		// The forces, above the bank's top mode, through the residual admittance.
		const double drive = exciterForce + couplingForce;
		residualOutput = residualPole * (residualOutput + drive - residualInput);
		residualInput = drive;
		v_p += residualOutput * residualAdmittance;
		if (unsent > 0.0)
		{
			unsentVelocity = residualPole * (unsentVelocity + dt * unsent * residualOutput);
			v_p += unsentVelocity;
		}
		// each contact point through its own (the high modes under distant points ring independently)
		for (int g = 0; g < contacts; ++g)
		{
			auto &r = contactResidual[g];
			r.output = residualPole * (r.output + contactForces[g] - r.input);
			r.input = contactForces[g];
			r.displacement += dt * contactResidualAdmittance * r.output;
			v_p += r.output * contactResidualAdmittance;
		}

		tail.step();
		return (v_p + tail.heard() / tailUnit()) * outputGain;
	}

	// One step of every mode under forces that last the whole sample (dt): what it adds to the velocity heard over it.
	double ResonatorBank::advance(double exciterForce, double couplingForce, double dt, const double *contactForces, int contacts)
	{
		const auto &kernels = ModalKernels::get();
		double previous[JIVA_MODE_CAPACITY], extra[BANK_MODE_CAPACITY];
		if (jawari.active())
			std::copy_n(q1, count, previous);
		const bool driven = contacts > 0 || aside != 0.0;
		if (driven)
		{
			std::fill_n(extra, count, 0.0);
			for (int g = 0; g < contacts; ++g)
				for (int k = 0; k < count; ++k)
					extra[k] += at_c[g][k] * contactForces[g];
			for (int k = 0; aside != 0.0 && k < std::min(count, MODES_PER_MODULE); ++k)
				extra[k] -= at_s[k] * aside;
		}
		double v_p = kernels.step({count, a1, a2, b, damperRadius, at_e, at_p, driven ? extra : nullptr, q, q1, at_p_cur,
								   exciterForce, couplingForce, PICKUP_SMOOTHING}) / dt;
		if (slides)
			for (int k = 0; k < count; ++k)
				at_e[k] += PICKUP_SMOOTHING * (at_e_to[k] - at_e[k]); // lips, or a reed, that slide along the body
		if (jawari.active())
		{
			double carried = 0.0;
			v_p += jawari.project(count, at_c, previous, q, at_p_cur, motion, leansOnBody ? &carried : nullptr) / dt;
			bridgePush -= mass * carried * steps / dt;
		}
		return v_p;
	}

	// Next displacement of mode k without new force: a damped radius r becomes r * damperRadius.
	double ResonatorBank::freeDisplacement(int k) const
	{
		return damperRadius[k] * (a1[k] * q[k] - damperRadius[k] * a2[k] * q1[k]);
	}

	ResonatorBank::Ahead ResonatorBank::ahead(int k, double push) const
	{
		Ahead out{freeDisplacement(k) + push, b[k]};
		double before = q[k], givenBefore = 0.0;
		for (int s = 1; s < steps; ++s)
		{
			const double turn = damperRadius[k] * a1[k], loss = damperRadius[k] * damperRadius[k] * a2[k];
			before = std::exchange(out.next, turn * out.next - loss * before + push);
			givenBefore = std::exchange(out.given, turn * out.given - loss * givenBefore + b[k]);
		}
		return out;
	}

	void ResonatorBank::setExtraDamping(double decayPerSecond, double dt)
	{
		extraDecay = decayPerSecond;
		dt /= steps;
		if (!pad || decayPerSecond == 0.0)
		{
			std::fill_n(damperRadius, count, std::exp(-decayPerSecond * dt));
			return;
		}
		for (int k = 0; k < count; k += courseSize)
		{
			const double overlap = undamped() ? 0.0 : pad[k / courseSize];
			const double rate = decayPerSecond * (1.0 + amount * (overlap - 1.0));
			std::fill_n(damperRadius + k, courseSize, std::exp(-rate * dt));
		}
	}
}
