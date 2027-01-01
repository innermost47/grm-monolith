// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

namespace instrument
{
	// A film of one window and of the sound that goes with it, made by the system. One thread at a time, the same from open to the end.
	// The file can be read at any moment, whatever stops the application.
	class WindowFilm
	{
	public:
		virtual ~WindowFilm() = default;
		static bool possible(); // on this computer
		// `window`: as the system knows it. Null when it cannot be done: `why` says it. The sound is at one of the rates that soundRate() gives.
		static std::unique_ptr<WindowFilm> open(void *window, const std::filesystem::path &target, int soundRate, std::string &why);
		static int soundRate(double rate) { return rate == 44100.0 ? 44100 : 48000; }

		// The window as it is now, shown from that moment of the film (s). What did not change is shown again.
		virtual bool picture(double at, double lasts) = 0;
		virtual bool sound(const std::int16_t *frames, int count) = 0; // in stereo, left and right in turn
		virtual bool finish() = 0;									   // false when the end could not be written
	};
}
