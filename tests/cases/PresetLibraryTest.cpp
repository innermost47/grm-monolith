// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/PresetLibraryTest.h"
#include <array>
#include <cstdio>
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include "models/ModuleGeom.hpp"
#include "models/LfoTarget.hpp"
#include "support/ListeningCopy.h"
#include "core/Tuning.h"
#include "support/BandEnergy.h"
#include "support/PitchDetector.h"
#include "support/OfflineRenderer.h"
#include <juce_core/juce_core.h>
#include "core/CoreConstants.hpp"
#include "core/ParameterRegistry.h"
#include "core/PresetLibrary.h"
#include "core/PresetState.h"

namespace grmtest
{
	namespace
	{
		// Correlation of a contour with itself, lag steps later.
		double correlation(const std::vector<double> &values, std::size_t lag)
		{
			const std::size_t count = values.size() - lag;
			double x = 0.0, y = 0.0, xx = 0.0, yy = 0.0, xy = 0.0;
			for (std::size_t i = 0; i < count; ++i)
			{
				const double a = values[i], b = values[i + lag];
				x += a, y += b, xx += a * a, yy += b * b, xy += a * b;
			}
			const double n = static_cast<double>(count);
			return (n * xy - x * y) / std::sqrt((n * xx - x * x) * (n * yy - y * y));
		}

