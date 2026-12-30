// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <vector>

namespace instrument
{
	// What a take can be exported to. Kept in the settings by number: new ones at the end.
	enum class ExportKind { Wav, Flac, Mp3, Aiff, Ogg, Count };

	struct ExportQuality
	{
		const char *name;
		int bits;		 // of a sample, 0 when the file is compressed with loss
		bool floating;
		int rate; // kbit/s, of a file compressed with loss
	};
	struct ExportLook
	{
		const char *name, *extension;
		std::vector<ExportQuality> qualities;
		int usual;			// of them
		double fastest;		// Hz, that it can hold
	};
	inline const ExportLook &lookOf(ExportKind kind)
	{
		static const std::vector<ExportQuality> lossy{{"320 kb/s", 0, false, 320}, {"256 kb/s", 0, false, 256}, {"192 kb/s", 0, false, 192}, {"128 kb/s", 0, false, 128}};
		static const std::array<ExportLook, static_cast<std::size_t>(ExportKind::Count)> looks{{
			{"WAV", ".wav", {{"16-bit", 16, false, 0}, {"24-bit", 24, false, 0}, {"32-bit float", 32, true, 0}}, 1, 192000.0},
			{"FLAC", ".flac", {{"16-bit", 16, false, 0}, {"24-bit", 24, false, 0}}, 1, 192000.0},
			{"MP3", ".mp3", lossy, 0, 48000.0},
			{"AIFF", ".aiff", {{"16-bit", 16, false, 0}, {"24-bit", 24, false, 0}}, 1, 192000.0},
			{"Ogg Vorbis", ".ogg", lossy, 1, 192000.0},
		}};
		return looks[static_cast<std::size_t>(kind)];
	}

	struct ExportFormat
	{
		ExportKind kind = ExportKind::Wav;
		int quality = 1;
		double rate = 0.0; // Hz, 0: as the take was recorded

		const ExportQuality &its() const { return lookOf(kind).qualities[static_cast<std::size_t>(quality)]; }
		static constexpr std::array<double, 4> RATES{44100.0, 48000.0, 88200.0, 96000.0};
		static constexpr bool holds(ExportKind kind, double rate) { return kind != ExportKind::Mp3 || rate == 32000.0 || rate == 44100.0 || rate == 48000.0; }
		// The rate it will have: one that its file cannot hold gives way to the nearest under it.
		double rateFor(double recorded) const
		{
			const double wanted = rate > 0.0 ? rate : recorded;
			return holds(kind, wanted) ? wanted : wanted == 88200.0 || wanted == 176400.0 ? 44100.0 : 48000.0;
		}
	};
}
