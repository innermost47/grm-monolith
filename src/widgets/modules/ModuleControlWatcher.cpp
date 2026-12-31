// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "models/strings/StringSet.hpp"
#include "widgets/modules/ModuleControlWatcher.h"
#include "core/bodies/BodyConstants.hpp"
#include "core/modules/ModuleControls.h"
#include "core/modules/ModulePower.hpp"
#include "core/strings/StringRules.hpp"
#include "core/engine/CoreConstants.hpp"
#include "core/drums/DrumConstants.hpp"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/FluteConstants.hpp"
#include "core/winds/Flutes.h"
#include "core/winds/ReedKnobs.hpp"
#include "core/drums/JingleConstants.hpp"
#include "core/modules/ModuleInstrument.h"
#include "models/bodies/ModuleGeom.hpp"
#include "models/bodies/ExciterType.hpp"
#include "core/winds/VocalConstants.hpp"
#include "core/winds/MouthConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/sympathetic/TarabConstants.hpp"
#include <algorithm>

namespace
{
	constexpr const char *SNARES = "snares"; // how hard they are pressed on the head
	constexpr const char *WATCHED[] = {"geom", instrument::power::ID, "exciter", "keytrack", "keyboard", instrument::SEQ_ROUTE_ID, instrument::AUTO_TANPURA_ID, instrument::vocal::STYLE_ID, "string_set", "string_bridge", instrument::tarab::ENABLE_ID, instrument::body::KIND_ID, instrument::body::WOOD_ID, instrument::body::CARRIER_ID, instrument::courses::MATTER_ID, "material", instrument::body::LISTEN_ID, "shape", instrument::drums::PARAMETER, instrument::jingles::PARAMETER, instrument::flutes::PARAMETER, instrument::reeds::PARAMETER, instrument::flutes::NATURAL_ID, instrument::flutes::PIPES_ID, SNARES, instrument::flutes::VIBRATO_ID, instrument::vocal::MOUTH_KEYS_ID, instrument::vocal::WORD_KEYS_ID};
}

ModuleControlWatcher::ModuleControlWatcher(juce::AudioProcessorValueTreeState &state, const juce::String &modulePrefix, std::function<void()> changed)
	: apvts(state), prefix(modulePrefix), onChange(std::move(changed))
{
	module = apvts.getParameter(prefix + "geom") != nullptr;
	if (!module)
		return;
	for (const auto *suffix : WATCHED)
		apvts.addParameterListener(prefix + suffix, this);
	pickup = read(instrument::body::LISTEN_ID, 1.0f) < 1.0f;
	snares = read(SNARES, 0.0f) > 0.0f;
	vibrato = read(instrument::flutes::VIBRATO_ID, 0.0f) > 0.0f;
}

void ModuleControlWatcher::parameterChanged(const juce::String &id, float value)
{
	// Sliding from the string to its body changes nothing here until one of them is no longer heard.
	if (id.endsWith(instrument::body::LISTEN_ID) && pickup.exchange(value < 1.0f) == (value < 1.0f))
		return;
	if (id.endsWith(juce::String("_") + SNARES) && snares.exchange(value > 0.0f) == (value > 0.0f))
		return;
	if (id.endsWith(instrument::flutes::VIBRATO_ID) && vibrato.exchange(value > 0.0f) == (value > 0.0f))
		return;
	triggerAsyncUpdate();
}

ModuleControlWatcher::~ModuleControlWatcher()
{
	cancelPendingUpdate();
	if (!module)
		return;
	for (const auto *suffix : WATCHED)
		apvts.removeParameterListener(prefix + suffix, this);
}

int ModuleControlWatcher::read(const char *suffix) const
{
	const auto *value = apvts.getRawParameterValue(prefix + suffix);
	return value != nullptr ? static_cast<int>(std::lround(value->load())) : 0;
}

float ModuleControlWatcher::read(const char *suffix, float none) const
{
	const auto *value = apvts.getRawParameterValue(prefix + suffix);
	return value != nullptr ? value->load() : none;
}

