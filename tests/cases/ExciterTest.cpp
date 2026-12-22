// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/ExciterTest.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include "core/topologies/VocalTractTopology.h"
#include "core/player/Articulators.h"
#include "core/exciters/ContactModel.h"
#include "core/exciters/LipsExciter.h"
#include "core/exciters/StrikePulse.h"
#include "core/DidjRadiation.h"
#include <cstdio>
#include <vector>
#include "core/CoreConstants.hpp"
#include "core/MaterialLibrary.h"
#include "core/ResonatorBank.h"
#include "core/FluteConstants.hpp"
#include "core/exciters/ExciterRack.h"
#include "core/player/BreathConstants.hpp"
#include "core/player/Physiques.hpp"
#include "core/player/Player.h"
#include "core/player/SingerAirways.h"
#include "models/ExciterType.hpp"
#include "support/BandEnergy.h"
#include "support/OfflineRenderer.h"
#include "support/PitchDetector.h"
#include "support/PresetSound.h"

namespace grmtest
{
	namespace
	{
		struct Note
		{
			int geom;
			int material;
			int exciter;
			double frequency;
			double holdSeconds;
			double totalSeconds;
			double shape = 0.0;
			double size = 0.65;
			double loss = 5e-4;
			double thickness = 0.0;
			double tension = 80.0;
		};

		instrument::BodyModuleParams bodyOf(const Note &n)
		{
			instrument::BodyModuleParams p;
			p.geom = n.geom;
			p.exciter = n.exciter;
			p.material = n.material;
			p.shape = n.shape;
			p.size = n.size;
			p.thickness = n.thickness > 0.0 ? n.thickness : ((n.geom == instrument::GEOM_OPEN_TUBE || n.geom == instrument::GEOM_CLOSED_TUBE) ? 0.008 : 0.001);
			p.loss = n.loss;
			p.tension = n.tension;
			const auto &m = instrument::MaterialLibrary::get(p.material);
			p.density = m.density;
			p.young = m.young;
			p.poisson = m.poisson;
			return p;
		}

		// Plays one note on one body; returns the listening-point output.
		std::vector<double> play(const Note &n, double sampleRate)
		{
			const auto p = bodyOf(n);
			instrument::ResonatorBank bank;
			bank.setup(p, n.frequency, sampleRate, false);

			instrument::ExcitationContext c;
			c.sampleRate = sampleRate;
			c.frequency = n.frequency;
			c.velocity = 0.9;
			c.force = p.force;
			c.hardness = p.hardness;
			c.modalMass = bank.getMass();
			c.damping = bank.getLowestDamping();
			c.coupling = bank.getLowestDriveCoupling();
			c.vocal = p.vocal;
			c.drivenByFlow = instrument::VocalTractTopology::sung(p);
			if (n.exciter == instrument::ExciterVoice)
				c.mouth = instrument::Articulators::settled(p, n.frequency); // the folds lean on the air of the mouth

			instrument::ExciterRack rack;
			rack.noteOn(n.exciter, c);

			const double dt = 1.0 / sampleRate;
			const int total = static_cast<int>(n.totalSeconds * sampleRate);
			const int hold = static_cast<int>(n.holdSeconds * sampleRate);
			std::vector<double> out(static_cast<size_t>(total));
			for (int i = 0; i < total; ++i)
			{
				if (i == hold)
					rack.noteOff();
				out[static_cast<size_t>(i)] = bank.tick(rack.next(bank.drivePoint(dt)), 0.0, dt);
			}
			return out;
		}

		std::vector<double> slice(const std::vector<double> &x, double sampleRate, double from, double to)
		{
			const auto a = static_cast<size_t>(from * sampleRate), b = std::min(x.size(), static_cast<size_t>(to * sampleRate));
			return std::vector<double>(x.begin() + static_cast<long>(a), x.begin() + static_cast<long>(b));
		}

		double rmsDb(const std::vector<double> &x)
		{
			double e = 0.0;
			for (double v : x)
				e += v * v;
			return 10.0 * std::log10(e / std::max<size_t>(1, x.size()) + 1e-30);
		}

		// Energy (dB) of x in [lo, hi] Hz by a direct DFT on a coarse grid.
		double bandDb(const std::vector<double> &x, double sampleRate, double lo, double hi)
		{
			double e = 0.0;
			for (double f = lo; f <= hi; f += 10.0)
			{
				double re = 0.0, im = 0.0;
				for (size_t i = 0; i < x.size(); ++i)
				{
					re += x[i] * std::cos(2.0 * instrument::PI * f * i / sampleRate);
					im -= x[i] * std::sin(2.0 * instrument::PI * f * i / sampleRate);
				}
				e += re * re + im * im;
			}
			return 10.0 * std::log10(e + 1e-30);
		}

