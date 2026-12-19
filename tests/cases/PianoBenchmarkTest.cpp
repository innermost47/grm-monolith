// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/PianoBenchmarkTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <vector>
#include <juce_audio_formats/juce_audio_formats.h>
#include "grm.hpp"
#include "core/Engine.h"
#include "core/NetworkSolver.h"
#include "core/NoteScaling.h"
#include "core/ParameterRegistry.h"
#include "core/Tuning.h"
#include "core/PianoScaleSolver.h"
#include "core/PianoUnison.h"
#include "core/ResonatorBank.h"
#include "core/SharedBridge.h"
#include "core/HammerConstants.hpp"
#include "core/exciters/FeltHammer.h"
#include "core/topologies/StringTopology.h"
#include "support/BandEnergy.h"
#include "support/PianoReference.hpp"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using namespace grmtest::piano;

		double cents(double hz, double reference)
		{
			return CENTS_PER_OCTAVE * std::log2(hz / reference);
		}

		// Independent continuous-time impulse response. No bank coefficients or
		// storage limit enter this sum. Use the GRM wire and its two loss terms.
		bool verifyBand(const Model &model, const PianoString &wire, double hz, double rate, int &maximum)
		{
			ResonatorBank bank;
			auto isolated = NoteScaling::apply(model.modules[0], model.noteMaps[0], hz);
			isolated.piano.strings = 1;
			bank.setup(isolated, hz, rate);
			std::array<double, IMPULSE_FRAMES> response{};
			const double dt = 1.0 / rate;
			int count = 0;
			for (int n = 1; ; ++n)
			{
				const double f = n * std::sqrt(wire.tension * (1.0 + n * n * wire.inharmonicity) / wire.linearDensity) / (2.0 * wire.length);
				if (f >= rate * MODE_NYQUIST_RATIO)
					break;
				if (++count > PIANO_MODE_CAPACITY)
					return false;
				const double loss = wire.response.decay + wire.response.quadraticDecay * n * n;
				const double omega = 2.0 * PI * f;
				const double wd = std::sqrt(omega * omega - loss * loss);
				const double width = std::min(wire.response.hammer.widthFraction, 2.0 * wire.strikeFraction);
				const double average = (std::cos(n * PI * (wire.strikeFraction - width / 2.0)) -
										std::cos(n * PI * (wire.strikeFraction + width / 2.0))) / (n * PI * width);
				const double ports = 2.0 * average * std::sin(n * PI * model.modules[0].pickup);
				const double gain = bank.getOutputGain() * ports / (bank.getMass() * wd);
				double previous = 0.0;
				for (int i = 0; i < IMPULSE_FRAMES; ++i)
				{
					const double time = (i + 1) * dt;
					const double displacement = gain * std::exp(-loss * time) * std::sin(wd * time);
					response[i] += displacement - previous;
					previous = displacement;
				}
			}
			maximum = std::max(maximum, count);
			if (bank.getModeCount() != count)
				return false;
			double error = 0.0, energy = 0.0;
			for (int i = 0; i < IMPULSE_FRAMES; ++i)
			{
				const double vertical = bank.tick(i == 0 ? 1.0 : 0.0, 0.0, dt);
				const double horizontal = bank.tickHorizontal(i == 1 ? 1.0 : 0.0, dt);
				const double delta = vertical - response[i];
				const double cross = horizontal - (i == 0 ? 0.0 : response[i - 1]);
				error += delta * delta + cross * cross;
				energy += response[i] * response[i];
			}
			return energy > 0.0 && std::sqrt(error / energy) < GOLDEN_TOLERANCE;
		}

		// Isolate the shared damper. Common motion loses energy while the
		// difference mode cancels exactly at the bridge. Start one wire alone.
		template <int Size>
		bool verifyExchange(const PianoString &wire)
		{
			const double dt = 1.0 / DEFAULT_SAMPLE_RATE;
			const double c = 2.0 * std::cos(2.0 * PI * wire.firstHz * dt);
			const double projection = PianoUnison::projection(wire.response.sharedDecay, dt, Size);
			double now[Size]{}, prev[Size]{}, a1[Size], a2[Size], b[Size]{};
			std::fill_n(a1, Size, c);
			std::fill_n(a2, Size, 1.0);
			now[0] = 1.0;
			auto energy = [c](double x, double y) { return x * x + y * y - c * x * y; };
			double common = 1.0;
			for (int i = 0; i < RENDER_BLOCK_SIZE; ++i)
			{
				PianoUnison::step<Size>(now, prev, a1, a2, b, 0.0, 1.0, projection);
				const double difference = energy(now[0] - now[1], prev[0] - prev[1]);
				const double total = energy(now[0] + (Size - 1) * now[1], prev[0] + (Size - 1) * prev[1]);
				if (!(total <= common + GOLDEN_TOLERANCE) || std::abs(difference - 1.0) > GOLDEN_TOLERANCE)
					return false;
				common = total;
			}
			return common < 1.0 && energy(now[1], prev[1]) > 0.0;
		}

		// Independent GRM contact at the first rigid impact. During playback
		// the same monotone relation is inverted with a bounded scalar solve.
		bool verifyFirstContact(const HammerSpec &spec, double rate)
		{
			const double dt = 1.0 / rate;
			const double depth = (hammer::REFERENCE_SPEED - hammer::GRAVITY * dt) * dt / instrument::piano::MILLI;
			const double compliance = dt * dt / (instrument::piano::MILLI * spec.mass);
			const double weight = -std::expm1(-dt / spec.relaxation) * spec.relaxation / dt;
			const double effective = spec.stiffness * (1.0 - spec.memory * (1.0 - weight));
			grm::Network network;
			network.add_node("depth", depth);
			network.add_node("force", effective * std::pow(depth, spec.exponent));
			network.add_sum("motion", {{"depth", 1.0}, {"force", compliance}}, depth, GRM_EXACT_SIGMA_DEX * depth);
			network.add_log("felt", {{"force", 1.0}, {"depth", -spec.exponent}}, std::log10(effective), GRM_EXACT_SIGMA_DEX);
			const auto solved = network.solve();
			FeltHammer mallet;
			mallet.strike(spec, 1, hammer::REFERENCE_SPEED, rate);
			const double force = mallet.next({});
			return solved.converged && solved.cost <= 1.0 && std::abs(force / solved["force"] - 1.0) < GOLDEN_TOLERANCE;
		}

		bool verifyHammers()
		{
			const auto &keys = PianoScaleSolver::reference();
			for (double rate : MODAL_RATES)
			{
				for (const auto &wire : keys)
				{
					const auto &spec = wire.response.hammer;
					if (!verifyFirstContact(spec, rate))
						return false;
					FeltHammer mallet;
					double previousPeak = 0.0;
					for (double speed : {hammer::REFERENCE_SPEED, hammer::MAX_SPEED})
					{
						mallet.strike(spec, 1, speed, rate);
						double peak = 0.0, work = 0.0, depth = 0.0;
						bool rebound = false;
						for (int i = 0; i < rate && mallet.isActive(); ++i)
						{
							const double force = mallet.next({});
							if (!(force >= 0.0 && std::isfinite(force)))
								return false;
							peak = std::max(peak, force);
							work += force * (mallet.compressionMm() - depth);
							depth = mallet.compressionMm();
							rebound |= mallet.speed() < 0.0 && force == 0.0;
						}
						if (!rebound || mallet.isActive() || !(work > 0.0 && peak > previousPeak))
							return false;
						previousPeak = peak;
					}
				}
			}
			std::printf("Hammer GRM and hysteresis verified on %zu keys at %zu rates\n", keys.size(), MODAL_RATES.size());
			return true;
		}

		bool verifyDampers(const Model &model)
		{
			const auto &map = model.noteMaps[0];
			const auto &module = model.modules[0];
			const double rate = DEFAULT_SAMPLE_RATE;
			const double dt = 1.0 / rate;
			// Integrate independently over the measured C1 footprint. The
			// uniform-pressure approximation predicts a trough across 6 and 7.
			if (!map.damperWeights)
				return false;
			for (int n = 1; n <= MODES_PER_MODULE; ++n)
			{
				double sum = 0.0;
				for (int i = 0; i < PAD_SAMPLES; ++i)
				{
					const double x = damper::START + (i + 0.5) * (damper::END - damper::START) / PAD_SAMPLES;
					const double shape = std::sin(n * PI * x / damper::WIRE);
					sum += 2.0 * shape * shape;
				}
				if (std::abs(sum / PAD_SAMPLES - map.damperWeights[n - 1]) > GOLDEN_TOLERANCE)
					return false;
			}
			if (!(std::max(map.damperWeights[5], map.damperWeights[6]) < std::min(map.damperWeights[4], map.damperWeights[7])))
				return false;
			auto tail = [&](int note, double lift)
			{
				ResonatorBank bank;
				bank.setup(module, Tuning::noteFrequency(note), rate, false, &map);
				bank.tick(1.0, 0.0, dt);
				bank.setExtraDamping(DAMPER_MAX_DECAY * (1.0 - lift), dt);
				for (int i = 0; i < WINDOW_BLOCKS * RENDER_BLOCK_SIZE; ++i)
					bank.tick(0.0, 0.0, dt);
				return bank.transverseEnergy(dt);
			};
			const double partial = tail(CHECK_KEY, 0.5);
			if (!(tail(CHECK_KEY, 0.0) < partial && partial < tail(CHECK_KEY, 1.0)) ||
				tail(damper::LAST_DAMPED + 1, 0.0) != tail(damper::LAST_DAMPED + 1, 1.0))
				return false;

			FreeStrings sympathetic;
			sympathetic.configure(map.pianoKeys, rate, module.shape);
			SharedBridge bridge;
			bridge.configure(map.soundboard, rate);
			ResonatorBank source, receiver;
			source.setup(module, Tuning::noteFrequency(CHECK_KEY), rate, false, &map);
			receiver.setup(module, Tuning::noteFrequency(CHECK_KEY + OCTAVE_SEMITONES), rate, false, &map);
			source.tick(1.0, 0.0, dt);
			for (int i = 0; i < RENDER_BLOCK_SIZE; ++i)
			{
				const double before = source.transverseEnergy(dt) + bridge.energy() + sympathetic.energy();
				sympathetic.occupy(source);
				bridge.connect(source);
				bridge.tick(&sympathetic, true);
				const double after = source.transverseEnergy(dt) + bridge.energy() + sympathetic.energy();
				if (!(after <= before * (1.0 + GOLDEN_TOLERANCE)))
					return false;
				source.tick(0.0, 0.0, dt);
			}
			const double before = sympathetic.energy();
			sympathetic.occupy(receiver);
			const double transferred = receiver.transverseEnergy(dt);
			if (!(transferred > 0.0 && sympathetic.energy() + transferred <= before * (1.0 + GOLDEN_TOLERANCE)))
				return false;
			sympathetic.reset();
			return sympathetic.energy() == 0.0;
		}

		bool verifyBridge(const Model &model)
		{
			const auto &map = model.noteMaps[0];
			const auto *design = map.soundboard;
			if (!design || design->plateCount <= 0 || design->plateCount >= design->count)
				return false;
			std::printf("Bridge: %d plate and %d inter-rib modes\n", design->plateCount, design->count - design->plateCount);
			SharedBridge bridge;
			for (double rate : MODAL_RATES)
			{
				const double dt = 1.0 / rate;
				bridge.configure(design, rate);
				for (int direction : {-1, 1})
				{
					ResonatorBank first, second;
					first.setup(model.modules[0], Tuning::noteFrequency(CHECK_KEY), rate, false, &map);
					second.setup(model.modules[0], Tuning::noteFrequency(CHECK_KEY + OCTAVE_SEMITONES), rate, false, &map);
					auto &source = direction < 0 ? first : second;
					auto &receiver = direction < 0 ? second : first;
					source.tick(1.0, 0.0, dt);
					double transfer = 0.0;
					for (int frame = 0; frame < RENDER_BLOCK_SIZE; ++frame)
					{
						auto energy = [&] { return first.transverseEnergy(dt) + second.transverseEnergy(dt) + bridge.energy(); };
						const double before = energy();
						bridge.connect(first);
						bridge.connect(second);
						bridge.tick();
						// Only the board's free evolution can remove energy in this step.
						if (!(before > 0.0 && energy() <= before * (1.0 + GOLDEN_TOLERANCE)))
							return false;
						source.tick(0.0, 0.0, dt);
						const double output = receiver.tick(0.0, 0.0, dt);
						transfer += output * output;
					}
					if (!(bridge.energy() > 0.0 && transfer > 0.0 && std::isfinite(transfer)))
						return false;
					bridge.reset();
					if (bridge.energy() != 0.0)
						return false;
				}
			}
			return true;
		}

		bool verifyCourses(const Model &model)
		{
			namespace scale = instrument::piano;
			const auto &keys = PianoScaleSolver::reference();
			int wires = 0, maximum = 0;
			ResonatorBank bank;
			for (int k = 0; k < scale::KEY_COUNT; ++k)
			{
				const auto &wire = keys[k];
				const int size = wire.response.strings;
				wires += size;
				const double hz = Tuning::noteFrequency(scale::FIRST_NOTE + k);
				const auto body = NoteScaling::apply(model.modules[0], model.noteMaps[0], hz);
				if (size == 2 && !verifyExchange<2>(wire))
					return false;
				if (size == 3 && !verifyExchange<3>(wire))
					return false;
				for (double rate : MODAL_RATES)
				{
					bank.setup(body, hz, rate);
					const int modes = bank.getModeCount();
					maximum = std::max(maximum, modes);
					if (bank.getCourseSize() != size || modes == 0 || modes % size != 0)
						return false;
					const int next = modes / size + 1;
					const double edge = wire.response.halfSpan;
					const double shift = wire.inharmonicity * (next * next - 1) / (1.0 + wire.inharmonicity);
					if (next * wire.firstHz * std::sqrt(edge * edge + shift) < MODE_NYQUIST_RATIO * rate)
						return false;
				}
				if (size == 1)
					continue;
				ModeBuffer single;
				StringTopology().computeModes(body, hz, single);
				for (double detune : {0.0, PARAM_DETUNE_MAX_CENTS})
				{
					auto adjusted = body;
					adjusted.detune = detune;
					ModeBuffer group;
					PianoUnison::expand(adjusted, single, group);
					const double span = cents(group.items[size - 1].f, group.items[0].f);
					if (std::abs(span - scale::UNISON_SPAN_CENTS - detune) > GOLDEN_TOLERANCE)
						return false;
				}
			}
			std::printf("Parlour: %d wires, up to %d simultaneous modes per course\n", wires, maximum);
			return wires == EXPECTED_WIRES;
		}

		bool close(double x, double y)
		{
			return std::abs(x / y - 1.0) < GOLDEN_TOLERANCE;
		}

		bool verifyScale(const Model &model)
		{
			namespace scale = instrument::piano;
			const auto &keys = PianoScaleSolver::reference();
			const auto &anchor = keys[A4_MIDI_NOTE - scale::FIRST_NOTE];
			const double gain = anchor.linearDensity * anchor.length / OUTPUT_REFERENCE_MASS;
			if (!close(anchor.firstHz, A4_FREQUENCY) || model.noteMaps[0].pianoKeys != keys.data())
				return false;
			std::array<int, MODAL_RATES.size()> maximum{};
			int axialKeys = 0;
			for (int k = 0; k < scale::KEY_COUNT; ++k)
			{
				const auto &wire = keys[k];
				const double hz = Tuning::noteFrequency(scale::FIRST_NOTE + k);
				const auto body = NoteScaling::apply(model.modules[0], model.noteMaps[0], hz);
				const double steel = scale::STEEL_DENSITY * PI * wire.coreDiameter * wire.coreDiameter / 4.0;
				const double axial = std::sqrt(body.young * steel / (scale::STEEL_DENSITY * wire.linearDensity)) / (2.0 * wire.length);
				if (!close(wire.firstHz, wire.horizontalHz) || !close(axial, wire.longitudinalHz))
					return false;
				axialKeys += axial < MODE_NYQUIST_RATIO * DEFAULT_SAMPLE_RATE;
				for (size_t i = 0; i < MODAL_RATES.size(); ++i)
					if (!verifyBand(model, wire, hz, MODAL_RATES[i], maximum[i]))
					{
						std::printf("Band mismatch on key %d at %.0f Hz, maximum %d\n", k + 1, MODAL_RATES[i], maximum[i]);
						return false;
					}
				if (!close(steel + wire.windingDensity, wire.linearDensity) ||
					(wire.windingDensity > 0.0) != (scale::WIRES[k].innerMm > 0.0) ||
					!close(body.pos, wire.strikeFraction) || !(wire.tension > 0.0))
					return false;
				if (k >= OCTAVE_SEMITONES && !close(keys[k - OCTAVE_SEMITONES].secondHz, wire.firstHz))
					return false;
				ResonatorBank bank;
				bank.setup(model.modules[0], hz, DEFAULT_SAMPLE_RATE, false, &model.noteMaps[0]);
				if (!close(bank.getOutputGain(), gain) || !close(bank.getMass(), wire.linearDensity * wire.length))
					return false;
				ModeBuffer modes;
				StringTopology().computeModes(body, hz, modes);
				if (modes.count != PIANO_MODE_CAPACITY || !close(modes.items[0].f, wire.firstHz) || !close(modes.items[1].f, wire.secondHz))
					return false;
				for (int n = 1; n <= modes.count; ++n)
				{
					const double expected = n * std::sqrt(wire.tension * (1.0 + n * n * wire.inharmonicity) / wire.linearDensity) / (2.0 * wire.length);
					const auto &mode = modes.items[n - 1];
					if (!close(mode.f, expected) || !(mode.extraDecay > 0.0) || !std::isfinite(mode.extraDecay))
						return false;
				}
			}
			for (size_t i = 0; i < MODAL_RATES.size(); ++i)
				std::printf("Full band at %.0f Hz: up to %d modes per plane\n", MODAL_RATES[i], maximum[i]);
			std::printf("Axial fundamental in band: %d keys, A0 %.3f Hz\n", axialKeys, keys.front().longitudinalHz);
			return true;
		}

		bool comparePartials(const Model &model, size_t row)
		{
			grm::Network network;
			const int b = network.add_node("B", INITIAL_B);
			std::array<int, ORDERS.size()> predictions{};
			for (size_t i = 0; i < ORDERS.size(); ++i)
			{
				const int n = ORDERS[i];
				const double harmonic = IDEAL_HZ[row] * n;
				const auto name = "partial_" + std::to_string(n);
				// Only the training nodes are fixed. Free nodes start at the ideal harmonic.
				const int f = network.add_node(name, FIT[i] ? OBSERVED_HZ[row][i] : harmonic, false, FIT[i]);
				predictions[i] = f;
				network.add_fn("dispersion_" + name, {"B", name}, [=](const grm::Values &v)
							   { return std::log10(v[f] / (harmonic * std::sqrt(1.0 + v[b] * n * n))); },
							   UNIT_WEIGHT);
			}
			const auto result = network.solve();
			if (!result.converged)
				return false;

			const int note = NOTES[row];
			const double f0 = Tuning::noteFrequency(note);
			const auto body = NoteScaling::apply(model.modules[0], model.noteMaps[0], f0);
			ModeBuffer modes;
			StringTopology().computeModes(body, f0, modes);
			double fitError = 0.0, harmonicError = 0.0, engineError = 0.0;
			int count = 0;
			for (size_t i = 0; i < ORDERS.size(); ++i)
			{
				if (FIT[i])
					continue;
				const int n = ORDERS[i];
				if (n > modes.count)
					return false;
				const double observed = OBSERVED_HZ[row][i];
				const double predicted = result.values[predictions[i]];
				const double current = modes.items[n - 1].f;
				fitError += std::abs(cents(predicted, observed));
				harmonicError += std::abs(cents(n * IDEAL_HZ[row], observed));
				engineError += std::abs(cents(current, observed));
				++count;
				std::printf("partial,%d,%d,%.1f,%.6f,%.6f\n", note, n, observed, predicted, current);
			}
			if (count == 0)
				return false;
			const double solved = result.values[b];
			std::printf("MIDI %d B %.9g (paper %.9g), held-out MAE cents: GRM %.4f, harmonic %.4f, engine %.4f\n",
						note, solved, PUBLISHED_B[row], fitError / count, harmonicError / count, engineError / count);
			return std::abs(solved - EXPECTED_B[row]) < B_TOLERANCE && fitError < harmonicError && std::isfinite(engineError);
		}

		double blockTime(int block)
		{
			return block * RENDER_BLOCK_SIZE / DEFAULT_SAMPLE_RATE;
		}

		void dispatch(Engine &engine, const juce::MidiMessage &event)
		{
			if (event.isNoteOn())
				engine.noteOn(event.getNoteNumber(), event.getFloatVelocity());
			else if (event.isNoteOff())
				engine.noteOff(event.getNoteNumber());
			else if (event.isSustainPedalOn() || event.isSustainPedalOff())
				engine.setPedalValue(event.getControllerValue());
		}

		// Isolate the first dry stereo stem. MIDI timestamps are in seconds after tempo conversion.
		bool render(Engine &engine, const juce::MidiMessageSequence &events, std::vector<float> &samples)
		{
			engine.reset();
			const int blocks = static_cast<int>(std::ceil(events.getEndTime() / blockTime(1))) + RELEASE_BLOCK;
			samples.clear();
			samples.reserve(static_cast<size_t>(blocks) * RENDER_BLOCK_SIZE * RENDER_CHANNELS);
			std::array<float, RENDER_BLOCK_SIZE> main{}, left{}, right{};
			OutputBuses buses;
			buses.mainLeft = main.data();
			buses.moduleLeft[0] = left.data();
			buses.moduleRight[0] = right.data();
			int next = 0;
			bool audible = false;
			for (int block = 0; block < blocks; ++block)
			{
				engine.beginBlock();
				int start = 0;
				while (next < events.getNumEvents())
				{
					const auto &event = events.getEventPointer(next)->message;
					const auto frame = std::llround(event.getTimeStamp() * DEFAULT_SAMPLE_RATE);
					const auto offset = frame - static_cast<long long>(block) * RENDER_BLOCK_SIZE;
					if (offset >= RENDER_BLOCK_SIZE)
						break;
					if (offset < start)
						return false;
					if (offset > start)
						engine.renderRange(buses, start, static_cast<int>(offset) - start);
					start = static_cast<int>(offset);
					dispatch(engine, event);
					++next;
				}
				engine.renderRange(buses, start, RENDER_BLOCK_SIZE - start);
				engine.endBlock();
				for (int i = 0; i < RENDER_BLOCK_SIZE; ++i)
				{
					if (!std::isfinite(left[i]) || !std::isfinite(right[i]))
						return false;
					audible |= left[i] != 0.0f || right[i] != 0.0f;
					samples.push_back(left[i]);
					samples.push_back(right[i]);
				}
			}
			return audible && next == events.getNumEvents();
		}

		double highBandShare(const std::vector<float> &samples, size_t frames = 0)
		{
			return BandEnergy::db(samples, DEFAULT_SAMPLE_RATE, BandEnergy::Band::Above, HIGH_BAND_HZ, 0, frames)
				   - BandEnergy::totalDb(samples, 0, frames);
		}

		bool verifyRadiation(Engine &engine, Settings settings)
		{
			juce::MidiMessageSequence events;
			events.addEvent(juce::MidiMessage::noteOn(MIDI_CHANNEL, CHECK_KEY, static_cast<juce::uint8>(VELOCITIES.back())));
			events.addEvent(juce::MidiMessage::noteOff(MIDI_CHANNEL, CHECK_KEY), blockTime(RELEASE_BLOCK));
			auto model = std::make_unique<Model>();
			auto listen = [&](bool closed, bool player, bool solo, std::vector<float> &samples)
			{
				settings.values.at("m1_lid_closed") = closed;
				settings.values.at("m1_player_side") = player;
				settings.values.at("m1_board_solo") = solo;
				return NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) && engine.updateModel(*model)
					&& render(engine, events, samples);
			};
			std::vector<float> open, closed, player, boardOnly;
			if (!listen(false, false, false, open) || !listen(true, false, false, closed) ||
				!listen(true, true, false, player) || !listen(false, false, true, boardOnly))
				return false;
			const auto &design = *model->noteMaps[0].soundboard;
			const double first = AIR_DENSITY * board::LENGTH * board::WIDTH * 4.0 /
				(2.0 * PI * board::REFERENCE_DISTANCE * std::sqrt(board::MASS / 4.0) * PI * PI);
			std::printf("Lid high band open/closed %.3f/%.3f dB, board alone %.3f dBFS\n",
				highBandShare(open), highBandShare(closed), BandEnergy::totalDb(boardOnly));
			return close(design.pressure[0], first) && design.pressure[1] == 0.0 &&
				close(design.closedGain, std::sqrt(0.1)) && player == open && boardOnly != open &&
				highBandShare(closed) < highBandShare(open);
		}

		bool sweep(Engine &engine, bool full)
		{
			constexpr size_t window = WINDOW_BLOCKS * RENDER_BLOCK_SIZE;
			constexpr size_t release = RELEASE_BLOCK * RENDER_BLOCK_SIZE;
			std::vector<float> samples;
			for (int note = FIRST_KEY; note <= LAST_KEY; ++note)
			{
				if (!full && note != FIRST_KEY && note != CHECK_KEY && note != LAST_KEY)
					continue;
				double previous = 0.0;
				for (int velocity : VELOCITIES)
				{
					double dryTail = 0.0;
					for (bool pedal : {false, true})
					{
						juce::MidiMessageSequence events;
						if (pedal)
							events.addEvent(juce::MidiMessage::controllerEvent(MIDI_CHANNEL, PEDAL_CC, FULL_VELOCITY));
						events.addEvent(juce::MidiMessage::noteOn(MIDI_CHANNEL, note, static_cast<juce::uint8>(velocity)));
						events.addEvent(juce::MidiMessage::noteOff(MIDI_CHANNEL, note), blockTime(RELEASE_BLOCK));
						if (!render(engine, events, samples))
							return false;
						const double attack = BandEnergy::totalDb(samples, 0, window);
						const double held = BandEnergy::totalDb(samples, release - window, release);
						const double tail = BandEnergy::totalDb(samples, END_BLOCK * RENDER_BLOCK_SIZE - window, END_BLOCK * RENDER_BLOCK_SIZE);
						const double high = highBandShare(samples, window);
						std::printf("key,%d,%d,%d,%.6f,%.6f,%.6f,%.6f\n", note, velocity, pedal, attack, held, tail, high);
						if (!std::isfinite(high) || !std::isfinite(attack + held + tail))
							return false;
						if (!pedal)
						{
							if (note == CHECK_KEY && velocity != VELOCITIES.front() && attack <= previous)
								return false;
							previous = attack;
							dryTail = tail;
						}
						else if (note == CHECK_KEY && tail <= dryTail)
							return false;
					}
				}
			}
			return true;
		}

		juce::File commandLineFile(const std::string &path)
		{
			const auto utf8 = std::filesystem::path(path).u8string();
			return juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(utf8.c_str()));
		}

		bool writeListeningCopy(const std::vector<float> &samples, const juce::File &file)
		{
			if (file.exists() || !file.hasFileExtension("wav"))
			{
				std::fprintf(stderr, "Choose a new .wav file for each listening copy.\n");
				return false;
			}
			float peak = 0.0f;
			for (float sample : samples)
				peak = std::max(peak, std::abs(sample));
			if (!(peak > 0.0f))
				return false;
			const float gain = juce::Decibels::decibelsToGain(LISTENING_PEAK_DBFS) / peak;
			juce::TemporaryFile temp(file);
			auto stream = temp.getFile().createOutputStream();
			if (!stream || !stream->openedOk())
				return false;
			juce::WavAudioFormat format;
			std::unique_ptr<juce::AudioFormatWriter> writer(format.createWriterFor(
				stream.get(), DEFAULT_SAMPLE_RATE, RENDER_CHANNELS, LISTENING_BITS, {}, 0));
			if (!writer)
				return false;
			stream.release(); // The writer owns the stream on success.
			juce::AudioBuffer<float> block(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
			const size_t frames = samples.size() / RENDER_CHANNELS;
			for (size_t start = 0; start < frames; start += RENDER_BLOCK_SIZE)
			{
				const int count = static_cast<int>(std::min<size_t>(RENDER_BLOCK_SIZE, frames - start));
				for (int channel = 0; channel < RENDER_CHANNELS; ++channel)
					for (int i = 0; i < count; ++i)
						block.setSample(channel, i, gain * samples[(start + i) * RENDER_CHANNELS + channel]);
				if (!writer->writeFromAudioSampleBuffer(block, 0, count))
					return false;
			}
			writer.reset();
			auto input = temp.getFile().createInputStream();
			if (!input)
				return false;
			std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(input.release(), true));
			if (!reader || reader->lengthInSamples != static_cast<juce::int64>(frames) || reader->sampleRate != DEFAULT_SAMPLE_RATE ||
				reader->numChannels != RENDER_CHANNELS || reader->bitsPerSample != LISTENING_BITS)
				return false;
			reader.reset();
			if (!temp.overwriteTargetFileWithTemporary())
				return false;
			std::printf("Listening copy: %zu frames, gain %+.3f dB\n", frames, juce::Decibels::gainToDecibels(gain));
			return true;
		}

		bool playFile(Engine &engine, const std::string &path, const std::string &wavPath)
		{
			const auto filePath = commandLineFile(path);
			juce::FileInputStream input(filePath);
			juce::MidiFile file;
			if (!input.openedOk() || !file.readFrom(input))
			{
				std::fprintf(stderr, "Cannot read MIDI file %s\n", filePath.getFullPathName().toRawUTF8());
				return false;
			}
			file.convertTimestampTicksToSeconds();
			juce::MidiMessageSequence events;
			int attacks = 0;
			for (int track = 0; track < file.getNumTracks(); ++track)
				for (const auto *item : *file.getTrack(track))
				{
					const auto &event = item->message;
					if (event.isNoteOn())
						++attacks;
					if (event.isNoteOnOrOff() || event.isSustainPedalOn() || event.isSustainPedalOff())
						events.addEvent(event);
				}
			std::vector<float> samples;
			if (!attacks || !render(engine, events, samples))
				return false;
			const double high = highBandShare(samples);
			const double rms = BandEnergy::totalDb(samples) - 10.0 * std::log10(static_cast<double>(samples.size()));
			std::printf("piece,%d,%.6f,%.6f,%.6f\n", attacks, events.getEndTime(), rms, high);
			return std::isfinite(rms) && std::isfinite(high) && (wavPath.empty() || writeListeningCopy(samples, commandLineFile(wavPath)));
		}
	}

	bool PianoBenchmarkTest::run()
	{
		auto settings = instrument::ParameterRegistry::defaults();
		settings.values.at("m2_geom") = instrument::GEOM_OFF;
		settings.values.at("m1_shape") = 1.0f;
		auto model = std::make_unique<instrument::Model>();
		if (!instrument::NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || !model->noteMaps[0].active ||
			!verifyScale(*model) || !verifyCourses(*model) || !verifyBridge(*model) || !verifyHammers() || !verifyDampers(*model))
			return false;
		for (size_t row = 0; row < NOTES.size(); ++row)
			if (!comparePartials(*model, row))
				return false;
		auto engine = std::make_unique<instrument::Engine>();
		engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
		if (!verifyRadiation(*engine, settings) || !engine->updateModel(*model) || !sweep(*engine, full))
			return false;
		if (midiPath.empty())
			return wavPath.empty() && !lidClosed && !boardSolo && stringProfile.empty();
		if (lidClosed || boardSolo || !stringProfile.empty())
		{
			if (!stringProfile.empty())
			{
				using namespace instrument;
				const bool solo = stringProfile == "tarab-solo";
				const bool close = stringProfile == "tarab-close";
				const bool sympathetic = stringProfile == "tarab" || solo || close;
				const bool support = stringProfile == "sitar-plate";
				const auto set = stringProfile == "guitar" ? ClassicalGuitar : stringProfile == "harp" ? WireHarp :
					stringProfile == "violin" ? Violin : (sympathetic || support || stringProfile == "sitar") ? Sitar : GenericStrings;
				if (lidClosed || boardSolo || set == GenericStrings)
					return false;
				settings.values.at("m1_shape") = 0.0f;
				settings.values.at("m1_string_set") = set;
				settings.values.at("m1_tarab_enabled") = sympathetic;
				settings.values.at("m1_tarab_solo") = solo;
				if (close)
					settings.values.at("m1_tarab_level") = piano::LISTENING_TARAB_GAIN_DB;
				if (support)
					settings.values.at("m1_string_bridge") = GuitarWithJawari;
				settings.values.at("m1_material") = set == ClassicalGuitar ? MATERIAL_NYLON : set == WireHarp ? MATERIAL_BRASS : MATERIAL_STEEL;
				settings.values.at("m1_exciter") = set == Violin ? ExciterBow : ExciterPluck;
			}
			settings.values.at("m1_lid_closed") = lidClosed;
			settings.values.at("m1_board_solo") = boardSolo;
			if (!instrument::NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || !engine->updateModel(*model))
				return false;
		}
		return playFile(*engine, midiPath, wavPath);
	}
}
