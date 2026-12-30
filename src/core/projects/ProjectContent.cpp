// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/projects/ProjectContent.h"
#include <algorithm>
#include <cmath>
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/modules/InstrumentKnobs.h"
#include "core/sequencer/PatternInstruments.h"
#include "core/projects/SessionState.h"

namespace instrument
{
	namespace
	{
		constexpr float ROUNDING = 5e-6f; // of a knob's travel: what a value may lose on its way to the knob and back

		bool sameValues(const std::vector<float> &a, const std::vector<float> &b)
		{
			const auto &defs = ParameterRegistry::definitions();
			if (a.size() != b.size())
				return false;
			for (std::size_t i = 0; i < std::min(a.size(), defs.size()); ++i)
				if (a[i] != b[i] && (!defs[i].session || InstrumentKnobs::moduleOf(i) >= 0) && std::abs(defs[i].travelOf(a[i]) - defs[i].travelOf(b[i])) > ROUNDING)
					return false;
			return true;
		}
	}

	namespace
	{
		// The same instruments for the same patterns, those that are not shown too.
		bool sameInstruments(const SceneSound &a, const SceneSound &b)
		{
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				const auto &mine = a.instruments[static_cast<std::size_t>(m)], &its = b.instruments[static_cast<std::size_t>(m)];
				if (mine.of != its.of || mine.settled != its.settled || mine.others.size() != its.others.size())
					return false;
				for (const auto &[number, part] : mine.others)
				{
					const auto other = its.others.find(number);
					if (other == its.others.end() || !(part.names == other->second.names))
						return false;
					auto one = a, two = b;
					PatternInstruments::put(one, m, part);
					PatternInstruments::put(two, m, other->second);
					if (!sameValues(one.values, two.values) || !sameValues(one.rests, two.rests))
						return false;
				}
			}
			return true;
		}

		SceneSound told(const SequencerData &data, SceneSound sound, int scene)
		{
			PatternInstruments::Written written{};
			for (int m = 0; m < NUM_MODULES; ++m)
				written[static_cast<std::size_t>(m)] = static_cast<std::uint8_t>(SceneSoundSync::written(data, scene, m));
			return PatternInstruments::told(std::move(sound), written);
		}
	}

	ProjectContent::ProjectContent(GrmMonolithAudioProcessor &processor)
	{
		processor.syncSceneSound(); // the scene in the window has the sound of the knobs
		const auto work = processor.sessionXml(true);
		SessionState::forgetView(*work); // to look at another page is not to change the project; to dress it otherwise is
		const auto look = processor.viewState().look.read();
		written = work->toString(juce::XmlElement::TextFormat().singleLine().withoutHeader()) + juce::String(look.skin);
		for (const int skin : look.skins)
			written << ' ' << skin;

		const auto &data = processor.getSequencerData();
		const auto live = told(data, processor.currentSound(), data.editedScene.load()); // whatever pattern is looked at
		Sounds loose{live};
		for (int scene = 0; scene < SEQ_SCENES; ++scene)
		{
			auto sound = data.sounds.get(scene);
			if (sound)
				sound = told(data, std::move(*sound), scene);
			if (data.isEdited(scene))
				scenes.emplace(scene, sound ? std::move(*sound) : live);
			else if (sound)
				loose.push_back(std::move(*sound));
		}
		for (auto &one : loose)
			if (!holds(others, one) && std::none_of(scenes.begin(), scenes.end(), [&one](const auto &scene) { return same(scene.second, one); }))
				others.push_back(std::move(one));
	}

	bool ProjectContent::same(const SceneSound &a, const SceneSound &b)
	{
		return a.preset == b.preset && a.names == b.names && sameValues(a.values, b.values) && sameValues(a.rests, b.rests) && sameInstruments(a, b);
	}

	bool ProjectContent::holds(const Sounds &sounds, const SceneSound &one)
	{
		return std::any_of(sounds.begin(), sounds.end(), [&one](const auto &sound) { return same(sound, one); });
	}

	bool ProjectContent::operator==(const ProjectContent &other) const
	{
		return written == other.written && others.size() == other.others.size() &&
			std::equal(scenes.begin(), scenes.end(), other.scenes.begin(), other.scenes.end(), [](const auto &a, const auto &b) { return a.first == b.first && same(a.second, b.second); }) &&
			std::all_of(others.begin(), others.end(), [&other](const auto &one) { return holds(other.others, one); });
	}
}