		double centroid(const std::vector<double> &x, double sampleRate)
		{
			double weighted = 0.0, total = 0.0;
			for (double f = 50.0; f <= 5000.0; f += 25.0)
			{
				double re = 0.0, im = 0.0;
				for (size_t i = 0; i < x.size(); ++i)
				{
					re += x[i] * std::cos(2.0 * instrument::PI * f * i / sampleRate);
					im -= x[i] * std::sin(2.0 * instrument::PI * f * i / sampleRate);
				}
				const double p = re * re + im * im;
				weighted += f * p;
				total += p;
			}
			return weighted / (total + 1e-30);
		}

		bool expect(bool condition, const char *format, double a, double b = 0.0, double c = 0.0)
		{
			std::printf("[%s] ", condition ? "PASS" : "FAIL");
			std::printf(format, a, b, c);
			std::printf("\n");
			return condition;
		}

		// A released body may ring on freely; the exciter must have stopped driving it.
		constexpr double MIN_RELEASE_DROP_DB = 20.0;

		// A self-sustained exciter: speaks at the body's pitch while held, stops driving after release.
		bool sustains(const char *label, const Note &n, double pitchTolerance)
		{
			constexpr double SR = 48000.0;
			const auto out = play(n, SR);
			const auto held = slice(out, SR, n.holdSeconds - 0.5, n.holdSeconds);
			const auto after = slice(out, SR, n.totalSeconds - 0.3, n.totalSeconds);
			const double pitch = PitchDetector::detect(held, SR, n.frequency);
			const double sustain = rmsDb(held);
			const double decay = sustain - rmsDb(after);
			std::printf("      %s: sustain %.1f dB, pitch %.1f Hz (body %.1f Hz), %.1f dB down after release\n", label, sustain, pitch, n.frequency, decay);
			return std::isfinite(sustain) && sustain > -200.0 && std::abs(pitch / n.frequency - 1.0) <= pitchTolerance && decay >= MIN_RELEASE_DROP_DB;
		}
		// DFT of the driving-point impulse response in MPa s/m^3.
		double tractMagnitude(double rate, double vowel, double hz)
		{
			using namespace instrument;
			LipTract tract;
			tract.tune(vowel, rate, true);
			std::complex<double> z{};
			for (int i = 0; i < rate / 10; ++i)
			{
				// Cancel the bilinear inertance pole at Nyquist, then divide out the probe.
				const double flow = i < 2 ? 1.0 : 0.0;
				const double p = tract.history() + tract.impedance() * flow;
				tract.advance(flow);
				z += p * std::polar(1.0, -2.0 * PI * hz * i / rate);
			}
			return std::abs(z) / (2.0 * std::cos(PI * hz / rate)) * LIPS_LUNG_RESISTANCE / (1e6 * LIPS_TRACT_GAIN);
		}

		bool cheekBreath()
		{
			using namespace instrument;
			ExcitationContext c;
			c.frequency = c.lipFrequency = DIDJ_DRONE_HZ;
			c.force = PARAM_FORCE_MAX;
			c.lips.didgeridoo = c.lips.phonation = true;
			c.lips.call = 1.0;
			LipsExciter voice;
			voice.noteOn(c);
			double held = 0.0, resumed = 0.0;
			for (int i = 0; i < c.sampleRate; ++i)
			{
				if (i == static_cast<int>(c.sampleRate / 4))
				{
					c.lips.nose = true;
					voice.update(c);
				}
				const double sample = voice.next({});
				if (!std::isfinite(sample))
					return false;
				if (i > 0.30 * c.sampleRate && i < 0.40 * c.sampleRate)
					held += sample * sample;
				if (i > 0.80 * c.sampleRate && i < 0.90 * c.sampleRate)
					resumed += sample * sample;
			}
			return expect(held > 0.0 && resumed > held, "cheek reservoir maintains flow then recovers %.6g / %.6g", held, resumed);
		}

