// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "core/DrumConstants.hpp"
#include "support/EditorHarness.hpp"
#include "widgets/DrumEditor.h"
#include <cmath>
#include <cstdio>

// The drum dialog: it opens on a membrane, and choosing a drum builds it.
int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("drum-test"));
	GrmMonolithPluginEditor editor(*processor);
	auto &state = processor->getAPVTS();
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};

	set(state, "m1_geom", 3.0f);
	set(state, "m1_keytrack", 1.0f);
	flushChanges();
	auto *open = button(editor, "Drum");
	check(open != nullptr, "a membrane offers its drums");
	if (!open)
		return 1;
	open->onClick();
	flushChanges();
	auto *menu = named<juce::ComboBox>(editor, "Drum");
	check(menu && menu->getNumItems() == instrument::DrumCount, "every drum is listed");
	if (!menu)
		return 1;
	for (int drum = instrument::DrumCount - 1; drum >= instrument::DrumTabla; --drum)
	{
		menu->setSelectedId(drum + 1, juce::sendNotificationSync);
		flushChanges();
		const auto &head = instrument::drums::HEADS[drum];
		const auto read = [&](const char *id) { return state.getRawParameterValue(juce::String("m1_") + id)->load(); };
		const bool built = std::lround(read(instrument::drums::PARAMETER)) == drum && read("keytrack") == 0.0f &&
			std::abs(read("size") / head.diameter - 1.0) < 0.01 && std::abs(read("tension") / head.tension - 1.0) < 0.01 &&
			std::lround(read("material")) == head.material;
		check(built, head.name);
		if (argc > 1)
			preview(editor, juce::String(argv[1]) + "/drum-" + head.name + ".png");
	}
	std::printf("%s\n", passed ? "PASSED" : "FAILED");
	return passed ? 0 : 1;
}
