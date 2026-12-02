// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/PresetLibraryTest.h"
#include <cstdio>
#include <juce_core/juce_core.h>
#include "core/PresetLibrary.h"

namespace grmtest
{
	namespace
	{
		bool expect(bool condition, const char *what)
		{
			std::printf("    [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		juce::XmlElement state(float tension)
		{
			juce::XmlElement xml("PARAMETERS");
			auto *param = xml.createNewChildElement("PARAM");
			param->setAttribute("id", "m1_tension");
			param->setAttribute("value", tension);
			return xml;
		}
	}

	bool PresetLibraryTest::run()
	{
		const auto folder = juce::File::createTempFile("grm-presets");
		const instrument::PresetLibrary library(folder);
		bool ok = true;

		ok &= expect(library.names().isEmpty(), "a new folder holds no preset (there are no factory sounds)");
		ok &= expect(library.write("Snare", state(3048.0f)) && library.write("Deep Pad", state(80.0f)), "two presets saved");
		ok &= expect(library.names() == juce::StringArray{"Deep Pad", "Snare"}, "listed by name");

		const auto read = library.read("Snare");
		const auto expected = state(3048.0f);
		ok &= expect(read != nullptr && read->isEquivalentTo(&expected, false), "read back unchanged");

		ok &= expect(library.write("Kick: 22/in", state(569.0f)) && library.read("Kick: 22/in") != nullptr,
					 "a name the file system refuses is made legal, and found again by the same name");
		ok &= expect(!library.write("   ", state(1.0f)), "an empty name is refused");
		ok &= expect(library.read("Nothing") == nullptr, "a missing preset gives nothing");

		folder.deleteRecursively();
		return ok;
	}
}