		// One breath does not last for ever in a flute, a reed or a didgeridoo. The player stops for another, or lets the
		// cheeks blow while the nose draws: then the sound never stops.
		// Circular breathing goes with the music: every sniff ends as a bar begins, and it is heard.
		bool breathsInTime()
		{
			using namespace instrument;
			constexpr double RATE = 48000.0, SECONDS = 24.0;
			constexpr int CONTROL = 32;
			bool pass = true;
			for (const auto &[bpm, beats] : {std::pair{140.0, 4.0}, std::pair{120.0, 4.0}, std::pair{90.0, 3.0}, std::pair{60.0, 4.0}, std::pair{45.0, 4.0}})
			{
				ExcitationContext c;
				c.sampleRate = RATE;
				c.frequency = c.lipFrequency = DIDJ_DRONE_HZ;
				c.breathing = CircularBreath;
				c.lips.didgeridoo = c.lips.phonation = true;
				const double beat = SECONDS_PER_MINUTE / bpm;
				c.bars.beats = beats;
				c.bars.seconds = beats * beat;
				LipsExciter lips;
				lips.noteOn(c);
				int sniffs = 0;
				double off = 0.0, energy = 0.0, heard = 0.0;
				bool before = false;
				for (int i = 0; i < static_cast<int>(SECONDS * RATE); ++i)
				{
					const double now = i / RATE;
					if (i % CONTROL == 0)
					{
						c.bars.bars = now / c.bars.seconds;
						lips.update(c);
					}
					lips.next({});
					const double nose = lips.nasalSound();
					const bool sounds = nose != 0.0;
					energy += nose * nose;
					heard += sounds;
					sniffs += sounds && !before;
					if (before && !sounds)
						off = std::max(off, std::abs(std::remainder(now, beat)));
					before = sounds;
				}
				const double level = 20.0 * std::log10(std::sqrt(energy / std::max(heard, 1.0)) / 2e-5);
				std::printf("  %.0f BPM, %.0f beats a bar: ", bpm, beats);
				pass &= expect(sniffs >= 4 && off < 0.2 && level > 50.0 && level < 95.0,
					"%.0f sniffs in 24 s, over at most %.2f s away from a beat, %.0f dB SPL", sniffs, off, level);
			}
			return pass;
		}

		// The lungs are a volume: what is blown empties them, and sniffs bring it back. Nothing else says how often they come.
		bool sniffsRefill()
		{
			using namespace instrument;
			constexpr double RATE = 48000.0, SECONDS = 60.0, GESTURE = 0.2;
			constexpr int CONTROL = 32;
			bool pass = true;
			for (const double bpm : {60.0, 120.0})
			{
				const double bar = 4.0 * SECONDS_PER_MINUTE / bpm;
				double before = 0.0;
				for (const double effort : {0.0, 0.5, 1.0})
				{
					const auto between = [effort](double low, double high) { return low * std::pow(high / low, effort); };
					const double flow = between(DIDJ_FLOW_LOW, DIDJ_FLOW_HIGH);
					Player player{EXCITER_NOISE_SEED};
					player.take(0, breath::FULL, RATE);
					player.blow(between(DIDJ_PRESSURE_LOW, DIDJ_PRESSURE_HIGH), flow);
					int sniffs = 0;
					double drawing = 0.0, inhaled = 0.0, blown = 0.0, emptiest = 1.0, off = 0.0;
					bool drew = false;
					for (int i = 0; i < static_cast<int>(SECONDS * RATE); ++i)
					{
						if (i % CONTROL == 0)
							player.breathe(CircularBreath, {bar, i / RATE / bar, 4.0});
						blown += 1000.0 * flow * std::sqrt(player.blown()) / RATE;
						const bool now = player.chest().sniffing();
						drawing += now ? 1.0 / RATE : 0.0;
						inhaled += player.chest().drawn() / RATE;
						sniffs += now && !drew;
						if (drew && !now)
						{
							const double beats = 4.0 * i / RATE / bar;
							off = std::max(off, std::abs(beats - std::round(beats)) * bar / 4.0);
						}
						drew = now;
						emptiest = std::min(emptiest, player.chest().air());
					}
					const double drawn = 1000.0 * (inhaled + (breath::FULL - player.chest().air()) * physique::PEOPLE[0].vitalCapacity);
					std::printf("  %.0f BPM, %.2f l/s: %d sniffs a minute of %.2f s\n", bpm, 1000.0 * flow, sniffs, drawing / std::max(1, sniffs));
					pass &= expect(std::abs(drawn / blown - 1.0) < 0.02 && emptiest > 0.3 && off < 0.05 && sniffs >= before,
						"%.1f litres blown, %.1f drawn back or taken from the reserve, never under %.0f %% of the lungs", blown, drawn, 100.0 * emptiest);
					if (effort == 1.0)
						pass &= expect(sniffs > before, "blowing harder takes more sniffs, %.0f instead of %.0f", sniffs, before);
					before = sniffs;
				}
			}
			Player player{EXCITER_NOISE_SEED};
			player.take(0, breath::FULL, RATE);
			player.breathe(RunsOut);
			player.blow(DIDJ_PRESSURE_LOW, DIDJ_FLOW_HIGH);
			for (int i = 0; i < static_cast<int>(3.0 * RATE); ++i)
				player.blown();
			const double spent = player.chest().air();
			double inhaled = 0.0;
			for (int i = 0; i < static_cast<int>(GESTURE * RATE); ++i)
				{
				player.blown(true);
				inhaled += player.chest().drawn() / RATE;
			}
			const double gained = (player.chest().air() - spent) * physique::PEOPLE[0].vitalCapacity;
			for (int who : {SingerMan, SingerWoman})
			{
				ChestMuscles muscles;
				NasalValve valve;
				muscles.tune(physique::PEOPLE[who]);
				valve.tune(who);
				std::printf("  person %d: the diaphragm pulls %.0f Pa empty, %.0f full, the belly pushes %.0f and %.0f; hardest sniff %.0f l/min\n", who,
					muscles.inwards(0.1), muscles.inwards(0.9), muscles.outwards(0.1), muscles.outwards(0.9), 6e4 * valve.flow(muscles.inwards(0.1)));
			}
			return pass & expect(gained > 1e-4 && std::abs(gained / inhaled - 1.0) < 0.01, "a sniff asked by a gesture brings %.2f litres into the lungs", 1000.0 * gained);
		}

