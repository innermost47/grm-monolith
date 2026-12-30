// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/MouthConstants.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "support/stage/EditorHarness.hpp"
#include "widgets/knobs/KnobSheet.h"
#include <cstdio>

// The knobs of a player's lips and mouth in Focus: all of them shown, none over another, whatever is docked below.
int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	juce::ScopedJuceInitialiser_GUI runtime;
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-lips"));
	auto &state = processor->getAPVTS();
	auto &view = processor->viewState();
	GrmMonolithPluginEditor editor(*processor);
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};
	set(state, "m1_exciter", instrument::ExciterLips);
	for (const auto body : {instrument::GEOM_CLOSED_TUBE, instrument::GEOM_MEMBRANE})
	{
		set(state, "m1_geom", static_cast<float>(body));
		for (const bool crowded : {false, true})
		{
			view.keyboard.store(crowded);
			view.mixer.store(crowded);
			showView(*processor, editor, instrument::MainView::Focus);
			if (auto *desk = named<Desk>(editor, "Desk"))
				desk->refreshPlaces();
			auto *sheet = findVisible<KnobSheet>(editor, [](const auto &) { return true; });
			if (!sheet)
				return missing(__LINE__);
			int lips = 0, mouth = 0, snares = 0;
			bool tidy = true;
			std::vector<juce::Rectangle<int>> taken;
			for (auto *child : sheet->getChildren())
			{
				auto *control = dynamic_cast<ParamControl *>(child);
				if (!control || !control->isVisible())
					continue;
				const auto &id = control->getParameterId();
				lips += id.startsWith("m1_lip_");
				mouth += id.startsWith("m1_mouth_");
				snares += id.startsWith("m1_snare");
				const auto place = control->getBounds();
				if (argc > 2)
					std::printf("    %s %s in %s\n", id.toRawUTF8(), place.toString().toRawUTF8(), sheet->getLocalBounds().toString().toRawUTF8());
				tidy &= place.getHeight() >= 24 && place.getWidth() >= 40 && sheet->getLocalBounds().contains(place) && control->getCaption().isNotEmpty();
				for (const auto &other : taken)
					tidy &= !place.intersects(other);
				taken.push_back(place);
			}
			check(lips == 5 && mouth == instrument::mouth::COUNT - 1, "the lips and every organ of the mouth they need, all but the velum");
			check(snares == (instrument::drivesSnareUnit(body) ? 1 : 0), "the snares are those of a membrane; at rest, only what lays them on it is shown");
			check(control<ParamKnob>(*sheet, "m1_gain") != nullptr, "the gain of the module is beside its place");
			if (instrument::drivesSnareUnit(body))
			{
				set(state, "m1_snares", 0.5f);
				frames(editor);
				check(reach<ParamKnob>(*sheet, "m1_snare_level") != nullptr, "once they touch the head, the rest of them can be set");
				set(state, "m1_snares", 0.0f);
				frames(editor);
				check(reach<ParamKnob>(*sheet, "m1_snare_level") == nullptr, "and no longer when they leave it");
			}
			check(tidy, crowded ? "none hides another with everything docked below" : "none hides another");
			if (argc > 1)
				preview(editor, juce::String(argv[1]) + "/lips-" + juce::String(static_cast<int>(body)) + (crowded ? "-crowded.png" : ".png"));
		}
	}
	std::printf("[%s] Lips and mouth in Focus\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