		// Render both versions in one file so the listening gain is identical.
		bool compareDidgeridoo(const char *path, bool tongue = false, bool calls = false)
		{
			using namespace instrument;
			auto xml = juce::parseXML(juce::File::getCurrentWorkingDirectory().getChildFile("assets/presets/Didgeridoo.grmpreset"));
			if (!xml)
				return false;
			PresetState::upgrade(*xml);
			RenderScenario phrase;
			for (auto *param : xml->getChildWithTagNameIterator(APVTS_PARAM_TAG))
				phrase.parameterOverrides.emplace_back(param->getStringAttribute(APVTS_PARAM_ID).toStdString(),
					static_cast<float>(param->getDoubleAttribute(APVTS_PARAM_VALUE)));
			phrase.durationSeconds = 6.0;
			OfflineRenderer renderer;
			if (path == nullptr)
			{
				phrase.events = {ScenarioEvent::noteOn(0, 36, 0.72f), ScenarioEvent::noteOff(1.75, 36),
					ScenarioEvent::noteOn(2, 38, 0.72f), ScenarioEvent::noteOff(3.75, 38),
					ScenarioEvent::noteOn(4, 43, 0.72f), ScenarioEvent::noteOff(5.75, 43)};
				auto audio = renderer.render(phrase);
				// Strongest 2 Hz band of the drone range in a half-second window.
				const auto fundamentalOf = [&phrase](const std::vector<float> &take, double start)
				{
					double fundamental = 0.0, peak = -240.0;
					for (int hz = 52; hz <= 120; hz += 2)
					{
						const double level = BandEnergy::spectrumDb(take, phrase.sampleRate, start, 0.5, hz, hz + 2);
						if (level > peak)
						{
							peak = level;
							fundamental = hz;
						}
					}
					return fundamental;
				};
				bool balanced = true;
				for (int i = 0; i < 3; ++i)
				{
					const auto first = static_cast<std::size_t>((2 * i + 0.5) * phrase.sampleRate);
					const auto last = first + static_cast<std::size_t>(phrase.sampleRate);
					const double reference = 10.0 * std::log10(2.0 * static_cast<double>(last - first));
					const double drone = BandEnergy::db(audio, phrase.sampleRate, BandEnergy::Band::Below, 160, first, last) - reference;
					const double breath = BandEnergy::db(audio, phrase.sampleRate, BandEnergy::Band::Above, 2000, first, last) - reference;
					std::printf("    Didgeridoo take %d, bass %.1f, upper band %.1f dBFS\n", i, drone, breath);
					// Bright vowels carry harmonics above 2 kHz. Measure energy
					// between partials separately from energy in the partials.
					const auto spectrum = [&](double lo, double hi)
					{
						return BandEnergy::spectrumDb(audio, phrase.sampleRate, 2 * i + 0.5, 0.5, lo, hi);
					};
					const double fundamental = fundamentalOf(audio, 2 * i + 0.5);
					if (fundamental == 0.0)
						return false;
					for (int n : {6, 8})
					{
						const double f = fundamental * n;
						const double harmonic = spectrum(f - 16, f + 16);
						const double gap = spectrum(f + 0.4 * fundamental, f + 0.6 * fundamental);
						std::printf("    H%d %.1f dB relative to bass, gap %.1f dB below H%d\n", n, harmonic - drone, harmonic - gap, n);
						balanced &= harmonic > drone - 25 && harmonic > gap + 10;
					}
					balanced &= drone > -40 && breath < drone;
					// The drone, not the empty bore, plays the keyboard note.
					std::vector<double> mono;
					for (std::size_t frame = first; frame < last; ++frame)
						mono.push_back(audio[2 * frame]);
					const double note = Tuning::noteFrequency(std::array{36, 38, 43}[static_cast<std::size_t>(i)]);
					const double cents = 1200.0 * std::log2(PitchDetector::detect(mono, phrase.sampleRate, note) / note);
					std::printf("    Drone %.1f cents from the note\n", cents);
					balanced &= std::abs(cents) < 15.0;
				}
				// One held factory note with Call at zero. Two full cycles of the
				// Vowel LFO, harmonic band energy relative to the fundamental band.
				// The reference recording gives -1.3 and -12.1 dB, see docs/DIDJ-02.md.
				phrase.events = {ScenarioEvent::noteOn(0, 36, 0.72f), ScenarioEvent::noteOff(5.75, 36)};
				auto demo = renderer.render(phrase);
				const double held = fundamentalOf(demo, 0.5);
				const auto band = [&](double lo, double hi)
				{
					return BandEnergy::spectrumDb(demo, phrase.sampleRate, 0.25, 5.0, lo * held, hi * held)
						- BandEnergy::spectrumDb(demo, phrase.sampleRate, 0.25, 5.0, 0.5 * held, 1.5 * held);
				};
				const double middle = band(3.5, 12.5), upper = band(12.5, 40.5);
				std::printf("    Held drone H4-12 %.1f dB, H13-40 %.1f dB relative to H1\n", middle, upper);
				balanced &= middle > -6.0 && upper > -17.0;
				// The output stage must not flatten the drone, or it loses its upper partials.
				float peak = 0.0f;
				for (float sample : demo)
					peak = std::max(peak, std::abs(sample));
				std::printf("    Held drone peak %.2f\n", peak);
				balanced &= peak < OUTPUT_CEILING_KNEE * 1.2;
				// The mouth must be heard moving: the reference swings by 12 dB around 1 kHz.
				std::vector<double> formant;
				for (double at = 0.4; at < 5.4; at += 0.1)
					formant.push_back(BandEnergy::spectrumDb(demo, phrase.sampleRate, at, 0.1, 700, 1300));
				std::sort(formant.begin(), formant.end());
				const double swing = formant[formant.size() * 9 / 10] - formant[formant.size() / 10];
				std::printf("    Mouth swing around 1 kHz %.1f dB\n", swing);
				balanced &= swing > 5.0;
				// The vowel sweep must not come back identical one LFO 1 cycle later.
				std::vector<double> contour;
				for (double at = 0.4; at < 5.4; at += 0.1)
					contour.push_back(BandEnergy::spectrumDb(demo, phrase.sampleRate, at, 0.1, 400, 1000));
				const double repeat = correlation(contour, 25);
				std::printf("    Vowel contour repeats at 2.5 s with correlation %.2f\n", repeat);
				balanced &= repeat < 0.7;
				if (const auto *demoPath = std::getenv("GRM_DIDJ_PULSE"))
				{
					// The held note, then the same note with two vocal gestures
					// and one breath. Keep the LFO running.
					phrase.events.push_back(ScenarioEvent::parameterChange(0.75, "m1_lip_call", 0.8f));
					phrase.events.push_back(ScenarioEvent::parameterChange(1.5, "m1_lip_call", 0.0f));
					phrase.events.push_back(ScenarioEvent::parameterChange(2.0, "m1_lip_nose", 1.0f));
					phrase.events.push_back(ScenarioEvent::parameterChange(2.5, "m1_lip_nose", 0.0f));
					phrase.events.push_back(ScenarioEvent::parameterChange(3.0, "m1_lip_interval", static_cast<float>(12 * std::log2(1.5))));
					phrase.events.push_back(ScenarioEvent::parameterChange(3.0, "m1_lip_call", 0.9f));
					phrase.events.push_back(ScenarioEvent::parameterChange(4.5, "m1_lip_call", 0.0f));
					const auto gestures = renderer.render(phrase);
					demo.insert(demo.end(), gestures.begin(), gestures.end());
					return ListeningCopy::write(demo, ListeningCopy::file(demoPath)) && balanced;
				}
				if (const auto *bodyPath = std::getenv("GRM_DIDJ_BODY"))
				{
					phrase.events = {ScenarioEvent::noteOn(0, 38, 0.72f), ScenarioEvent::noteOff(5.75, 38)};
					phrase.parameterOverrides.emplace_back("m1_lfo_target", 0.0f);
					phrase.parameterOverrides.emplace_back("m1_lip_amount", 1.0f);
					for (int i = 0; i < 3; ++i)
						phrase.events.push_back(ScenarioEvent::parameterChange(i * 2, "m1_lip_vowel", static_cast<float>(i) * 0.5f));
					const auto vowels = renderer.render(phrase);
					audio.insert(audio.end(), vowels.begin(), vowels.end());
					return ListeningCopy::write(audio, ListeningCopy::file(bodyPath)) && balanced;
				}
				return balanced;
			}
			if (calls)
			{
				phrase.durationSeconds = 8.0;
				phrase.parameterOverrides.insert(phrase.parameterOverrides.end(), {
					{"m1_lfo_target", 0.0f}, {"m1_2_lfo_target", 0.0f}, {"m1_3_lfo_target", 0.0f},
					{"m1_lip_call", 0.0f}, {"m1_lip_interval", -12.0f}});
				phrase.events = {ScenarioEvent::noteOn(0, 38, 0.72f),
					ScenarioEvent::parameterChange(2, "m1_lip_interval", static_cast<float>(12 * std::log2(1.5))),
					ScenarioEvent::parameterChange(3, "m1_lip_interval", static_cast<float>(12 * std::log2(2.5))),
					ScenarioEvent::parameterChange(4, "m1_lip_nose", 1.0f),
					ScenarioEvent::parameterChange(4.5, "m1_lip_nose", 0.0f),
					ScenarioEvent::parameterChange(5, "m1_lip_call", 0.0f),
					ScenarioEvent::noteOff(5.75, 38), ScenarioEvent::noteOn(6, 38, 0.4f),
					ScenarioEvent::noteOff(6.5, 38), ScenarioEvent::noteOn(6.75, 38, 1.0f),
					ScenarioEvent::noteOff(7.5, 38)};
				auto audio = renderer.render(phrase);
				phrase.events.push_back(ScenarioEvent::parameterChange(1, "m1_lip_call", 1.0f));
				const auto coupled = renderer.render(phrase);
				phrase.parameterOverrides.emplace_back("m1_lip_phonation", 0.0f);
				const auto previous = renderer.render(phrase);
				if (audio == coupled || previous == coupled)
					return false;
				audio.insert(audio.end(), previous.begin(), previous.end());
				audio.insert(audio.end(), coupled.begin(), coupled.end());
				return std::all_of(audio.begin(), audio.end(), [](float v) { return std::isfinite(v); }) &&
					ListeningCopy::write(audio, ListeningCopy::file(path));
			}
			// Restore the original factory settings for the archived DIDJ-01 comparisons.
			phrase.parameterOverrides.insert(phrase.parameterOverrides.end(), {
				{"m1_geom", static_cast<float>(GEOM_OPEN_TUBE)}, {"m1_size", 2.1255691f}, {"m1_thickness", 0.013601342f},
				{"m1_pos", 0.33842215f}, {"m1_pickup", 0.21372487f}, {"m1_lfo_target", static_cast<float>(LfoPosition)},
				{"m1_lfo_depth", 0.15868248f}, {"m1_lfo_sync", 1.0f}, {"m1_lfo_rate", 0.76049f},
				{"m1_lip_vowel", 0.2113175f}, {"m1_lip_amount", 0.42206156f}, {"m1_lip_call", 0.69440967f}, {"m1_3_lfo_target", static_cast<float>(LfoCall)}, {"m1_out_mix", 0.51705813f}});
			phrase.parameterOverrides.emplace_back("m1_lip_phonation", 0.0f);
			phrase.parameterOverrides.emplace_back("m1_lip_didj", 0.0f);
			phrase.parameterOverrides.emplace_back("m2_geom", static_cast<float>(GEOM_MEMBRANE));
			if (tongue)
			{
				std::vector<float> audio;
				for (bool solo : {true, false})
				{
					auto take = phrase;
					take.events = {ScenarioEvent::noteOn(0, 38, 0.72f), ScenarioEvent::noteOff(5.5, 38)};
					if (solo)
					{
						take.parameterOverrides.insert(take.parameterOverrides.end(), {
							{"m2_geom", static_cast<float>(GEOM_OFF)}, {"m1_lfo_target", static_cast<float>(LfoNone)}, {"m1_2_lfo_target", static_cast<float>(LfoNone)},
							{"m1_3_lfo_target", static_cast<float>(LfoNone)}, {"m1_lip_call", 0.0f}, {"m1_lip_amount", 1.0f}, {"m1_lip_vowel", 0.0f}});
						for (int i = 1; i <= 4; ++i)
							take.events.push_back(ScenarioEvent::parameterChange(i, "m1_lip_vowel", static_cast<float>(std::min(i, 4 - i)) * 0.5f));
						take.events.push_back(ScenarioEvent::parameterChange(5, "m1_lip_nose", 1));
					}
					else
						take.parameterOverrides.insert(take.parameterOverrides.end(), {
							{"m1_lip_vowel", 0.5f}, {"m1_4_lfo_target", static_cast<float>(LfoVowel)}, {"m1_4_lfo_depth", 1.0f}, {"m1_4_lfo_rate", 0.5f}});
					const auto old = renderer.render(take);
					take.parameterOverrides.emplace_back("m1_lip_didj", 1.0f);
					const auto current = renderer.render(take);
					if (old == current)
						return false;
					audio.insert(audio.end(), old.begin(), old.end());
					audio.insert(audio.end(), current.begin(), current.end());
				}
				return ListeningCopy::write(audio, ListeningCopy::file(path));
			}
			phrase.events = {ScenarioEvent::noteOn(0, 38, 0.72f), ScenarioEvent::noteOff(2, 38),
				ScenarioEvent::noteOn(2.5, 38, 0.55f), ScenarioEvent::noteOff(3, 38),
				ScenarioEvent::noteOn(3.25, 45, 0.8f), ScenarioEvent::noteOff(3.75, 45),
				ScenarioEvent::noteOn(4, 38, 0.7f), ScenarioEvent::noteOff(5.5, 38)};
			auto after = renderer.render(phrase);
			phrase.parameterOverrides.emplace_back("m2_geom", static_cast<float>(GEOM_OFF));
			auto before = renderer.render(phrase);
			if (after == before)
				return false;
			before.insert(before.end(), after.begin(), after.end());
			return std::all_of(before.begin(), before.end(), [](float v) { return std::isfinite(v); }) &&
				ListeningCopy::write(before, ListeningCopy::file(path));
		}

