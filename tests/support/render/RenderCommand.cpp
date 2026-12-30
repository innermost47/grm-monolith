// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/render/RenderCommand.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "support/render/ListeningCopy.h"
#include "support/render/OfflineRenderer.h"
#include "support/render/PresetSound.h"

namespace grmtest
{
	namespace
	{
		constexpr double DEFAULT_SECONDS = 4.0;

		std::vector<std::string> split(const std::string &text, char separator)
		{
			std::vector<std::string> parts;
			std::istringstream stream(text);
			for (std::string part; std::getline(stream, part, separator);)
				if (part.find_first_not_of(' ') != std::string::npos)
					parts.push_back(part);
			return parts;
		}

		bool parse(const std::string &text, ScenarioEvent &event)
		{
			std::istringstream stream(text);
			double time = 0.0;
			std::string verb, id;
			if (!(stream >> time >> verb))
				return false;
			int note = 0;
			float value = 0.0f;
			if (verb == "on" && stream >> note >> value)
				event = ScenarioEvent::noteOn(time, note, value);
			else if (verb == "off" && stream >> note)
				event = ScenarioEvent::noteOff(time, note);
			else if (verb == "set" && stream >> id >> value)
				event = ScenarioEvent::parameterChange(time, id, value);
			else if (verb == "preset" && std::getline(stream >> std::ws, id))
				event = ScenarioEvent::soundChange(time, PresetSound::load(id));
			else
				return false;
			return true;
		}
	}

	bool RenderCommand::run(const std::string &preset, const std::string &out, const std::string &seconds,
							const std::string &overrides, const std::string &events)
	{
		RenderScenario scenario;
		scenario.durationSeconds = seconds.empty() ? DEFAULT_SECONDS : std::stod(seconds);
		if (preset != "init")
		{
			scenario.parameterOverrides = PresetSound::load(preset);
			if (scenario.parameterOverrides.empty())
			{
				std::fprintf(stderr, "Unknown preset: %s\n", preset.c_str());
				return false;
			}
		}
		for (const auto &item : split(overrides, ','))
		{
			const auto equals = item.find('=');
			if (equals == std::string::npos)
				return false;
			scenario.parameterOverrides.emplace_back(item.substr(0, equals), std::stof(item.substr(equals + 1)));
		}
		for (const auto &item : split(events, ';'))
		{
			ScenarioEvent event;
			if (!parse(item, event))
			{
				std::fprintf(stderr, "Unknown event: %s\n", item.c_str());
				return false;
			}
			scenario.events.push_back(event);
		}

		std::vector<double> load;
		const auto audio = OfflineRenderer().render(scenario, &load);
		float peak = 0.0f;
		double energy = 0.0;
		for (float sample : audio)
		{
			peak = std::max(peak, std::abs(sample));
			energy += static_cast<double>(sample) * sample;
		}
		std::printf("%s: peak %.3f, rms %.1f dBFS, load per second (%% of real time):", preset.c_str(), peak,
					10.0 * std::log10(energy / static_cast<double>(audio.size()) + 1e-30));
		for (double value : load)
			std::printf(" %.0f", 100.0 * value);
		std::printf("\n");
		if (out.empty())
			return true;
		const auto file = ListeningCopy::file(out);
		if (!file.hasFileExtension("f32"))
			return ListeningCopy::write(audio, file);
		return file.replaceWithData(audio.data(), audio.size() * sizeof(float));
	}
}
