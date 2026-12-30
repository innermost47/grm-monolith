// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "models/room/RoomArrivals.hpp"
#include "models/room/RoomKeyMap.hpp"
#include "models/room/RoomKeySource.hpp"

namespace instrument
{
	// Schedule each note at its arrival times before mixing. A voice can be stolen without
	// moving or dropping sound that has already left the source.
	class RoomKeyRenderer
	{
	public:
		void prepare(double sampleRate);
		void reset();
		void configure(const RoomKeyMap &map, bool heard = true);
		void attack(int voice, int module);
		void move(int module, double metres, double length, ImageTap (&images)[ROOM_IMAGE_SOURCES]);
		double beginSample();
		void emit(int voice, int module, double note, double mono, double left, double right);
		RoomArrivals take();
		bool idle() const { return pending == 0; }

	private:
		void schedule(double delay, double left, double right, double feed, int reflection, int module = -1);
		std::vector<RoomArrivals> queue;
		std::vector<RoomKeySource> sources;
		std::unique_ptr<RoomKeyMap> activeMap;
		int cursor = 0, fadeSamples = 1, pending = 0;
		double mix = 0.0;
		unsigned moving = 0;
		double shift[NUM_MODULES]{};
		bool enabled = false, started = false;
	};
}