bool ModuleControlWatcher::isPiano() const { return instrument::courses::isPiano(stringSet(), exciter(), read("shape", 0.0f)); }
bool ModuleControlWatcher::takesBody() const { return hasStringOptions() && (!isPiano() || stringSet() == instrument::PianoStrings); }

bool ModuleControlWatcher::hasBody() const { return takesBody() && instrument::body::known(read(instrument::body::KIND_ID)); }

int ModuleControlWatcher::body() const
{
	return instrument::power::soundingBody(static_cast<float>(read(instrument::power::ID)), read("geom"));
}

int ModuleControlWatcher::drum() const { return read(instrument::drums::PARAMETER); }

juce::String ModuleControlWatcher::instrument() const { return bodyOff() ? juce::String("Off") : asleep(); }

juce::String ModuleControlWatcher::asleep() const
{
	return read("geom") == instrument::GEOM_OFF ? juce::String() : juce::String(instrument::ModuleInstrument::name([this](const std::string &suffix) { return read(suffix.c_str(), 0.0f); }));
}

juce::String ModuleControlWatcher::instrumentId() const
{
	return bodyOff() ? juce::String() : juce::String(instrument::ModuleInstrument::id([this](const std::string &suffix) { return read(suffix.c_str(), 0.0f); }));
}

bool ModuleControlWatcher::hasStringOptions() const
{
	return module && instrument::strings::present(body(), read("keytrack") != 0);
}

bool ModuleControlWatcher::hasTarab() const { return hasStringOptions() && (read(instrument::tarab::ENABLE_ID) != 0 || instrument::courses::hasChikari(static_cast<instrument::StringSet>(stringSet()))); }

bool ModuleControlWatcher::hasPlayOptions() const
{
	return module && !bodyOff() && body() != instrument::GEOM_STRING;
}

bool ModuleControlWatcher::usesLips() const
{
	return module && read("exciter") == instrument::ExciterLips;
}

bool ModuleControlWatcher::hasMouth() const
{
	return module && (body() == instrument::GEOM_VOCAL_TRACT || usesLips());
}

bool ModuleControlWatcher::hasSnares() const
{
	return module && instrument::drivesSnareUnit(body());
}

bool ModuleControlWatcher::bodyOff() const
{
	return body() == instrument::GEOM_OFF;
}

bool ModuleControlWatcher::hasDirectInput() const
{
	return read("keyboard") != 0 || read(instrument::SEQ_ROUTE_ID) != 0 ||
		playsItself();
}

bool ModuleControlWatcher::isTanpura() const { return instrument::strings::isTanpura(hasStringOptions(), read("string_set")); }
bool ModuleControlWatcher::playsItself() const { return isTanpura() && read(instrument::AUTO_TANPURA_ID) != 0; }

bool ModuleControlWatcher::blows() const
{
	const int by = exciter();
	return module && !bodyOff() && (by == instrument::ExciterVoice || by == instrument::ExciterLips || by == instrument::ExciterReed || by == instrument::ExciterBlow);
}

bool ModuleControlWatcher::isPipe() const
{
	return module && exciter() == instrument::ExciterBlow && (body() == instrument::GEOM_OPEN_TUBE || body() == instrument::GEOM_CLOSED_TUBE);
}

bool ModuleControlWatcher::isSinger() const { return module && !bodyOff() && exciter() == instrument::ExciterVoice; }
bool ModuleControlWatcher::isFlute() const { return module && instrument::Flutes::is(body(), exciter(), read(instrument::flutes::PARAMETER)); }

bool ModuleControlWatcher::isReed() const
{
	return module && exciter() == instrument::ExciterReed && (body() == instrument::GEOM_CLOSED_TUBE || body() == instrument::GEOM_CONE);
}

bool ModuleControlWatcher::choosesVoicing() const
{
	return module && !bodyOff() && keyMeaning() != instrument::KeyMeaning::Pads && !playsItself();
}