		// A sniff gathers speed and slows down, the nose changes shape under it, and no two sniffs are alike.
		bool sniffsLive()
		{
			using namespace instrument;
			constexpr double RATE = 48000.0, BAR = 2.0, SECONDS = 60.0;
			Player player{EXCITER_NOISE_SEED};
			player.take(0, breath::FULL, RATE);
			player.blow(DIDJ_PRESSURE_LOW, 1.7 * DIDJ_FLOW_LOW);
			std::vector<double> heard, volumes, levels;
			double drawn = 0.0, edges = 0.0, middle = 0.0, last = 0.0;
			for (int i = 0; i < static_cast<int>(SECONDS * RATE); ++i)
			{
				if (i % 32 == 0)
					player.breathe(CircularBreath, {BAR, i / RATE / BAR});
				player.blown();
				if (player.chest().sniffing())
				{
					heard.push_back(player.sniff());
					drawn += player.chest().drawn() / RATE;
				}
				else if (!heard.empty())
				{
					const std::size_t fifth = heard.size() / 5;
					for (std::size_t n = 0; n < heard.size(); ++n)
					{
						const double energy = heard[n] * heard[n];
						if (n < fifth || n >= 4 * fifth)
							edges += energy;
						else if (n >= 2 * fifth && n < 3 * fifth)
							middle += energy;
					}
					levels.push_back(10.0 * std::log10(middle - last));
					last = middle;
					volumes.push_back(1000.0 * drawn);
					heard.clear();
					drawn = 0.0;
				}
			}
			double mean = 0.0, spread = 0.0;
			for (double v : volumes)
				mean += v / volumes.size();
			for (double v : volumes)
				spread += (v - mean) * (v - mean) / volumes.size();
			std::sort(levels.begin(), levels.end());
			const double surprise = levels.back() - levels[levels.size() / 2];
			const auto &nose = SingerAirways::get();
			const double bell = 10.0 * std::log10(2.0 * middle / edges), varies = std::sqrt(spread) / mean;
			const double open = nose.nose(0, 1.0).hz[0], pinched = nose.nose(0, 0.6).hz[0];
			bool pass = expect(bell > 10.0 && varies > 0.1 && varies < 0.5, "a sniff is %.0f dB louder halfway than at its ends, its volume varies by %.0f %%", bell, 100.0 * varies);
			pass &= expect(surprise < 4.0, "the loudest sniff is %.1f dB over the usual one", surprise);
			return pass & expect(std::abs(pinched / open - 1.0) > 0.03, "wings sucked in move the first resonance of the nose from %.0f to %.0f Hz", open, pinched);
		}

