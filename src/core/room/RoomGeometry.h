// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "models/room/RoomPoint.hpp"
#include "models/room/RoomSurface.hpp"

namespace instrument
{
	// A shoebox room from its width: the acoustics the solver derives from it (Sabine reverberation time, critical
	// distance) and the delay lines of the network that stands for it.
	class RoomGeometry
	{
	public:
		explicit RoomGeometry(double width);

		double width() const { return roomWidth; }
		double depth() const { return roomDepth; }
		double height() const { return roomHeight; }
		double volume() const { return roomWidth * roomDepth * roomHeight; }
		double surface() const { return 2.0 * (roomWidth * roomDepth + roomWidth * roomHeight + roomDepth * roomHeight); }
		// The area of one kind of surface: the four walls together, the floor, the ceiling.
		double surfaceArea(RoomSurface surface) const;
		// How far a source may stand from the listener in the direction of this azimuth (radians, 0 straight ahead,
		// positive to the right) and stay inside the room: the wall it faces, less ROOM_SOURCE_WALL_CLEARANCE, never
		// below ROOM_SOURCE_DISTANCE_MIN.
		double sourceDistanceLimit(double azimuth) const;
		// Where the listener's head is (ROOM_LISTENER_DEPTH_SHARE, ROOM_EAR_HEIGHT), and a source at this distance
		// and azimuth from it, at the same height.
		RoomPoint listener() const;
		RoomPoint source(double distance, double azimuth) const;
		// Mean distance a sound travels between two reflections in a diffuse field: 4V/S (Kuttruff, Room Acoustics).
		double meanFreePath() const { return 4.0 * volume() / surface(); }
		// Sabine with the air's absorption (the 4mV term, m the intensity attenuation per metre; Kuttruff).
		double sabineReverbTime(double meanAbsorption, double airIntensityCoefficient = 0.0) const;
		// Distance at which the direct and the reverberant sound carry the same energy.
		double criticalDistance(double reverbTime) const;

		// Delay of each network line in samples: distinct primes (mutually prime, so their echoes never coincide),
		// spread geometrically over ROOM_LINE_SPAN and averaging the mean free path.
		void lineLengths(double sampleRate, int (&lengths)[ROOM_LINES]) const;
		// What a delay line must hold for the largest room at this sample rate.
		static int longestLine(double sampleRate);

	private:
		double roomWidth, roomDepth, roomHeight;
	};
}
