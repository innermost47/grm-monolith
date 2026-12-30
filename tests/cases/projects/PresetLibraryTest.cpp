// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/projects/PresetLibraryTest.h"
#include <cstdio>
#include <juce_core/juce_core.h>
#include "core/engine/CoreConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/projects/PresetLibrary.h"
#include "core/projects/PresetState.h"

namespace grmtest
{
	namespace
	{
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
			addParam(playing, SEQ_MIDI_MODE_ID, static_cast<float>(SEQ_MIDI_MODE_SCENES));
			const auto saved = PresetState::sound(playing);
			ok &= expect(valueOf(*saved, "m1_tension", -1.0f) == 80.0f && valueOf(*saved, SEQ_MIDI_MODE_ID, -1.0f) == -1.0f,
						 "a saved preset keeps the sound, not the MIDI mode");

			auto older = state(3048.0f);
			addParam(older, SEQ_MIDI_MODE_ID, static_cast<float>(SEQ_MIDI_MODE_NOTES)); // a preset saved before the filter
			PresetState::keepSession(older, playing);
			ok &= expect(valueOf(older, "m1_tension", -1.0f) == 3048.0f &&
							 valueOf(older, SEQ_MIDI_MODE_ID, -1.0f) == static_cast<float>(SEQ_MIDI_MODE_SCENES),
						 "loading a preset changes the sound and leaves the MIDI mode as it is");
			return ok;
		}
	}

	bool PresetLibraryTest::run()
	{
		const auto folder = juce::File::createTempFile("grm-presets");
		const instrument::PresetLibrary library(folder, instrument::PresetLibrary::Removal::Permanently);
		bool ok = expect(instrument::PresetLibrary::defaultFolder().getFullPathName().replaceCharacter('\\', '/').endsWith("/GRMi Monolith/Presets"),
						 "the sounds of the user stay in the folder where every release has looked for them");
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