		bool playersBreathe()
		{
			using namespace instrument;
			constexpr double SECONDS = 90.0, RATE = 48000.0, SLICE = 0.05;
			bool pass = true;
			const auto silences = [&](Exciter &exciter, const FluteSpec *flute, Breathing habit)
			{
				ExcitationContext c;
				c.sampleRate = RATE;
				c.frequency = c.lipFrequency = flute != nullptr ? 440.0 : DIDJ_DRONE_HZ;
				c.flute = flute;
				c.breathing = habit;
				c.lips.didgeridoo = c.lips.phonation = true;
				exciter.noteOn(c);
				int silent = 0, breaths = 0;
				bool quiet = false;
				double energy = 0.0, usual = 0.0;
				const int slice = static_cast<int>(SLICE * RATE), slices = static_cast<int>(SECONDS / SLICE);
				for (int i = 0; i < slice * slices; ++i)
				{
					if (i % 256 == 0)
						exciter.update(c);
					const double force = exciter.next({});
					energy += force * force;
					if ((i + 1) % slice)
						continue;
					if (i / slice == 20)
						usual = energy;
					else if (i / slice > 20)
					{
						const bool now = energy < 1e-3 * usual;
						silent += now;
						breaths += now && !quiet;
						quiet = now;
					}
					energy = 0.0;
				}
				return std::pair{breaths, silent * SLICE};
			};
			for (const char *name : {"flute", "reed", "lips"})
				for (const auto habit : {EndlessBreath, RunsOut, CircularBreath})
				{
					JetExciter jet;
					ReedExciter reed;
					LipsExciter lips;
					const bool isFlute = name[0] == 'f';
					Exciter &exciter = isFlute ? static_cast<Exciter &>(jet) : name[0] == 'r' ? static_cast<Exciter &>(reed) : lips;
					const auto [breaths, silence] = silences(exciter, isFlute ? &flutes::SPECS[FluteConcert] : nullptr, habit);
					std::printf("  %s, %s: ", name, breath::NAMES[habit]);
					pass &= expect(habit == RunsOut ? breaths >= 2 && breaths <= 15 && silence / breaths > 0.2 && silence / breaths < 1.5 : breaths == 0,
						"%.0f silences, %.2f s in all", breaths, silence);
				}
			return pass;
		}

		bool coupledCalls(double rate)
		{
			using namespace instrument;
			ExcitationContext c;
			c.frequency = c.lipFrequency = DIDJ_DRONE_HZ;
			c.sampleRate = rate;
			c.lips.didgeridoo = c.lips.phonation = true;
			c.lips.vowelAmount = 1.0;
			c.lips.interval = SEMITONES_PER_OCTAVE * std::log2(1.5);
			LipsExciter drone, voice;
			drone.noteOn(c);
			c.lips.call = 1.0;
			voice.noteOn(c);
			std::complex<double> silent{}, difference{}, sung{}, sum{};
			for (int i = 0; i < 2 * rate; ++i)
			{
				// Impose a known 70 Hz downstream motion. A free lip valve can
				// detune or lock to the voice, invalidating fixed-bin checks.
				const DrivePoint point{c.targetVelocity() * std::sin(2.0 * PI * DIDJ_DRONE_HZ * i / rate)};
				const double a = drone.next(point), b = voice.next(point);
				if (!std::isfinite(a + b))
					return false;
				if (i < rate)
					continue;
				const double angle = -PI * DIDJ_DRONE_HZ * i / rate;
				silent += a * std::polar(1.0, angle);
				difference += b * std::polar(1.0, angle);
				sung += b * std::polar(1.0, 3 * angle);
				sum += b * std::polar(1.0, 5 * angle);
			}
			const double floor = std::abs(silent);
			const bool sidebands = std::abs(difference) > floor && std::abs(sum) > floor && std::abs(sung) > floor;
			return expect(sidebands, "70 + 105 Hz probe, components at 35/105/175 Hz %.6g %.6g %.6g",
				std::abs(difference) / rate, std::abs(sung) / rate, std::abs(sum) / rate);
		}

		bool lipLoads()
		{
			using namespace instrument;
			ExcitationContext context;
			context.frequency = 70.0;
			context.lips.vowel = 1.0;
			context.lips.vowelAmount = 0.0;
			LipsExciter legacy, didj;
			legacy.noteOn(context);
			context.lips.didgeridoo = true;
			didj.noteOn(context);
			for (int i = 0; i < 4800; ++i)
				if (legacy.next({}) != didj.next({}))
					return false;

			context.lips.vowelAmount = 1.0;
			didj.update(context);
			for (int i = 0; i < 4800; ++i)
			{
				// Compare exactly the same valve, noise and pressure history at both loads.
				auto loaded = didj;
				const double free = didj.next({});
				if (free > 0.0)
				{
					const double coupled = loaded.next({0.0, 1.0 / context.resistance()});
					return expect(coupled > 0.0 && coupled < free,
						"positive downstream load reduces drive from %.6g to %.6g N", free, coupled);
				}
			}
			return false;
		}

