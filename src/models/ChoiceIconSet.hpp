// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <vector>

namespace ui
{
	// The icons of a choice parameter, one per choice, in the order of the ParameterRegistry's choices.
	// `suffix` is the parameter id after the module prefix ("geom" for "m1_geom").
	struct ChoiceIconSet
	{
		const char *suffix;
		std::vector<const char *> files;
	};

	inline const std::vector<ChoiceIconSet> &choiceIconSets()
	{
		static const std::vector<ChoiceIconSet> sets = {
			{"geom", {"body-off.svg", "body-string.svg", "body-bar.svg", "body-membrane.svg", "body-bell.svg", "body-plate.svg",
					  "body-open-tube.svg", "body-closed-tube.svg", "body-cone.svg", "body-vocal.svg"}},
			{"material", {"mat-steel.svg", "mat-brass.svg", "mat-bell-bronze.svg", "mat-aluminium.svg", "mat-glass.svg",
						  "mat-rosewood.svg", "mat-spruce.svg", "mat-nylon.svg", "mat-mylar.svg"}},
			{"exciter", {"exc-strike.svg", "exc-pluck.svg", "exc-bow.svg", "exc-blow.svg", "exc-reed.svg", "exc-voice.svg", "exc-shake.svg"}},
			{"lfo_wave", {"wave-sine.svg", "wave-triangle.svg", "wave-saw.svg", "wave-square.svg", "wave-chaos.svg"}},
			{"lfo_target", {"target-none.svg", "target-pitch.svg", "target-tension.svg", "target-size.svg", "target-thickness.svg",
							"target-shape.svg", "target-position.svg", "target-pickup.svg", "target-loss.svg", "target-tilt.svg",
							"target-pan.svg", "target-force.svg", "target-hardness.svg"}},
			{"snare_strands", {"snare-strands-8.svg", "snare-strands-12.svg", "snare-strands-16.svg", "snare-strands-20.svg",
							   "snare-strands-24.svg", "snare-strands-30.svg", "snare-strands-42.svg"}},
		};
		return sets;
	}

	// The icon set of a parameter id ("m2_exciter"), or nullptr when the parameter has none.
	inline const ChoiceIconSet *findChoiceIconSet(const std::string &paramId)
	{
		for (const auto &set : choiceIconSets())
		{
			const std::string ending = std::string("_") + set.suffix;
			if (paramId.size() >= ending.size() && paramId.compare(paramId.size() - ending.size(), ending.size(), ending) == 0)
				return &set;
		}
		return nullptr;
	}
}
