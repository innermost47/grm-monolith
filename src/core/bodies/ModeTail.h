// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What the air of a pipe or of a mouth leaves behind when it takes another shape: vibrations that have no place in it any more, those of the
	// register a breath has just left, or a resonance gone higher than the bank. Nothing drives them: they die, and until then they are still heard,
	// and still felt by whoever blows.
	class ModeTail
	{
	public:
		// One mode as it swings: its step, where it is and was, what the ear and the player take of its speed, what the walls take of its place.
		struct Left
		{
			double a1, a2, now, before, heard, felt, squeezed;
		};
		void clear();
		void take(const Left &mode, double step); // step: s, of one sample
		void step();
		double heard() const { return toEar; }
		double felt() const { return toPlayer; } // over the next sample, as a drive point
		double squeezed() const { return toWall; }

	private:
		static constexpr int CAPACITY = 512, BATCH = 128;
		int count = 0, samples = 0;
		double a1[CAPACITY] = {}, a2[CAPACITY] = {}, now[CAPACITY] = {}, before[CAPACITY] = {}, ear[CAPACITY] = {}, player[CAPACITY] = {}, wall[CAPACITY] = {};
		double toEar = 0.0, toPlayer = 0.0, toWall = 0.0;
	};
}
