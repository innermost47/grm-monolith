// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Brings back to the rate of the host what was worked out several times faster, without what that rate cannot hold.
	class Decimator
	{
	public:
		static constexpr int MOST = 8; // times faster
		void start(int times);
		void push(double sample) { ring[at = at + 1 == length ? 0 : at + 1] = sample; }
		double out() const;

	private:
		static constexpr int REACH = 24; // samples of the host
		int length = 1, at = 0, faster = 0;
		double taps[REACH * MOST] = {1.0}, ring[REACH * MOST] = {};
	};
}
