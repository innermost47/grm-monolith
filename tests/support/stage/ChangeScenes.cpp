// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/ChangeScenes.h"
#include <algorithm>
#include "core/drums/DrumConstants.hpp"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/FluteConstants.hpp"
#include "core/drums/JingleConstants.hpp"
#include "core/modules/ModuleControls.h"
#include "core/modules/ModulePower.hpp"
#include "support/reference/PianoStrung.hpp"
#include "support/render/PresetSound.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using Knobs = ChangeStage::Knobs;

		const ParamDef &knobOf(const std::string &id)
		{
			const auto &all = ParameterRegistry::definitions();
			return *std::find_if(all.begin(), all.end(), [&id](const ParamDef &one) { return one.id == id; });
		}
		float valueOf(const Settings &sound, const std::string &id) { return sound.get(id, knobOf(id).defaultValue); }
		int choiceOf(const Settings &sound, const std::string &suffix) { return static_cast<int>(valueOf(sound, "m1_" + suffix) + 0.5f); }

		Settings alone(const Knobs &knobs)
		{
			auto sound = ChangeStage::with(ParameterRegistry::defaults(), knobs);
			for (int m = 1; m < NUM_MODULES; ++m)
				sound.values[ParameterRegistry::modulePrefix(m) + "geom"] = 0.0f;
			return sound;
		}

		// The body on which something plays loudest: a bow has its string, a reed its tube, whatever comes next its own.
		Settings onItsBody(const Knobs &knobs)
		{
			Settings best;
			double loudest = -1000.0;
			for (int geom = GEOM_OFF + 1; geom < GEOM_COUNT; ++geom)
			{
				const auto sound = ChangeStage::with(alone(knobs), {{"m1_geom", static_cast<float>(geom)}});
				if (const double level = ChangeStage::peak(ChangeStage::play(sound, {}, 0.0, 0.01, 0.2, {{48}}), 0.0, 0.2); level > loudest)
				{
					loudest = level;
					best = sound;
				}
			}
			return best;
		}
	}

	const std::vector<ChangeScene> &ChangeScenes::all()
	{
		static const auto scenes = build();
		return scenes;
	}

	std::vector<ChangeScene> ChangeScenes::build()
	{
		std::vector<ChangeScene> all;
		const auto add = [&all](const std::string &name, Settings sound, bool whole = false) { all.push_back({name, std::move(sound), {{48, 55, 62}}, whole}); };
		for (const auto &preset : PresetSound::names())
		{
			const auto knobs = PresetSound::load(preset);
			const auto sound = ChangeStage::with(ParameterRegistry::defaults(), knobs);
			int modules = 0;
			for (int m = 0; m < NUM_MODULES; ++m)
				modules += valueOf(sound, ParameterRegistry::modulePrefix(m) + "geom") > 0.5f && valueOf(sound, ParameterRegistry::modulePrefix(m) + power::ID) > 0.5f;
			add(preset, alone(knobs));
			if (modules > 1)
				add(preset + ", whole", sound, true);
		}
		for (int geom = GEOM_OFF + 1; geom < GEOM_COUNT; ++geom)
			add("Struck " + knobOf("m1_geom").choices[static_cast<std::size_t>(geom)], alone({{"m1_geom", static_cast<float>(geom)}, {"m1_exciter", static_cast<float>(ExciterStrike)}}));
		for (int kind = BodyNone + 1; kind < BodyKindCount; ++kind)
			add(std::string("Piano strings on ") + strung::placeOf(kind), alone(strung::standing(kind)));

		const auto rest = [&](const std::string &suffix, const auto &make)
		{
			const auto &menu = knobOf("m1_" + suffix);
			for (int choice = 0; choice <= static_cast<int>(menu.max); ++choice)
				if (std::none_of(all.begin(), all.end(), [&](const ChangeScene &one) { return choiceOf(one.sound, suffix) == choice; }))
					add(menu.name + " " + menu.choices[static_cast<std::size_t>(choice)], make(static_cast<float>(choice)));
		};
		const auto played = [](const std::string &suffix, int geom, int exciter)
		{ return [=](float choice) { return alone({{"m1_geom", static_cast<float>(geom)}, {"m1_exciter", static_cast<float>(exciter)}, {"m1_" + suffix, choice}}); }; };
		rest("exciter", [](float choice) { return onItsBody({{"m1_exciter", choice}}); });
		rest("string_set", played("string_set", GEOM_STRING, ExciterPluck));
		rest(drums::PARAMETER, played(drums::PARAMETER, GEOM_MEMBRANE, ExciterStrike));
		rest(jingles::PARAMETER, played(jingles::PARAMETER, GEOM_BELL, ExciterShake));
		rest(flutes::PARAMETER, played(flutes::PARAMETER, GEOM_OPEN_TUBE, ExciterBlow));
		rest(vocal::STYLE_ID, played(vocal::STYLE_ID, GEOM_VOCAL_TRACT, ExciterVoice));
		rest(vocal::SINGER_ID, played(vocal::SINGER_ID, GEOM_VOCAL_TRACT, ExciterVoice));
		return all;
	}

	bool ChangeScenes::heard(const ChangeScene &scene, const ParamDef &knob)
	{
		const bool module = knob.id.size() > 3 && knob.id[0] == 'm' && knob.id[2] == '_';
		if (!module)
			return scene.whole; // the room, the mixer and the rest know nothing of what plays
		if (knob.id[1] != '1' && !scene.whole)
			return false;
		const auto read = [&](const std::string &suffix) { return static_cast<int>(valueOf(scene.sound, knob.id.substr(0, 3) + suffix) + 0.5f); };
		ControlContext context;
		context.geom = read("geom");
		context.exciter = read("exciter");
		context.keytrack = read("keytrack") != 0;
		context.voiceStyle = read(vocal::STYLE_ID);
		context.stringSet = read("string_set");
		context.stringBridge = read("string_bridge");
		context.piano = courses::isPiano(context.stringSet, context.exciter, valueOf(scene.sound, knob.id.substr(0, 3) + "shape"));
		context.drum = read(drums::PARAMETER);
		context.jingles = read(jingles::PARAMETER);
		context.flute = read(flutes::PARAMETER);
		context.body = read(body::KIND_ID);
		context.table = read(body::WOOD_ID);
		context.carrier = read(body::CARRIER_ID);
		context.vibrato = valueOf(scene.sound, knob.id.substr(0, 3) + flutes::VIBRATO_ID) > 0.0f;
		return ModuleControls::view(knob.id.substr(3), context).heard;
	}
}
