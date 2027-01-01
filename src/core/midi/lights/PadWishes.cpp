// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/lights/PadWishes.h"
#include "PluginProcessor.h"
#include "core/modules/InstrumentKnobs.h"
#include "core/modules/ParameterRegistry.h"
#include "core/scenes/SceneBank.h"
#include "core/sequencer/tracks/TrackLaunch.h"
#include "core/strings/ModuleStrings.h"

namespace instrument
{
	PadLight PadWishes::lightOf(GrmMonolithAudioProcessor &processor, int button)
	{
		using namespace midibutton;
		const auto when = [](bool on) { return on ? PadLight::On : PadLight::Off; };
		auto &data = processor.getSequencerData();
		if (button >= Slot)
		{
			const int scene = SceneBank::index(processor.viewState().sceneBank.load(), button - Slot);
			if (data.liveMode.load() && data.livePendingScene.load() == scene)
				return PadLight::Waiting;
			return when((data.liveMode.load() && data.playingScene.load() >= 0 ? data.playingScene : data.editedScene).load() == scene);
		}
		if (button >= Bank)
			return when(processor.viewState().sceneBank.load() == button - Bank);
		if (button >= Join)
			return when(data.drawOf(button - Join).joins.load());
		if (button >= Arm)
			return when(data.tracks[static_cast<std::size_t>(button - Arm)].armed.load());
		if (button >= Launch && button < Dice)
		{
			const int track = button - Launch;
			const bool rolling = data.isPlaying.load(), on = TrackLaunch::isOn(data, track, rolling, ModuleStrings(processor.getAPVTS(), track).playsItself());
			return rolling && on != data.tracks[static_cast<std::size_t>(track)].running.load() ? PadLight::Waiting : when(on);
		}
		if (button == Play)
			return when(data.isPlaying.load());
		if (button == Record)
			return when(processor.take().isOn());
		return when(processor.dicePads().isTurning(button));
	}

	std::vector<PadWish> PadWishes::of(GrmMonolithAudioProcessor &processor)
	{
		using namespace midibutton;
		std::vector<PadWish> all;
		const auto &learn = processor.getMidiLearnManager();
		for (const auto &link : learn.buttons().all().pads)
		{
			const int b = link.target;
			const int module = b >= Bank || b < Launch ? -1 : (b - Launch) % place::SEATED;
			all.push_back({link.control, lightOf(processor, b), module});
		}
		// A switch of a module that was learned as a knob is.
		const auto &defs = ParameterRegistry::definitions();
		for (const auto &link : learn.mappings())
			if (const int packed = MidiLearnManager::packedOf(link.control); packed >= 0)
				if (const auto &def = defs[static_cast<std::size_t>(link.target)]; def.type == ParamType::Bool)
					all.push_back({packed, processor.getAPVTS().getRawParameterValue(def.id)->load() >= 0.5f ? PadLight::On : PadLight::Off, InstrumentKnobs::moduleOf(static_cast<std::size_t>(link.target))});
		return all;
	}
}