		bool didgeridooTract(double rate)
		{
			const auto z = [rate](double v, double hz) { return tractMagnitude(rate, v, hz); };
			const double open = z(0, 1450), narrow = z(0.5, 1450), high = z(1, 2025);
			// Independent continuous circuit reference at 2025 Hz is 3.24 MPa s/m^3.
			bool ok = expect(open < narrow && narrow > z(0.5, 2025) && high > z(1, 1450)
				&& std::abs(high - 3.24) < 0.1 && z(1, 1500) < 0.4 && z(1, 2500) < 0.4,
				"tract open %.3f, narrow %.3f, raised %.3f MPa s/m^3", open, narrow, high);
			instrument::LipTract tract;
			for (int i = 0; i < rate; ++i)
			{
				if (i % 32 == 0)
					tract.tune(0.5 + 0.5 * std::sin(4.0 * instrument::PI * i / rate), rate, true);
				const double flow = std::sin(2.0 * instrument::PI * 70 * i / rate);
				const double p = tract.history() + tract.impedance() * flow;
				tract.advance(flow);
				if (!std::isfinite(p) || std::abs(p) > instrument::LIPS_PRESSURE_LIMIT)
					return false;
			}
			return ok;
		}

		// A steady first mode must radiate the stored mean power of each harmonic.
		// Levels are relative, so the common scale is fitted before comparing.
		bool didgeridooRadiation(double rate)
		{
			using namespace instrument;
			constexpr double drone = 70.0, settle = 0.5, span = 1.0;
			constexpr int last = 40;
			bool ok = true;
			for (int profile = 0; profile < 3; ++profile)
			{
				DidjRadiation radiation;
				LipGesture lips;
				lips.vowel = 0.5 * profile;
				lips.vowelAmount = 1.0;
				radiation.tune(drone, rate, lips);
				std::vector<float> out;
				const int total = static_cast<int>((settle + span) * rate);
				for (int i = 0; i < total; ++i)
				{
					const auto sample = static_cast<float>(radiation.tick(std::cos(2.0 * PI * drone * i / rate)));
					out.insert(out.end(), {sample, sample});
				}
				double deviations[last + 1] = {}, offset = 0.0;
				for (int n = didj::FIRST; n <= last; ++n)
				{
					deviations[n] = BandEnergy::spectrumDb(out, rate, settle, span, (n - 0.1) * drone, (n + 0.1) * drone)
						- didj::LEVELS[static_cast<std::size_t>(profile)][static_cast<std::size_t>(n - didj::FIRST)];
					offset += deviations[n] / (last - didj::FIRST + 1);
				}
				double worst = 0.0;
				for (int n = didj::FIRST; n <= last; ++n)
					worst = std::max(worst, std::abs(deviations[n] - offset));
				ok &= expect(worst < 0.5, "radiation profile %.0f at %.0f Hz follows the table within %.2f dB", profile, rate, worst);
			}
			return ok;
		}

		// A stronger blow never makes a mode quieter, whatever the mallet and the pitch, and a stick climbs evenly.
		bool evenBlows()
		{
			using namespace instrument;
			constexpr double rate = 48000.0, step = 0.05, steepest = 5.0;
			double worst = 1e9, steep = 0.0;
			for (double hardness : {0.2, 0.5, 0.8, 1.0})
				for (double hz = 200.0; hz < 12000.0; hz *= 1.2)
				{
					double last = 0.0;
					for (double velocity = 0.3; velocity < 1.0 + 0.5 * step; velocity += step)
					{
						StrikePulse pulse;
						const double struck = ContactModel::struckHardness(hardness, std::pow(velocity, MIDI_VELOCITY_HARDNESS_CURVE));
						pulse.trigger(velocity, ContactModel::contactTime(struck, velocity), 1.0 / rate);
						std::complex<double> sum = 0.0;
						for (int i = 0; pulse.isActive(); ++i)
							sum += pulse.next() * std::polar(1.0, -2.0 * PI * hz * i / rate);
						const double level = 20.0 * std::log10(std::abs(sum));
						if (last != 0.0)
						{
							worst = std::min(worst, level - last);
							steep = hardness == 1.0 ? std::max(steep, level - last) : steep;
						}
						last = level;
					}
				}
			return expect(worst > 0.0 && steep < steepest, "a stronger blow is louder at every pitch: by %.2f dB at least, %.2f dB at most with a stick", worst, steep);
		}

