// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/tuning/TuningProfilesTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include "core/modules/ParameterRegistry.h"
#include "core/projects/PresetState.h"
#include "core/tuning/TemperamentConstants.hpp"
#include "core/tuning/TuningProfiles.h"

namespace grmtest
{
	bool TuningProfilesTest::run()
	{
		using namespace instrument;
		bool ok = true;
		const auto check = [&](bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			ok &= condition;
		};
		const auto &all = TuningProfiles::all();
		const auto cents = [&](const char *button, int degree)
		{
			const auto found = std::find_if(all.begin(), all.end(), [&](const auto &p) { return p.shortName == button; });
			return found == all.end() ? NAN : 100.0 * degree + temperament::COMMA_CENTS * found->commas[static_cast<std::size_t>(degree)];
		};
		const auto is = [&](const char *button, int degree, double expected, double tolerance = 0.05)
		{ return std::abs(cents(button, degree) - expected) < tolerance; };

		bool whole = true;
		std::set<std::string> names;
		for (const auto &p : all)
		{
			whole &= names.insert(p.name).second && p.commas[0] == 0.0 && p.shortName.size() <= 9;
			for (std::size_t d = 0; d < p.commas.size(); ++d)
				whole &= std::abs(p.commas[d]) <= temperament::MAX_COMMAS && (d == 0 || cents(p.shortName.c_str(), static_cast<int>(d)) > cents(p.shortName.c_str(), static_cast<int>(d) - 1));
		}
		check(whole, "every scale rises from its tonic, within the reach of the knobs");
		check(is("Just", 4, 386.31) && is("Just", 7, 701.96) && is("Just", 8, 813.69) && is("Just", 10, 1017.60), "just intonation: the ratios of the svaras");
		check(is("Pythag.", 1, 90.22) && is("Pythag.", 6, 611.73) && is("Pythag.", 8, 792.18) && is("Pythag.", 11, 1109.78), "Pythagorean: a chain of pure fifths");
		check(is("Meantone", 2, 193.157) && is("Meantone", 4, 386.31) && is("Meantone", 7, 696.58) && is("Meantone", 8, 772.63), "meantone: pure thirds, a tone of 193.16 cents");
		check(is("Rast", 4, 350.0) && is("Rast", 11, 1050.0) && is("Bayati", 2, 150.0), "Arabic maqamat: the quarter tones");
		check(is("Rast TR", 4, 17 * 1200.0 / 53) && is("Rast TR", 11, 48 * 1200.0 / 53) && is("U\xC5\x9F\xC5\x9F\x61k", 1, 113.2) && is("U\xC5\x9F\xC5\x9F\x61k", 4, 384.9) &&
				  is("U\xC5\x9F\xC5\x9F\x61k", 5, 498.1), "Turkish makams: the commas of Arel, Ezgi and Uzdilek");
		check(is("Shur", 2, 135.0) && is("Shur", 3, 295.0) && is("Slendro", 2, 233.8), "Shur after Farhat, slendro after Kunst");

		// What 0.6.4 saved: one scale, no tonic.
		const auto put = [](juce::XmlElement &xml, const std::string &id, double value)
		{
			auto *param = xml.createNewChildElement(APVTS_PARAM_TAG);
			param->setAttribute(APVTS_PARAM_ID, juce::String(id));
			param->setAttribute(APVTS_PARAM_VALUE, value);
		};
		const auto read = [](const juce::XmlElement &xml, const std::string &id)
		{
			const auto *param = xml.getChildByAttribute(APVTS_PARAM_ID, juce::String(id));
			return param == nullptr ? std::nan("") : param->getDoubleAttribute(APVTS_PARAM_VALUE);
		};
		juce::XmlElement old("SOUND");
		for (int d = 0; d < OCTAVE_SEMITONES; ++d)
			put(old, temperament::degreeId(d), 0.25 * d - 1.0);
		PresetState::upgrade(old);
		bool shared = true;
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const auto prefix = ParameterRegistry::modulePrefix(m);
			shared &= read(old, prefix + temperament::TONIC_ID) == 0.0;
			for (int d = 0; d < OCTAVE_SEMITONES; ++d)
				shared &= read(old, prefix + temperament::degreeId(d)) == 0.25 * d - 1.0;
		}
		check(shared, "a sound of 0.6.4 gives its scale to every module");
		for (auto *param : old.getChildWithTagNameIterator(APVTS_PARAM_TAG))
			if (param->getStringAttribute(APVTS_PARAM_ID) == juce::String("m2_" + temperament::degreeId(3)))
				param->setAttribute(APVTS_PARAM_VALUE, 2.0);
		PresetState::upgrade(old);
		check(read(old, "m2_" + temperament::degreeId(3)) == 2.0, "once only: what was tuned since stays");
		return ok;
	}
}
