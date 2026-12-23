// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/LightTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/BodyConstants.hpp"
#include "core/Engine.h"
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "core/Tuning.h"
#include "light/LightBoard.h"
#include "light/PitchColour.h"
#include "models/ExciterType.hpp"
#include "models/ModuleGeom.hpp"
#include "support/ExactSpectrum.h"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double LISTENED = 0.05; // s, about what the meter averages

		bool expect(bool right, const char *format, double a = 0.0, double b = 0.0)
		{
			std::printf("    [%s] ", right ? "ok" : "FAIL");
			std::printf(format, a, b);
			std::printf("\n");
			return right;
		}

		// One string alone, dry, and what its window would be told.
		struct Rig
		{
			std::unique_ptr<Engine> engine = std::make_unique<Engine>();
			std::unique_ptr<Model> model = std::make_unique<Model>();
			SoundLight seen;
			int pictures = 0;
			double power = 0.0; // of the last moments rendered
			std::vector<double> sound; // all that was rendered last, on the left

			explicit Rig(int geom = GEOM_STRING, int exciter = ExciterPluck, int body = BodyNone)
			{
				auto s = ParameterRegistry::defaults();
				s.values["m1_geom"] = static_cast<float>(geom);
				s.values["m1_exciter"] = static_cast<float>(exciter);
				s.values[std::string("m1_") + body::KIND_ID] = static_cast<float>(body);
				s.values["m2_geom"] = 0.0f;
				s.values["m1_out_mix"] = 0.5f;
				s.values["m1_distance"] = 1.0f; // m, where it is heard as loud as its meter shows
				s.values["coup_1_2"] = 0.0f;
				s.values[ROOM_ON_ID] = 0.0f;
				engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
				NetworkSolver::solve(s, DEFAULT_SAMPLE_RATE, *model);
				engine->updateModel(*model);
			}

			void play(double seconds, int block = RENDER_BLOCK_SIZE)
			{
				juce::AudioBuffer<float> buffer(RENDER_CHANNELS, block);
				pictures = 0;
				sound.clear();
				const int blocks = static_cast<int>(seconds * DEFAULT_SAMPLE_RATE / block), last = std::max(1, static_cast<int>(LISTENED * DEFAULT_SAMPLE_RATE / block));
				double sum = 0.0;
				for (int b = 0; b < blocks; ++b)
				{
					buffer.clear();
					engine->render(buffer);
					sound.insert(sound.end(), buffer.getReadPointer(0), buffer.getReadPointer(0) + block);
					if (b >= blocks - last)
						for (int i = 0; i < block; ++i)
							for (int c = 0; c < RENDER_CHANNELS; ++c)
								sum += static_cast<double>(buffer.getSample(c, i)) * buffer.getSample(c, i);
					if (const auto *now = engine->readLight())
					{
						seen = *now;
						++pictures;
					}
				}
				power = sum / (last * block);
			}

			double whole() const
			{
				double sum = 0.0;
				for (const auto &pitch : seen.modules[0].pitches)
					sum += pitch.power;
				return sum;
			}

			float at(double hz) const
			{
				float most = 0.0f;
				const int middle = light::pitchOf(hz);
				for (int p = middle - 1; p <= middle + 1; ++p)
					most = std::max(most, seen.modules[0].pitches[static_cast<std::size_t>(p)].power);
				return most;
			}
		};

		bool followsTheSound()
		{
			Rig rig;
			rig.play(0.3);
			bool ok = expect(rig.whole() == 0.0, "nothing shines in silence");
			const double low = Tuning::noteFrequency(57), high = Tuning::noteFrequency(64);
			rig.engine->noteOn(57, 0.8f);
			rig.play(0.4);
			const double gap = 10.0 * std::log10(rig.whole() / rig.power);
			ok &= expect(std::abs(gap) < 3.0, "as much light as sound, %.1f dB apart", gap);
			const auto &pitches = rig.seen.modules[0].pitches;
			const auto brightest = std::max_element(pitches.begin(), pitches.end(), [](const auto &a, const auto &b) { return a.power < b.power; });
			const double partial = brightest->hz / low;
			ok &= expect(brightest->mode < 8 && std::abs(partial - (brightest->mode + 1)) < 0.1, "its brightest light is mode %.0f of the string, at %.2f times the note", brightest->mode + 1.0, partial);
			ok &= expect(rig.seen.modules[0].strokes == 1 && rig.seen.modules[1].strokes == 0, "one stroke was counted, none on a module that is off");
			const float before = rig.at(high);
			rig.engine->noteOn(64, 0.8f);
			rig.play(0.3);
			ok &= expect(rig.at(high) > 100.0f * before && rig.at(low) > 0.0f, "a second note shines beside the first");
			rig.engine->noteOff(57);
			rig.engine->noteOff(64);
			rig.play(6.0);
			ok &= expect(rig.whole() < 1e-8, "the light dies with the sound");
			return ok;
		}

		// On a body, the partials that shine are those the body sends, as loud as it sends them.
		bool throughItsBody()
		{
			constexpr double WINDOW = 0.08, SEEN_DB = -30.0;
			constexpr int KEY = 57;
			bool ok = true;
			for (int body : {static_cast<int>(BodySitar), static_cast<int>(BodyGuitar)})
			{
				Rig rig(GEOM_STRING, ExciterPluck, body);
				rig.engine->noteOn(KEY, 0.8f);
				rig.play(0.4);
				const auto length = static_cast<std::size_t>(WINDOW * DEFAULT_SAMPLE_RATE);
				std::vector<double> last(rig.sound.end() - static_cast<std::ptrdiff_t>(length), rig.sound.end());
				for (std::size_t i = 0; i < length; ++i)
					last[i] *= 0.5 - 0.5 * std::cos(2.0 * PI * static_cast<double>(i) / static_cast<double>(length));
				const auto spectrum = ExactSpectrum::power(last);
				const auto heardAt = [&](double hz)
				{
					double sum = 0.0;
					for (int bin = -2; bin <= 2; ++bin)
						sum += spectrum[static_cast<std::size_t>(std::lround(hz * WINDOW)) + bin];
					return sum;
				};
				const auto &pitches = rig.seen.modules[0].pitches;
				double most = 0.0, worst = 0.0;
				for (const auto &pitch : pitches)
					most = std::max(most, static_cast<double>(pitch.power));
				std::vector<double> gaps;
				for (const auto &pitch : pitches)
					if (pitch.power > most * std::pow(10.0, SEEN_DB / 10.0) && pitch.loudest > 0.9f * pitch.power)
						gaps.push_back(10.0 * std::log10(heardAt(pitch.hz) / pitch.power));
				double mean = 0.0;
				for (const double gap : gaps)
					mean += gap / static_cast<double>(gaps.size());
				for (const double gap : gaps)
					worst = std::max(worst, std::abs(gap - mean));
				ok &= expect(gaps.size() >= 5 && worst < 3.0, "%.0f partials through a body: the light of each is within %.1f dB of its sound", static_cast<double>(gaps.size()), worst);
			}
			return ok;
		}

		bool everyBlockSize()
		{
			bool ok = true;
			for (int block : {32, 256, 2048})
			{
				Rig rig;
				rig.engine->noteOn(57, 0.8f);
				rig.play(1.0, block);
				const double wanted = std::min(60.0, DEFAULT_SAMPLE_RATE / block);
				ok &= expect(rig.pictures > 0.9 * wanted && rig.pictures < 1.1 * wanted, "blocks of %.0f samples: %.0f pictures a second", block, rig.pictures);
			}
			return ok;
		}

		bool everyBody()
		{
			bool ok = true;
			for (int geom = GEOM_STRING; geom <= GEOM_VOCAL_TRACT; ++geom)
				for (int exciter : {static_cast<int>(ExciterStrike), static_cast<int>(isAirColumn(geom) ? ExciterLips : geom == GEOM_VOCAL_TRACT ? ExciterVoice : ExciterBow)})
				{
					Rig rig(geom, exciter);
					rig.engine->noteOn(48, 0.8f);
					rig.play(0.35);
					const double gap = 10.0 * std::log10((rig.whole() + 1e-12) / (rig.power + 1e-12));
					if (std::abs(gap) > 2.5)
						ok = expect(false, "body %.0f: light and sound are %.1f dB apart", geom, gap);
				}
			return expect(ok, "every body shines, struck or blown");
		}

		bool colours()
		{
			using light::PitchColour;
			bool ok = true;
			double closest = 10.0;
			for (int key = 60; key < 72; ++key)
			{
				const double hz = Tuning::noteFrequency(key);
				ok &= std::abs(std::remainder(PitchColour::hueOf(hz) - PitchColour::hueOf(2.0 * hz), 2.0 * PI)) < 1e-9;
				const auto c = PitchColour::of(hz);
				ok &= std::min({c.r, c.g, c.b}) >= 0.0f && std::max({c.r, c.g, c.b}) <= 1.0f && std::max({c.r, c.g, c.b}) > 0.3f;
				closest = std::min(closest, std::abs(std::remainder(PitchColour::hueOf(hz) - PitchColour::hueOf(Tuning::noteFrequency(key + 1)), 2.0 * PI)));
			}
			return expect(ok && closest > 0.15, "an octave keeps its colour, neighbours are %.0f degrees apart at least", closest * 180.0 / PI);
		}

		bool board()
		{
			Rig rig;
			light::LightBoard window;
			SolvedBodies bodies;
			std::copy(std::begin(rig.model->modules), std::end(rig.model->modules), std::begin(bodies.modules));
			window.rest(bodies);
			const auto lit = [](const auto &levels) { return *std::max_element(levels.begin(), levels.end()); };
			bool ok = expect(lit(window[0].resting) == 1.0f && lit(window[1].resting) == 0.0f, "a body at rest has the colours of its modes, none has none");
			rig.play(0.1);
			window.take(&rig.seen, 0.02);
			rig.engine->noteOn(57, 1.0f);
			rig.play(0.2);
			window.take(&rig.seen, 0.02);
			ok &= expect(window[0].ages[0] == 0.0 && window[0].ages[1] < 0.0 && lit(window[0].level) > 0.5f, "a stroke starts a ring, and a loud note is bright: %.2f", lit(window[0].level));
			const double wanted = Tuning::noteFrequency(57);
			ok &= expect(std::abs(window[0].fundamental / wanted - 1.0) < 0.02, "the string is read at %.1f Hz for %.1f Hz", window[0].fundamental, wanted);
			window.take(nullptr, 0.5);
			return expect(window[0].ages[0] == 0.5, "the ring ages with time") && ok;
		}
	}

	bool LightTest::run()
	{
		std::printf("--- %s ---\n", name());
		const bool ok = followsTheSound() & throughItsBody() & everyBlockSize() & everyBody() & colours() & board();
		std::printf("--- %s: %s\n", name(), ok ? "PASSED" : "FAILED");
		return ok;
	}
}