		bool expect(bool condition, const char *what)
		{
			std::printf("    [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		void addParam(juce::XmlElement &xml, const char *id, float value)
		{
			auto *param = xml.createNewChildElement(instrument::APVTS_PARAM_TAG);
			param->setAttribute(instrument::APVTS_PARAM_ID, id);
			param->setAttribute(instrument::APVTS_PARAM_VALUE, value);
		}

		juce::XmlElement state(float tension)
		{
			juce::XmlElement xml("PARAMETERS");
			addParam(xml, "m1_tension", tension);
			return xml;
		}

		float valueOf(const juce::XmlElement &xml, const char *id, float missing)
		{
			const auto *param = xml.getChildByAttribute(instrument::APVTS_PARAM_ID, id);
			return param != nullptr ? static_cast<float>(param->getDoubleAttribute(instrument::APVTS_PARAM_VALUE)) : missing;
		}

		bool presetLeavesSession()
		{
			using namespace instrument;
			bool automatable = false;
			for (const auto &def : ParameterRegistry::definitions())
				automatable |= def.id == SEQ_MIDI_MODE_ID && def.type == ParamType::Choice && def.session;
			bool ok = expect(automatable && !ParameterRegistry::isSession("m1_tension"),
							 "the MIDI mode is a parameter (automatable) of the session, a body's tension of the sound");

			auto playing = state(80.0f);
			addParam(playing, SEQ_MIDI_MODE_ID, static_cast<float>(SEQ_MIDI_MODE_PATTERNS));
			const auto saved = PresetState::sound(playing);
			ok &= expect(valueOf(*saved, "m1_tension", -1.0f) == 80.0f && valueOf(*saved, SEQ_MIDI_MODE_ID, -1.0f) == -1.0f,
						 "a saved preset keeps the sound, not the MIDI mode");

			auto older = state(3048.0f);
			addParam(older, SEQ_MIDI_MODE_ID, static_cast<float>(SEQ_MIDI_MODE_NOTES)); // a preset saved before the filter
			PresetState::keepSession(older, playing);
			ok &= expect(valueOf(older, "m1_tension", -1.0f) == 3048.0f &&
							 valueOf(older, SEQ_MIDI_MODE_ID, -1.0f) == static_cast<float>(SEQ_MIDI_MODE_PATTERNS),
						 "loading a preset changes the sound and leaves the MIDI mode as it is");
			return ok;
		}
	}

	bool PresetLibraryTest::run()
	{
		const auto folder = juce::File::createTempFile("grm-presets");
		const instrument::PresetLibrary library(folder, instrument::PresetLibrary::Removal::Permanently);
		bool ok = true;
		auto legacy = state(80.0f);
		instrument::PresetState::upgrade(legacy);
		ok &= expect(valueOf(legacy, "m1_lip_didj", -1.0f) == 0.0f, "old sounds keep their vowel tract");
		ok &= expect(valueOf(legacy, "m1_lip_phonation", -1.0f) == 0.0f, "old sounds keep their lip call");
		ok &= expect(compareDidgeridoo(nullptr), "Didgeridoo keeps a dominant drone across three notes");
		if (const auto *path = std::getenv("GRM_DIDJ02_AB"))
			ok &= expect(compareDidgeridoo(path, false, true), "Didgeridoo without voice, previous call and coupled call");
		if (const auto *path = std::getenv("GRM_DIDJ01_AB"))
			ok &= expect(compareDidgeridoo(path, true), "Didgeridoo tongue solo and with membrane");
		if (const auto *path = std::getenv("GRM_DIDJ_AB"))
			ok &= expect(compareDidgeridoo(path), "Didgeridoo before and after the Beta membrane");

		ok &= expect(library.names().isEmpty(), "a new user folder holds no preset");
		ok &= expect(library.write("Snare", state(3048.0f)) && library.write("Deep Pad", state(80.0f)), "two presets saved");
		ok &= expect(library.names() == juce::StringArray{"Deep Pad", "Snare"}, "listed by name");

		const auto read = library.read("Snare");
		const auto expected = state(3048.0f);
		ok &= expect(read != nullptr && read->isEquivalentTo(&expected, false), "read back unchanged");

		ok &= expect(library.write("Kick: 22/in", state(569.0f)) && library.read("Kick: 22/in") != nullptr,
					 "a name the file system refuses is made legal, and found again by the same name");
		ok &= expect(!library.write("   ", state(1.0f)), "an empty name is refused");
		ok &= expect(library.read("Nothing") == nullptr, "a missing preset gives nothing");

		ok &= expect(library.rename("Snare", "Tight Snare") && !library.exists("Snare") && library.exists("Tight Snare") &&
						 library.read("Tight Snare")->isEquivalentTo(&expected, false),
					 "a renamed preset keeps its sound under its new name only");
		ok &= expect(!library.rename("Tight Snare", "Deep Pad") && library.exists("Tight Snare"),
					 "a rename onto another preset's name is refused, both kept");
		ok &= expect(library.rename("Tight Snare", "TIGHT SNARE") && library.names().contains("TIGHT SNARE"),
					 "a change of case alone renames");
		ok &= expect(!library.rename("Nothing", "Something") && !library.rename("Deep Pad", "  "),
					 "a missing preset or an empty name cannot be renamed");
		const auto replaced = state(120.0f);
		ok &= expect(library.write("Deep Pad", replaced) && library.read("Deep Pad")->isEquivalentTo(&replaced, false) &&
						 library.names().size() == 3,
					 "saving under an existing name replaces that preset");
		ok &= expect(library.remove("Deep Pad") && !library.exists("Deep Pad") && library.names().size() == 2,
					 "a deleted preset leaves the list");
		ok &= expect(!library.remove("Deep Pad"), "a missing preset cannot be deleted");

		folder.deleteRecursively();
		ok &= presetLeavesSession();
		return ok;
	}
}