		// Recorded drones keep energy up to 16 kHz: the factory one must not stop short, as under a filter.
		bool didgeridooAir()
		{
			struct Band
			{
				double low, high, quietest, loudest; // dB of the whole, span of the drones listed in core/DidjConstants.hpp
			};
			constexpr Band bands[] = {{6400.0, 9600.0, -50.0, -39.0}, {9600.0, 12800.0, -58.0, -45.0}, {12800.0, 16000.0, -68.0, -50.0}};
			constexpr double tolerance = 5.0;
			RenderScenario s;
			s.sampleRate = 48000.0;
			s.durationSeconds = 1.6;
			s.parameterOverrides = PresetSound::load("Didgeridoo");
			s.events = {ScenarioEvent::noteOn(0.05, 36, 0.8f)};
			const auto out = OfflineRenderer().render(s);
			const auto level = [&](double low, double high) { return BandEnergy::spectrumDb(out, s.sampleRate, 1.0, 0.3, low, high); };
			const double whole = level(20.0, 16000.0);
			bool ok = true;
			for (const auto &b : bands)
			{
				const double db = level(b.low, b.high) - whole;
				ok &= expect(db > b.quietest - tolerance && db < b.loudest + tolerance, "didgeridoo from %.0f Hz to %.0f Hz: %.1f dB of the whole", b.low, b.high, db);
			}
			return ok;
		}

		// A smaller mouth resonates higher: energy leaves the 1 kHz region for the 2 kHz one.
		bool mouthSize(double rate)
		{
			using namespace instrument;
			const auto balance = [rate](double mouth)
			{
				LipGesture lips;
				lips.vowel = 0.5;
				lips.vowelAmount = 1.0;
				lips.mouth = mouth;
				DidjRadiation radiation;
				radiation.tune(DIDJ_DRONE_HZ, rate, lips);
				std::vector<float> out;
				for (int i = 0; i < 0.7 * rate; ++i)
				{
					const auto sample = static_cast<float>(radiation.tick(std::sin(2.0 * PI * DIDJ_DRONE_HZ * i / rate)));
					out.insert(out.end(), {sample, sample});
				}
				return BandEnergy::spectrumDb(out, rate, 0.2, 0.5, 2000, 2700) - BandEnergy::spectrumDb(out, rate, 0.2, 0.5, 850, 1300);
			};
			const double small = balance(0.0), neutral = balance(0.5), large = balance(1.0);
			return expect(small > neutral + 4.0 && neutral > large + 1.0,
				"mouth 2 kHz over 1 kHz: small %.1f, neutral %.1f, large %.1f dB", small, neutral, large);
		}

		// The voice gates the lip flow: sidebands around the radiated harmonics. The gate keeps
		// the mean power of unrelated tones. At a locked 3:2 ratio they interfere, hence the 2 dB margin.
		bool voiceGrowl(double rate)
		{
			using namespace instrument;
			const auto render = [rate](double call)
			{
				ExcitationContext c;
				c.frequency = c.lipFrequency = DIDJ_DRONE_HZ;
				c.sampleRate = rate;
				c.lips.didgeridoo = c.lips.phonation = true;
				c.lips.call = call;
				c.lips.interval = SEMITONES_PER_OCTAVE * std::log2(1.5);
				LipsExciter lips;
				lips.noteOn(c);
				DidjRadiation radiation;
				radiation.tune(DIDJ_DRONE_HZ, rate, c.lips);
				std::vector<float> out;
				for (int i = 0; i < 1.5 * rate; ++i)
				{
					const double velocity = std::sin(2.0 * PI * DIDJ_DRONE_HZ * i / rate);
					lips.next({c.targetVelocity() * velocity});
					const auto sample = static_cast<float>(radiation.tick(velocity) * lips.voiceGate());
					out.insert(out.end(), {sample, sample});
				}
				return out;
			};
			const auto drone = render(0.0), growl = render(0.9);
			const auto level = [rate](const std::vector<float> &out, double order)
			{
				return BandEnergy::spectrumDb(out, rate, 0.5, 1.0, (order - 0.1) * DIDJ_DRONE_HZ, (order + 0.1) * DIDJ_DRONE_HZ);
			};
			// Voice at 3/2 of the drone: H8 and H6 spread to 6.5 and 7.5.
			const double clean = level(drone, 6.5) - level(drone, 8), rough = level(growl, 6.5) - level(growl, 8);
			const double change = BandEnergy::spectrumDb(growl, rate, 0.5, 1.0, 200, 5000) - BandEnergy::spectrumDb(drone, rate, 0.5, 1.0, 200, 5000);
			return expect(clean < -60.0 && rough > -15.0 && std::abs(change) < 2.0,
				"growl sideband %.1f dB without voice, %.1f dB with, level change %.1f dB", clean, rough, change);
		}
	}

