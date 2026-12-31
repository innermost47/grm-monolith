// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/VocalTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "core/projects/PresetState.h"
#include "core/exciters/SungPitch.h"
#include "core/bodies/topologies/VocalTractTopology.h"
#include "core/player/voice/FoldMuscles.h"
#include "core/player/BreathConstants.hpp"
#include "core/player/Physiques.hpp"
#include "core/player/Player.h"
#include "core/winds/MouthConstants.hpp"
#include "core/player/AirwayAcoustics.h"
#include "core/player/voice/Articulators.h"
#include "core/player/Mouth.h"
#include "core/player/voice/VocalAnatomy.hpp"
#include "core/player/voice/SingerAirways.h"
#include "models/gestures/LfoTarget.hpp"
#include "models/RenderScenario.hpp"
#include "support/measure/AllocationTracker.h"
#include "support/measure/BandEnergy.h"
#include "support/render/OfflineRenderer.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr double RATE = DEFAULT_SAMPLE_RATE;

		// The mouth of a singer on a vowel (0..1 from a to u) and a note, as a voice holds it.
		AirwayModes mouthOf(int who, double vowel, double hz)
		{
			BodyModuleParams p;
			p.geom = GEOM_VOCAL_TRACT;
			p.exciter = ExciterVoice;
			p.singer = who;
			p.size = vocal::TRACT_LENGTHS[who];
			p.mouth = Mouth::vowel(vowel);
			return Articulators::settled(p, hz);
		}

		void setMouth(RenderScenario &s, MouthGesture gesture)
		{
			for (int t = LfoJaw; t < LfoJaw + mouth::COUNT; ++t)
				s.parameterOverrides.push_back({std::string("m1_") + mouth::of(t).id, static_cast<float>(*gesture.organ(t))});
		}

		// The matter of the mouth: a tongue keeps its volume, a moving airway is followed exactly, nothing allocates.
		bool matter()
		{
			double worst = 0.0, spilled = 0.0;
			MouthGesture gesture = Mouth::vowel(0.0);
			AirwayModes modes = SingerAirways::get().rest(SingerMan);
			bool quiet = true;
			for (int i = 0; i < 400; ++i)
			{
				// Every organ on its own slow way, over its whole travel, then a jump now and then.
				for (int t = LfoJaw; t < LfoJaw + mouth::COUNT; ++t)
					*gesture.organ(t) = 0.5 + 0.5 * std::sin(0.013 * (1 + t - LfoJaw) * (i + (i % 97 == 0 ? 40 : 0)) + t);
				const auto shape = Mouth::airway(i / 97 % SINGER_COUNT, gesture);
				AllocationTracker::begin();
				AirwayAcoustics::follow(shape, modes);
				quiet &= !AllocationTracker::end();
				const auto fresh = AirwayAcoustics::solve(shape);
				for (int k = 0; k < fresh.count; ++k)
					{
					// What the glottis hears of itself and what reaches the lips, against the strongest resonance.
					const auto through = [k](const AirwayModes &m) { return m.glottis[k] * m.radiated[k]; };
					double strongest = 0.0;
					for (int j = 0; j < fresh.count; ++j)
						strongest = std::max(strongest, std::abs(fresh.glottis[j] * fresh.radiated[j]));
					worst = std::max({worst, std::abs(modes.hz[k] / fresh.hz[k] - 1.0), std::abs(through(modes) - through(fresh)) / strongest});
				}
			}
			// Width summed along the tongue: what it heaps up in front leaves the throat.
			const auto width = [](const MouthGesture &g)
			{
				double sum = 0.0;
				const auto shape = Mouth::airway(SingerMan, g);
				for (int i = 9; i < 37; ++i)
					sum += std::sqrt(shape.area[i]) * shape.step;
				return sum;
			};
			MouthGesture flat, front;
			flat.height = 0.0;
			front.height = 0.4;
			front.tongue = 0.6;
			spilled = std::abs(width(front) / width(flat) - 1.0);
			std::printf("  mouth: followed within %.1e of a fresh solution, tongue volume kept within %.1f %%, no allocation %d\n", worst, 100.0 * spilled, quiet);
			return worst < 1e-3 && spilled < 0.05 && quiet;
		}

		// The airway that comes out of the gestures must ring where its author computed it to (Story 2008, table I).
		bool airway()
		{
			constexpr double PUBLISHED[][3] = {{694.0, 942.0, 2948.0}, {565.0, 1595.0, 2200.0}, {325.0, 2139.0, 2976.0}, {557.0, 709.0, 3176.0}, {314.0, 702.0, 2298.0}};
			double worst = 0.0;
			for (int v = 0; v < anatomy::VOWELS; ++v)
			{
				const auto modes = mouthOf(SingerMan, static_cast<double>(v) / (anatomy::VOWELS - 1), 50.0);
				for (int k = 0; k < 3; ++k)
					worst = std::max(worst, std::abs(modes.hz[k] / PUBLISHED[v][k] - 1.0));
			}
			std::printf("  tract resonances: worst %.1f %% from Story's\n", 100.0 * worst);
			return worst < 0.10;
		}

		// The masses and springs the muscles give, against Titze & Story (2002) at 24 % of each.
		bool muscles()
		{
			const auto f = FoldMuscles::hold(physique::PEOPLE[SingerMan].folds, 0.24, 0.24);
			const double error = std::max({std::abs(f.lowerMass / 0.0619e-3 - 1.0), std::abs(f.upperMass / 0.0879e-3 - 1.0),
				std::abs(f.lowerSpring / 102.94 - 1.0), std::abs(f.upperSpring / 146.1 - 1.0), std::abs(f.link / 6.739 - 1.0)});
			std::printf("  folds: worst %.2f %% from Titze and Story's\n", 100.0 * error);
			return error < 0.01;
		}

		struct Sung { double pitch = 0.0, regular = 0.0, twice = 0.0, closed = 0.0; };

		// How alike a signal is to itself one period later (1: the same).
		double likeness(const std::vector<double> &x, double lag)
		{
			const int whole = static_cast<int>(lag);
			const double part = lag - whole;
			double cross = 0.0, first = 1e-30, second = 1e-30;
			for (std::size_t i = 0; i + static_cast<std::size_t>(whole) + 1 < x.size(); ++i)
			{
				const double later = x[i + static_cast<std::size_t>(whole)] * (1.0 - part) + x[i + static_cast<std::size_t>(whole) + 1] * part;
				cross += x[i] * later;
				first += x[i] * x[i];
				second += later * later;
			}
			return cross / std::sqrt(first * second);
		}

		Sung hold(int who, double hz, double vowel, vocal::Throat throat = vocal::ClearThroat)
		{
			Player singer(1);
			singer.take(who, breath::FULL, RATE);
			singer.shape(mouthOf(who, vowel, hz));
			const double smaller = physique::smaller(who);
			singer.sing(hz, 3.0, vocal::GAP_PRESSED * smaller, 0.0);
			singer.constrict(vocal::SQUEEZES[throat].rate, vocal::SQUEEZES[throat].apart * smaller);
			std::vector<double> flow;
			flow.reserve(static_cast<std::size_t>(RATE));
			AllocationTracker::begin();
			for (int i = 0; i < RATE; ++i)
				if (const double u = singer.sung(1.0, std::min(1.0, i / (0.05 * RATE))); i > 0.6 * RATE)
					flow.push_back(u);
			if (AllocationTracker::end())
				return {};
			const auto [least, most] = std::minmax_element(flow.begin(), flow.end());
			Sung sung;
			sung.closed = 1.0 - std::max(0.0, *least) / *most;
			double mean = 0.0;
			for (double u : flow)
				mean += u / static_cast<double>(flow.size());
			for (double &u : flow)
				u -= mean;
			for (double cents = -60.0; cents <= 60.0; cents += 4.0)
				if (const double ratio = std::exp2(cents / CENTS_PER_OCTAVE), alike = likeness(flow, RATE / (hz * ratio)); alike > sung.regular)
				{
					sung.regular = alike;
					sung.pitch = cents;
				}
			sung.twice = likeness(flow, 2.0 * RATE / hz);
			return sung;
		}

		// Nothing plays the pulses: the folds must start by themselves, close, and hold the note over each singer's range.
		bool folds()
		{
			struct Range { int who; double low, high; };
			double worstPitch = 0.0, worstRegular = 1.0, worstClosed = 1.0;
			for (const auto &[who, low, high] : {Range{SingerMan, 82.4, 440.0}, Range{SingerWoman, 196.0, 880.0}, Range{SingerChild, 262.0, 880.0}})
				for (double hz = low; hz <= high * 1.01; hz *= std::exp2(5.0 / SEMITONES_PER_OCTAVE))
					for (double vowel : {0.0, 0.25, 1.0})
					{
						const auto sung = hold(who, hz, vowel);
						worstPitch = std::max(worstPitch, std::abs(sung.pitch));
						worstRegular = std::min(worstRegular, sung.regular);
						worstClosed = std::min(worstClosed, sung.closed);
						if (sung.regular < 0.9 || std::abs(sung.pitch) > 25.0)
							std::printf("  %s %.0f Hz vowel %.2f: %.0f cents, regular %.2f\n", vocal::SINGERS[who], hz, vowel, sung.pitch, sung.regular);
					}
			std::printf("  folds: worst %.0f cents, regular %.2f, closed %.2f\n", worstPitch, worstRegular, worstClosed);
			return worstPitch <= 25.0 && worstRegular > 0.85 && worstClosed > 0.85;
		}

		bool migration()
		{
			juce::XmlElement state("PARAMETERS");
			auto *param = state.createNewChildElement(APVTS_PARAM_TAG);
			param->setAttribute(APVTS_PARAM_ID, "m1_exciter");
			param->setAttribute(APVTS_PARAM_VALUE, static_cast<int>(ExciterVoice));
			// Saved before the harmonic knob: its LFO-to-LFO targets sat one index lower.
			const auto target = [&state](const char *id, int value)
			{
				auto *lfo = state.createNewChildElement(APVTS_PARAM_TAG);
				lfo->setAttribute(APVTS_PARAM_ID, id);
				lfo->setAttribute(APVTS_PARAM_VALUE, value);
				return lfo;
			};
			auto *shape = target("m1_lfo_target", LfoShape);
			auto *amount = target("m1_2_lfo_target", LfoVowelAmount);
			auto *rate = target("m1_3_lfo_target", LfoHarmonic);
			auto *depth = target("m2_lfo_target", LfoHarmonic + LFOS_PER_MODULE);
			PresetState::upgrade(state);
			if (shape->getIntAttribute(APVTS_PARAM_VALUE) != LfoShape || amount->getIntAttribute(APVTS_PARAM_VALUE) != LfoVowelAmount
				|| rate->getIntAttribute(APVTS_PARAM_VALUE) != LfoRateBase || depth->getIntAttribute(APVTS_PARAM_VALUE) != LfoDepthBase)
				return false;
			auto *first = state.getChildByAttribute(APVTS_PARAM_ID, "m1_voice_style");
			auto *next = state.getChildByAttribute(APVTS_PARAM_ID, "m2_voice_style");
			if (!(first && next && first->getIntAttribute(APVTS_PARAM_VALUE) == vocal::Legacy &&
				  next->getIntAttribute(APVTS_PARAM_VALUE) == vocal::Choir))
				return false;
			// Saved with the harmonic knob but before the mouth size: one index lower still.
			juce::XmlElement recent("PARAMETERS");
			auto *harmonic = recent.createNewChildElement(APVTS_PARAM_TAG);
			harmonic->setAttribute(APVTS_PARAM_ID, "m1_" + juce::String(vocal::HARMONIC_ID));
			harmonic->setAttribute(APVTS_PARAM_VALUE, 8);
			auto *speed = recent.createNewChildElement(APVTS_PARAM_TAG);
			speed->setAttribute(APVTS_PARAM_ID, "m1_lfo_target");
			speed->setAttribute(APVTS_PARAM_VALUE, static_cast<int>(LfoMouth));
			PresetState::upgrade(recent);
			if (speed->getIntAttribute(APVTS_PARAM_VALUE) != LfoRateBase)
				return false;
			first->setAttribute(APVTS_PARAM_VALUE, static_cast<int>(vocal::Overtone));
			PresetState::upgrade(state);
			// A current sound is left as saved.
			return first->getIntAttribute(APVTS_PARAM_VALUE) == vocal::Overtone && rate->getIntAttribute(APVTS_PARAM_VALUE) == LfoRateBase;
		}

		RenderScenario phrase(vocal::Style style, float shape)
		{
			RenderScenario s;
			s.parameterOverrides = {{"m1_geom", static_cast<float>(GEOM_VOCAL_TRACT)},
				{"m1_size", static_cast<float>(VocalTractTopology::REFERENCE_LENGTH)},
				{"m1_exciter", static_cast<float>(ExciterVoice)}, {"m1_voice_style", static_cast<float>(style)},
				{"m2_geom", 0.0f}, {"m1_out_mix", 1.0f}};
			setMouth(s, Mouth::vowel(shape));
			s.events = {ScenarioEvent::noteOn(0, 45, 0.9f)};
			return s;
		}

		bool vowels()
		{
			const auto ratio = [](const RenderScenario &s)
			{
				const auto out = OfflineRenderer().render(s);
				const auto first = static_cast<std::size_t>(s.sampleRate / 2);
				return BandEnergy::db(out, s.sampleRate, BandEnergy::Band::Above, 6000.0, first)
					- BandEnergy::totalDb(out, first);
			};
			bool pass = true;
			for (float shape : {0.0f, 0.25f, 0.5f, 0.75f, 1.0f})
			{
				const auto legacy = ratio(phrase(vocal::Legacy, shape));
				const auto choir = ratio(phrase(vocal::Choir, shape));
				std::printf("  shape %.2f >6 kHz legacy %.1f dB choir %.1f dB\n", shape, legacy, choir);
				pass &= std::isfinite(choir) && choir < legacy - 15.0;
			}
			return pass;
		}

		bool focus()
		{
			double worst = 0.0;
			for (double hz = 750.0; hz < 2100.0; hz += 50.0)
			{
				BodyModuleParams p;
				p.geom = GEOM_VOCAL_TRACT;
				p.exciter = ExciterVoice;
				p.vocal.style = vocal::Overtone;
				p.size = vocal::TRACT_LENGTHS[SingerMan];
				p.harmonic = 10.0;
				worst = std::max(worst, std::abs(Articulators::settled(p, 0.1 * hz).hz[1] / hz - 1.0));
			}
			auto s = phrase(vocal::Overtone, 0.5f);
			s.durationSeconds = 2.0;
			s.events.push_back(ScenarioEvent::parameterChange(1.0, std::string("m1_") + vocal::HARMONIC_ID, 12.0f));
			const auto out = OfflineRenderer().render(s);
			const auto db = [&](double t, int harmonic)
			{
				return BandEnergy::spectrumDb(out, s.sampleRate, t, 0.4, 110.0 * harmonic - 10.0, 110.0 * harmonic + 10.0);
			};
			const double first = db(0.5, 10) - db(0.5, 12);
			const double next = db(1.5, 12) - db(1.5, 10);
			const double drone = std::abs(db(0.5, 1) - db(1.5, 1));
			std::printf("  focus within %.2f %%, H10 over H12 %.1f dB, then H12 over H10 %.1f dB, drone delta %.1f dB\n", 100.0 * worst, first, next, drone);
			return worst < 0.02 && first > 6.0 && next > 6.0 && drone < 3.0;
		}

		// The more the arytenoids leak, the more breath is heard between the harmonics. The larynx alone, on a pitch that
		// neither drifts nor vibrates: at the 40th harmonic a singer's own drift would pass for breath.
		bool air()
		{
			constexpr double BREATH = 3.0, HALF_GAP = 3e-5, FROM_HZ = 2700.0, TO_HZ = 5500.0, PITCH_SEARCH = 0.005;
			bool pass = true;
			for (const auto &[who, hz] : {std::pair{SingerMan, 110.0}, std::pair{SingerWoman, 220.0}})
			{
				double previous = -1e9, first = 0.0;
				std::printf("  breath against the harmonics, %s:", vocal::SINGERS[who]);
				for (int index = 0; index < vocal::AIR_COUNT; ++index)
				{
					Player singer(5);
					singer.take(who, breath::FULL, RATE);
					singer.shape(mouthOf(who, 0.25, hz));
					singer.sing(hz, BREATH, HALF_GAP, vocal::AIR_LEAK[index]);
					std::vector<float> change;
					double before = 0.0;
					for (int i = 0; i < static_cast<int>(3.0 * RATE); ++i)
					{
						const double flow = singer.sung(1.0, 1.0);
						change.insert(change.end(), 2, static_cast<float>((flow - before) / vocal::TYPICAL_FLOW)); // both ears
						before = flow;
					}
					const auto power = [&](double centre, double halfWidth) 
					{
						double sum = 0.0; // several stretches: a leak that small is lost in the chance of one
						for (double from = 0.5; from < 2.5; from += 0.6)
							sum += std::pow(10.0, 0.1 * BandEnergy::spectrumDb(change, RATE, from, 0.6, centre - halfWidth, centre + halfWidth));
						return sum;
					};
					double sung = hz, loudest = 0.0;
					const int probe = static_cast<int>(FROM_HZ / hz); // a high harmonic tells the pitch finely
					for (double ratio = 1.0 - PITCH_SEARCH; ratio <= 1.0 + PITCH_SEARCH; ratio += 0.05 * PITCH_SEARCH)
						if (const double level = power(probe * hz * ratio, 2.0); level > loudest)
						{
							loudest = level;
							sung = hz * ratio;
						}
					double breath = 0.0, tone = 0.0;
					for (int n = static_cast<int>(FROM_HZ / hz) + 1; n * hz < TO_HZ; ++n)
					{
						breath += power((n + 0.5) * sung, 6.0);
						tone += power(n * sung, 6.0);
					}
					const double ratio = 10.0 * std::log10(breath / tone);
					std::printf(" %.1f", ratio);
					pass &= ratio > previous - 1.5;
					previous = ratio;
					if (index == 0)
						first = ratio;
				}
				std::printf(" dB from clean to whispery\n");
				pass &= first < -12.0 && previous > first + 6.0; // at least twice as wide
			}
			return pass;
		}

		// Held for ever, a note empties the lungs: it weakens, the singer breathes in, and sings on. Endless, it never does.
		bool breath()
		{
			constexpr double START = 0.35, LONGEST = 30.0; // of the air, s: a short phrase tells enough
			struct Phrase { double sung = 0.0, weakest = 1.0, intake = 0.0, taken = 0.0, noise = 0.0, tone = 0.0; };
			const auto hold = [&](int who, double hz, Breathing habit)
			{
				Player singer(1);
				singer.take(who, START, RATE);
				singer.breathe(habit);
				singer.shape(mouthOf(who, 0.25, hz));
				const double smaller = physique::smaller(who);
				Phrase phrase;
				double before = 0.0, slow = 0.0, early = 0.0;
				bool drawn = false;
				for (int i = 0; i < static_cast<int>(LONGEST * RATE); ++i)
				{
					if (i % 512 == 0)
						singer.sing(hz, 3.0, 2.2e-5 * smaller, vocal::AIR_LEAK[2]);
					const double flow = singer.sung(1.0, 1.0), change = flow - before;
					before = flow;
					if (singer.chest().inhaling())
					{
						drawn = true;
						phrase.intake += 1.0 / RATE;
						phrase.taken -= flow / RATE;
						phrase.noise += change * change;
						continue;
					}
					if (drawn)
						break;
					phrase.sung += 1.0 / RATE;
					phrase.tone += change * change;
					slow += (change * change - slow) / (0.1 * RATE);
					if (i == static_cast<int>(RATE))
						early = slow;
					else if (i > RATE)
						phrase.weakest = std::min(phrase.weakest, slow / early);
				}
				phrase.noise = 10.0 * std::log10(phrase.noise / std::max(phrase.intake * RATE, 1.0) / (phrase.tone / (phrase.sung * RATE)) + 1e-30);
				return phrase;
			};
			bool pass = true;
			for (const auto &[who, hz] : {std::pair{SingerMan, 110.0}, std::pair{SingerWoman, 220.0}, std::pair{SingerChild, 330.0}})
			{
				const auto p = hold(who, hz, RunsOut);
				std::printf("  %-6s sings %.1f s, weakens to %.1f dB, breathes in %.2f L in %.2f s at %.1f dB\n", vocal::SINGERS[who], p.sung,
					10.0 * std::log10(p.weakest), 1000.0 * p.taken, p.intake, p.noise);
				pass &= p.sung > 5.0 && p.sung < LONGEST - 1.0 && p.weakest < 0.7 && p.intake > 0.2 && p.intake < 1.5 && p.noise < 5.0;
			}
			// The next note begins on what the last one left, and a silence gives some back.
			Player singer(1);
			singer.take(SingerMan, START, RATE);
			singer.breathe(RunsOut);
			singer.shape(mouthOf(SingerMan, 0.25, 110.0));
			singer.sing(110.0, 3.0, vocal::GAP_PRESSED, 0.0);
			for (int i = 0; i < static_cast<int>(RATE); ++i)
				singer.sung(1.0, 1.0);
			const double left = singer.chest().air();
			singer.take(SingerMan, breath::FULL, RATE);
			pass &= left < START && singer.chest().air() == left;
			for (int i = 0; i < static_cast<int>(0.2 * RATE); ++i)
				singer.rest();
			pass &= singer.chest().air() > left + 0.05;
			const auto endless = hold(SingerMan, 110.0, EndlessBreath);
			return pass && endless.intake == 0.0 && endless.weakest > 0.7;
		}

		// An LFO on the harmonic sweeps the focus while the note is held, as a singer's tongue does.
		bool sweep()
		{
			const auto render = [](float depth)
			{
				auto s = phrase(vocal::Overtone, 0.5f);
				s.durationSeconds = 2.0;
				s.parameterOverrides.push_back({"m1_lfo_target", static_cast<float>(LfoHarmonic)});
				s.parameterOverrides.push_back({"m1_lfo_wave", 3.0f}); // square: two settled harmonics
				s.parameterOverrides.push_back({"m1_lfo_rate", 0.5f});
				s.parameterOverrides.push_back({"m1_lfo_depth", depth});
				return OfflineRenderer().render(s);
			};
			// The square LFO holds 10 + 6 = H16 for one second, then 10 - 6 = H4.
			const auto balance = [](const std::vector<float> &out, double t)
			{
				const auto db = [&](int n) { return BandEnergy::spectrumDb(out, DEFAULT_SAMPLE_RATE, t, 0.4, 110.0 * n - 10.0, 110.0 * n + 10.0); };
				return db(16) - db(4);
			};
			const auto still = render(0.0f), swept = render(1.0f);
			const double fixed = std::abs(balance(still, 0.4) - balance(still, 1.4));
			const double moving = std::abs(balance(swept, 0.4) - balance(swept, 1.4));
			std::printf("  H16 over H4 change between the LFO halves: still %.1f dB, LFO %.1f dB\n", fixed, moving);
			return fixed < 6.0 && moving > 12.0;
		}

		// Kargyraa: the slack folds above answer every other puff, and the voice drops an octave by itself.
		bool throats()
		{
			int dropped = 0, notes = 0;
			bool straight = true;
			for (double hz : {73.4, 87.3, 98.0, 116.5, 130.8, 155.6})
			{
				const auto growl = hold(SingerMan, hz, 0.25, vocal::Kargyraa), clear = hold(SingerMan, hz, 0.25), squeezed = hold(SingerMan, hz, 0.25, vocal::Squeezed);
				std::printf("  %.0f Hz one period / two periods alike: kargyraa %.2f / %.2f, clear %.2f, squeezed %.2f\n", hz, growl.regular, growl.twice, clear.regular, squeezed.regular);
				++notes;
				dropped += growl.twice > 0.8 && growl.twice > growl.regular + 0.05;
				straight &= clear.regular > 0.9 && squeezed.regular > 0.9;
			}
			return straight && dropped >= notes - 1;
		}

		// A man, a woman and a child hold the same note on the vowel of "bet": the pitch stays, the formants rise.
		bool singers()
		{
			bool pass = true;
			double below = 0.0;
			for (int who = 0; who < SINGER_COUNT; ++who)
			{
				const double second = mouthOf(who, 0.25, 220.0).hz[1];
				auto s = phrase(vocal::Solo, 0.25f);
				s.parameterOverrides.push_back({"m1_voice_singer", static_cast<float>(who)});
				s.parameterOverrides.push_back({"m1_size", static_cast<float>(vocal::TRACT_LENGTHS[who])});
				s.events = {ScenarioEvent::noteOn(0, 57, 0.9f)};
				const auto out = OfflineRenderer().render(s);
				const auto db = [&](double from, double to) { return BandEnergy::spectrumDb(out, s.sampleRate, 0.6, 0.4, from, to); };
				const double formant = db(second - 200.0, second + 200.0), valley = db(second * 1.2, second * 1.2 + 400.0);
				const double tone = db(210.0, 230.0), beside = db(265.0, 285.0);
				std::printf("  %-6s F2 at %.0f Hz, %.0f dB over the valley above, fundamental %.0f dB over its side\n", vocal::SINGERS[who], second, formant - valley, tone - beside);
				pass &= second > below && formant > valley + 3.0 && tone - beside > 20.0;
				below = second;
			}
			return pass;
		}

		// Humming: behind nearly shut lips the voice dies, unless the soft palate drops and lets the nose sing.
		bool nose()
		{
			const auto render = [](double velum)
			{
				auto s = phrase(vocal::Solo, 0.0f);
				MouthGesture shut;
				shut.jaw = shut.lips = 0.0;
				shut.velum = velum;
				setMouth(s, shut);
				return OfflineRenderer().render(s);
			};
			const auto shut = render(0.0), open = render(1.0);
			const auto first = static_cast<std::size_t>(DEFAULT_SAMPLE_RATE / 2);
			const double gained = BandEnergy::totalDb(open, first) - BandEnergy::totalDb(shut, first);
			// On a high note the ear opens a singing mouth, never one that hums.
			BodyModuleParams high;
			high.geom = GEOM_VOCAL_TRACT;
			high.exciter = ExciterVoice;
			high.vocal.style = vocal::Solo;
			high.singer = SingerWoman;
			high.size = vocal::TRACT_LENGTHS[SingerWoman];
			high.mouth.jaw = high.mouth.lips = 0.0;
			const double hummed = Articulators::settled(high, 700.0).hz[0];
			high.mouth.lips = 0.4;
			const double sung = Articulators::settled(high, 700.0).hz[0];
			std::printf("  humming, the nose gives back %.1f dB; on a 700 Hz note, first resonance %.0f Hz shut, %.0f Hz parted\n", gained, hummed, sung);
			return gained > 6.0 && gained < 30.0 && hummed < 400.0 && sung > 700.0;
		}

		// A singer who breathes in time does it before the third bar, mouth shut, and nothing clicks on the way.
		bool inTime()
		{
			auto s = phrase(vocal::Solo, 0.0f);
			s.durationSeconds = 5.0;
			s.playing = true;
			s.parameterOverrides.push_back({std::string("m1_") + breath::PARAMETER, static_cast<float>(CircularBreath)});
			const auto out = OfflineRenderer().render(s);
			const auto level = [&](double from, double to, bool edges)
			{
				double sum = 0.0;
				const auto a = static_cast<std::size_t>(from * s.sampleRate), b = static_cast<std::size_t>(to * s.sampleRate);
				for (auto i = a; i < b; ++i)
				{
					const double x = edges ? out[2 * i] - 2.0 * out[2 * i + 2] + out[2 * i + 4] : out[2 * i];
					sum += x * x;
				}
				return 10.0 * std::log10(sum / (b - a) + 1e-30);
			};
			constexpr double BAR = 4.0, STEP = 0.02;
			const double before = level(2.5, 3.4, false), during = level(BAR - 0.25, BAR - 0.12, false), after = level(BAR + 0.15, BAR + 0.8, false);
			double sharpest = -300.0;
			for (double t = BAR - 0.5; t < BAR + 0.3; t += STEP)
				sharpest = std::max(sharpest, level(t, t + STEP, true));
			sharpest -= level(2.5, 3.4, true);
			std::printf("  in time: %.1f dB while breathing in, %.1f dB once back, sharpest edge %.1f dB over the voice's\n", during - before, after - before, sharpest);
			return during - before < -6.0 && during - before > -36.0 && std::abs(after - before) < 3.0 && sharpest < 12.0; // the breath itself is sharper than a vowel; a click was 20 dB and more
		}

		// A sound saved with a vowel knob puts its organs where that vowel had them, and its LFO goes on moving the mouth.
		bool openedMouths()
		{
			juce::XmlElement state("PARAMETERS");
			const auto add = [&state](const char *id, double value)
			{
				auto *param = state.createNewChildElement(APVTS_PARAM_TAG);
				param->setAttribute(APVTS_PARAM_ID, id);
				param->setAttribute(APVTS_PARAM_VALUE, value);
				return param;
			};
			add("m2_geom", GEOM_VOCAL_TRACT);
			add("m2_shape", 0.5);
			add("m2_lfo_depth", 0.5);
			auto *lfo = add("m2_lfo_target", LfoShape);
			auto *other = add("m1_lfo_target", LfoShape);
			PresetState::upgrade(state);
			const auto value = [&](const char *id) { return state.getChildByAttribute(APVTS_PARAM_ID, id)->getDoubleAttribute(APVTS_PARAM_VALUE); };
			const auto wanted = Mouth::vowel(0.5);
			return std::abs(value("m2_mouth_tongue") - wanted.tongue) < 1e-6 && std::abs(value("m2_mouth_height") - wanted.height) < 1e-6
				&& mouth::isOrgan(lfo->getIntAttribute(APVTS_PARAM_VALUE)) && value("m2_lfo_depth") > 0.1 && other->getIntAttribute(APVTS_PARAM_VALUE) == LfoShape;
		}

		// A singer reaches the note from below, then moves around it: vibrato for a clear voice, drift only for a straight one.
		bool livingPitch()
		{
			struct Swing { double first = 0.0, low = 1e9, high = -1e9; };
			const auto sing = [](double vibratoCents)
			{
				SungPitch pitch;
				pitch.start(0, 220.0, vibratoCents, DEFAULT_SAMPLE_RATE);
				Swing swing;
				for (int i = 0; i < 3.0 * DEFAULT_SAMPLE_RATE; ++i)
				{
					const double cents = CENTS_PER_OCTAVE * std::log2(pitch.next() / 220.0);
					if (i == 0)
						swing.first = cents;
					if (i > 1.0 * DEFAULT_SAMPLE_RATE)
					{
						swing.low = std::min(swing.low, cents);
						swing.high = std::max(swing.high, cents);
					}
				}
				return swing;
			};
			const auto solo = sing(vocal::SOLO_VIBRATO_CENTS), straight = sing(0.0);
			std::printf("  pitch starts %.0f cents off, vibrato %.0f to %.0f cents, straight %.0f to %.0f\n", solo.first, solo.low, solo.high, straight.low, straight.high);
			return solo.first < -40.0 && solo.high > 40.0 && solo.high < 80.0 && solo.low < -40.0 && solo.low > -80.0
				&& straight.high > 5.0 && straight.high < 30.0;
		}
	}

	bool VocalTest::run()
	{
		const bool tube = airway(), tissue = muscles(), voice = folds(), breathy = air(), human = livingPitch(), lungs = breath();
		const bool older = migration(), clean = vowels(), focused = focus(), swept = sweep(), people = singers(), growls = throats();
		std::printf("  airway %d muscles %d folds %d air %d living pitch %d lungs %d\n", tube, tissue, voice, breathy, human, lungs);
		std::printf("  compatibility %d vowels %d focus %d sweep %d singers %d throats %d\n", older, clean, focused, swept, people, growls);
		const bool flesh = matter(), nasal = nose(), upgraded = openedMouths(), musical = inTime();
		std::printf("  mouth %d nose %d vowel knobs converted %d breath in time %d\n", flesh, nasal, upgraded, musical);
		return flesh && nasal && upgraded && musical && tube && tissue && voice && breathy && human && lungs && older && clean && focused && swept && people && growls;
	}
}