std::vector<instrument::KeyMeaning> ModuleControlWatcher::keyMeanings() const
{
	using instrument::KeyMeaning;
	if (module && body() == instrument::GEOM_MEMBRANE && (exciter() == instrument::ExciterStrike || drum() != instrument::DrumFree))
		return {KeyMeaning::Notes, KeyMeaning::Pads};
	if (isPipe() && view(instrument::flutes::NATURAL_ID).heard)
		return {KeyMeaning::Holes, KeyMeaning::Pipes, KeyMeaning::Harmonics};
	if (body() == instrument::GEOM_VOCAL_TRACT && exciter() == instrument::ExciterVoice)
		return {KeyMeaning::Notes, KeyMeaning::Mouth, KeyMeaning::Words};
	return {};
}

bool ModuleControlWatcher::saysWords() const
{
	return module && body() != instrument::GEOM_OFF && exciter() == instrument::ExciterVoice && read(instrument::vocal::STYLE_ID) == instrument::vocal::Words;
}

instrument::KeyMeaning ModuleControlWatcher::keyMeaning() const
{
	using instrument::KeyMeaning;
	if (body() == instrument::GEOM_MEMBRANE && drum() != instrument::DrumFree && !followsNotes())
		return KeyMeaning::Pads;
	if (saysWords() && read(instrument::vocal::MOUTH_KEYS_ID) != 0)
		return KeyMeaning::Mouth;
	if (saysWords() && read(instrument::vocal::WORD_KEYS_ID) != 0)
		return KeyMeaning::Words;
	if (!isPipe() || !view(instrument::flutes::NATURAL_ID).heard)
		return KeyMeaning::Notes;
	return read(instrument::flutes::NATURAL_ID) != 0 ? KeyMeaning::Harmonics : read(instrument::flutes::PIPES_ID) != 0 ? KeyMeaning::Pipes : KeyMeaning::Holes;
}

instrument::Voicing ModuleControlWatcher::heardVoicing(instrument::Voicing asked) const
{
	using instrument::Voicing;
	const auto strings = hasStringOptions() ? static_cast<instrument::StringSet>(stringSet()) : instrument::GenericStrings;
	if (strings == instrument::GenericStrings)
		return asked == Voicing::PerWire || asked == Voicing::WireLegato ? Voicing::Poly : asked;
	return asked == Voicing::Poly && instrument::courses::oneNoteAString(strings) ? Voicing::PerWire : asked;
}

instrument::ControlView ModuleControlWatcher::view(const std::string &suffix) const
{
	return instrument::ModuleControls::view(suffix, {body(), read("exciter"), read("keytrack") != 0, read(instrument::vocal::STYLE_ID),
		read("string_set"), read("string_bridge"), isPiano(), read(instrument::drums::PARAMETER), read(instrument::jingles::PARAMETER), read(instrument::flutes::PARAMETER),
		read(instrument::body::KIND_ID), pickup.load(), snares.load(), read(instrument::body::WOOD_ID), read(instrument::body::CARRIER_ID), vibrato.load(), read(instrument::reeds::PARAMETER), read(instrument::flutes::NATURAL_ID) != 0});
}

void ModuleControlWatcher::handleAsyncUpdate()
{
	if (onChange)
		onChange();
}

bool ModuleControlWatcher::owns(const std::string &suffix) const
{
	const auto &snares = instrument::ParameterRegistry::snareUnitSuffixes();
	if (std::find(snares.begin(), snares.end(), suffix) != snares.end())
		return hasSnares();
	for (const auto &organ : instrument::mouth::ORGANS)
		if (suffix == organ.id)
			return hasMouth();
	if (suffix.rfind(instrument::flutes::PLAY_PREFIX, 0) == 0)
		return isPipe() || isReed();
	if (suffix.rfind(instrument::reeds::PREFIX, 0) == 0)
		return isReed();
	return suffix.rfind("lip_", 0) != 0 || usesLips();
}