	bool ExciterTest::run()
	{
		using namespace instrument;
		bool ok = lipLoads() && cheekBreath() && (playersBreathe() & breathsInTime() & sniffsRefill() & sniffsLive());
		ok &= didgeridooAir();
		ok &= evenBlows();
		for (double rate : {44100.0, 48000.0, 96000.0})
			ok &= didgeridooTract(rate) && coupledCalls(rate) && didgeridooRadiation(rate) && voiceGrowl(rate) && mouthSize(rate);

		// Strikes and plucks are sample-rate independent.
		for (int exciter : {ExciterStrike, ExciterPluck})
		{
			const Note n{GEOM_STRING, MATERIAL_STEEL, exciter, 220.0, 0.5, 0.5};
			double level[3], bright[3];
			const double rates[3] = {44100.0, 48000.0, 96000.0};
			for (int r = 0; r < 3; ++r)
			{
				const auto x = slice(play(n, rates[r]), rates[r], 0.0, 0.25);
				level[r] = rmsDb(x);
				bright[r] = centroid(x, rates[r]);
			}
			const double levelSpread = std::max({level[0], level[1], level[2]}) - std::min({level[0], level[1], level[2]});
			const double brightSpread = (std::max({bright[0], bright[1], bright[2]}) - std::min({bright[0], bright[1], bright[2]})) / bright[1];
			ok &= expect(levelSpread <= 1.0 && brightSpread <= 0.05, exciter == ExciterStrike
																		 ? "strike at 44.1/48/96 kHz: level within %.2f dB, centroid within %.1f %%"
																		 : "pluck at 44.1/48/96 kHz: level within %.2f dB, centroid within %.1f %%",
						 levelSpread, 100.0 * brightSpread);
		}

		ok &= expect(sustains("bowed nylon string (0.8 mm, 50 N)", {GEOM_STRING, MATERIAL_NYLON, ExciterBow, 196.0, 1.5, 2.5, 0.0, 0.65, 5e-4, 0.0008, 50.0}, 0.03), "bow sustains a string at its pitch and stops on release", 0.0);
		ok &= expect(sustains("reed on a closed tube", {GEOM_CLOSED_TUBE, MATERIAL_STEEL, ExciterReed, 147.0, 1.5, 2.5}, 0.03), "reed sustains a closed tube at its pitch and stops on release", 0.0);
		ok &= expect(sustains("lips on a cone (didgeridoo taper)", {GEOM_CONE, MATERIAL_STEEL, ExciterReed, 73.0, 1.5, 2.5, 0.33, 1.3, 5e-4, 0.045}, 0.03), "lips sustain a cone at its pitch and stop on release", 0.0);
		ok &= expect(sustains("jet on an open tube", {GEOM_OPEN_TUBE, MATERIAL_STEEL, ExciterBlow, 440.0, 1.5, 2.5}, 0.03), "jet sustains an open tube at its pitch and stops on release", 0.0);

		{
			constexpr double SR = 48000.0;
			const Note n{GEOM_VOCAL_TRACT, MATERIAL_STEEL, ExciterVoice, 110.0, 1.5, 2.5, 0.0, 0.17};
			const auto out = play(n, SR);
			const auto held = slice(out, SR, 0.8, 1.3);
			const double pitch = PitchDetector::detect(held, SR, n.frequency);
			const double f1 = bandDb(held, SR, 650.0, 810.0), between = bandDb(held, SR, 1500.0, 1660.0);
			ok &= expect(std::abs(pitch / n.frequency - 1.0) <= 0.03 && f1 > between + 6.0,
						 "voice /a/ sings at %.1f Hz with its F1 region %.1f dB above the trough between F2 and F3", pitch, f1 - between);
		}

		{
			constexpr double SR = 48000.0;
			const Note n{GEOM_PLATE, MATERIAL_ALUMINIUM, ExciterShake, 400.0, 0.5, 1.5, 0.0, 0.65, 0.01};
			const auto out = play(n, SR);
			const double shaking = rmsDb(slice(out, SR, 0.0, 0.5));
			const double after = rmsDb(slice(out, SR, 1.2, 1.5));
			bool finite = true;
			for (double v : out)
				finite &= std::isfinite(v);
			ok &= expect(finite && shaking > -200.0 && shaking - after >= 20.0, "shaker rattles (%.1f dB) and dies %.1f dB down after release", shaking, shaking - after);
		}

		return ok;
	}
}
