// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/tuning/TuningLibrary.h"
#include "core/gestures/KnobWriter.h"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/TemperamentConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr const char *FILE_TAG = "TUNING", *TONIC = "tonic";
	}

	TuningLibrary::TuningLibrary(juce::File folder, PresetLibrary::Removal removal) : library(std::move(folder), removal) {}

	TuningProfile TuningLibrary::capture(const State &state, int module)
	{
		const juce::String prefix(ParameterRegistry::modulePrefix(module));
		const auto read = [&](const std::string &suffix) { return state.getRawParameterValue(prefix + juce::String(suffix))->load(); };
		TuningProfile scale;
		scale.tonic = juce::roundToInt(read(temperament::TONIC_ID));
		for (int d = 0; d < OCTAVE_SEMITONES; ++d)
			scale.commas[static_cast<std::size_t>(d)] = read(temperament::degreeId(d));
		return scale;
	}

	void TuningLibrary::apply(State &state, int module, const TuningProfile &scale)
	{
		const KnobWriter knobs(state, ParameterRegistry::modulePrefix(module));
		if (scale.tonic != TuningProfile::ANY_TONIC)
			knobs.place(temperament::TONIC_ID, scale.tonic);
		for (int d = 0; d < OCTAVE_SEMITONES; ++d)
			knobs.place(juce::String(temperament::degreeId(d)), scale.commas[static_cast<std::size_t>(d)]);
	}

	bool TuningLibrary::save(const juce::String &name, const TuningProfile &scale) const
	{
		juce::XmlElement file(FILE_TAG);
		file.setAttribute(TONIC, scale.tonic);
		for (int d = 0; d < OCTAVE_SEMITONES; ++d)
			file.setAttribute(juce::String(temperament::degreeId(d)), scale.commas[static_cast<std::size_t>(d)]);
		return library.write(name, file);
	}

	std::optional<TuningProfile> TuningLibrary::read(const juce::String &name) const
	{
		const auto file = library.read(name);
		if (file == nullptr || !file->hasTagName(FILE_TAG))
			return std::nullopt;
		TuningProfile scale;
		scale.name = scale.shortName = PresetLibrary::legalName(name).toStdString();
		scale.tonic = juce::jlimit(static_cast<int>(TuningProfile::ANY_TONIC), OCTAVE_SEMITONES - 1, file->getIntAttribute(TONIC, TuningProfile::ANY_TONIC));
		for (int d = 0; d < OCTAVE_SEMITONES; ++d)
			scale.commas[static_cast<std::size_t>(d)] = juce::jlimit(-temperament::MAX_COMMAS, temperament::MAX_COMMAS, file->getDoubleAttribute(juce::String(temperament::degreeId(d))));
		return scale;
	}
}
