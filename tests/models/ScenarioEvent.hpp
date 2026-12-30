// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <utility>
#include <vector>
#include "models/sequencer/StepTouch.hpp"

namespace grmtest
{
	enum class ScenarioEventType
	{
		NoteOn,
		NoteOff,
		SequencerTrigger,
		SequencerRelease,
		ParameterChange,
		SoundChange
	};

	struct ScenarioEvent
	{
		double timeSeconds = 0.0;
		ScenarioEventType type = ScenarioEventType::NoteOn;
		int note = 60;
		float velocity = 0.8f;
		int moduleIndex = 0;
		std::string parameterId;
		float parameterValue = 0.0f;
		std::vector<std::pair<std::string, float>> sound;
		instrument::StepTouch touch{};

		static ScenarioEvent noteOn(double timeSeconds, int note, float velocity)
		{
			ScenarioEvent e;
			e.timeSeconds = timeSeconds;
			e.type = ScenarioEventType::NoteOn;
			e.note = note;
			e.velocity = velocity;
			return e;
		}

		static ScenarioEvent noteOff(double timeSeconds, int note)
		{
			ScenarioEvent e;
			e.timeSeconds = timeSeconds;
			e.type = ScenarioEventType::NoteOff;
			e.note = note;
			return e;
		}

		static ScenarioEvent sequencerTrigger(double timeSeconds, int moduleIndex, int note, float velocity)
		{
			ScenarioEvent e;
			e.timeSeconds = timeSeconds;
			e.type = ScenarioEventType::SequencerTrigger;
			e.moduleIndex = moduleIndex;
			e.note = note;
			e.velocity = velocity;
			return e;
		}

		static ScenarioEvent sequencerRelease(double timeSeconds, int moduleIndex)
		{
			ScenarioEvent e;
			e.timeSeconds = timeSeconds;
			e.type = ScenarioEventType::SequencerRelease;
			e.moduleIndex = moduleIndex;
			return e;
		}

		// Every parameter of another preset at once, solved a single time.
		static ScenarioEvent soundChange(double timeSeconds, std::vector<std::pair<std::string, float>> values)
		{
			ScenarioEvent e;
			e.timeSeconds = timeSeconds;
			e.type = ScenarioEventType::SoundChange;
			e.sound = std::move(values);
			return e;
		}

		static ScenarioEvent parameterChange(double timeSeconds, const std::string &parameterId, float value)
		{
			ScenarioEvent e;
			e.timeSeconds = timeSeconds;
			e.type = ScenarioEventType::ParameterChange;
			e.parameterId = parameterId;
			e.parameterValue = value;
			return e;
		}
	};
}
