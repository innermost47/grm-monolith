// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/keys/RoomKeyLibrary.h"
#include "core/gestures/KnobWriter.h"
#include "core/room/keys/RoomKeyDesign.h"

namespace instrument
{
	namespace
	{
		constexpr const char *FILE_TAG = "KEY_DISTANCES", *MODULE_TAG = "MODULE";
	}

	RoomKeyLibrary::RoomKeyLibrary(juce::File folder, PresetLibrary::Removal removal) : library(std::move(folder), removal) {}

	RoomKeyLayout RoomKeyLibrary::capture(const State &state)
	{
		const auto read = [&state](const std::string &id) { return static_cast<double>(state.getRawParameterValue(id)->load()); };
		RoomKeyLayout layout;
		layout.phase = read(ROOM_KEY_PHASE_ID);
		layout.depth = read(ROOM_KEY_DEPTH_ID);
		for (int m = 0; m < NUM_MODULES; ++m)
			layout.modules[static_cast<std::size_t>(m)] = RoomKeyDesign::setting(m, read);
		return layout;
	}

	void RoomKeyLibrary::apply(State &state, const RoomKeyLayout &layout)
	{
		const KnobWriter room(state, {});
		room.place(ROOM_KEY_ID, 1.0);
		room.place(ROOM_KEY_PHASE_ID, layout.phase);
		room.place(ROOM_KEY_DEPTH_ID, layout.depth);
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const KnobWriter knobs(state, ParameterRegistry::modulePrefix(m));
			const auto &setting = layout.modules[static_cast<std::size_t>(m)];
			knobs.place(roomkeys::CURVE_ID, setting.curve);
			knobs.place(roomkeys::PHASE_ID, setting.phase);
			knobs.place(roomkeys::REPEATS_ID, setting.repeats);
			for (int k = 0; k < RoomKeyShape::POINTS; ++k)
				knobs.place(juce::String(roomkeys::pointId(k)), setting.points[static_cast<std::size_t>(k)]);
		}
	}

	bool RoomKeyLibrary::save(const juce::String &name, const RoomKeyLayout &layout) const
	{
		juce::XmlElement file(FILE_TAG);
		file.setAttribute(ROOM_KEY_PHASE_ID, layout.phase);
		file.setAttribute(ROOM_KEY_DEPTH_ID, layout.depth);
		for (const auto &setting : layout.modules)
		{
			auto *module = file.createNewChildElement(MODULE_TAG);
			module->setAttribute(roomkeys::CURVE_ID, setting.curve);
			module->setAttribute(roomkeys::PHASE_ID, setting.phase);
			module->setAttribute(roomkeys::REPEATS_ID, setting.repeats);
			for (int k = 0; k < RoomKeyShape::POINTS; ++k)
				module->setAttribute(juce::String(roomkeys::pointId(k)), setting.points[static_cast<std::size_t>(k)]);
		}
		return library.write(name, file);
	}

	std::optional<RoomKeyLayout> RoomKeyLibrary::read(const juce::String &name) const
	{
		const auto file = library.read(name);
		if (file == nullptr || !file->hasTagName(FILE_TAG))
			return std::nullopt;
		RoomKeyLayout layout;
		layout.name = layout.shortName = PresetLibrary::legalName(name).toStdString();
		const auto phase = [](const juce::XmlElement &from, const char *id) { return juce::jlimit(-ROOM_KEY_HALF_TURN, ROOM_KEY_HALF_TURN, from.getDoubleAttribute(id)); };
		layout.phase = phase(*file, ROOM_KEY_PHASE_ID);
		layout.depth = juce::jlimit(0.0, 1.0, file->getDoubleAttribute(ROOM_KEY_DEPTH_ID, layout.depth));
		std::size_t m = 0;
		for (const auto *module : file->getChildWithTagNameIterator(MODULE_TAG))
		{
			if (m == layout.modules.size())
				break;
			auto &setting = layout.modules[m++];
			setting.curve = juce::jlimit(0, static_cast<int>(RoomKeyDrawn), module->getIntAttribute(roomkeys::CURVE_ID));
			setting.phase = phase(*module, roomkeys::PHASE_ID);
			setting.repeats = juce::jlimit(0, roomkeys::EVERY_OCTAVE, module->getIntAttribute(roomkeys::REPEATS_ID));
			for (int k = 0; k < RoomKeyShape::POINTS; ++k)
				setting.points[static_cast<std::size_t>(k)] = juce::jlimit(0.0, 1.0, module->getDoubleAttribute(juce::String(roomkeys::pointId(k))));
		}
		return layout;
	}
}
