// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "TestCase.h"

namespace grmtest
{
	class PianoBenchmarkTest final : public TestCase
	{
	public:
		PianoBenchmarkTest(bool fullSweep, const char *midi, const char *wav, bool closed, bool solo, const char *profile)
			: full(fullSweep), midiPath(midi), wavPath(wav), lidClosed(closed), boardSolo(solo), stringProfile(profile) {}
		const char *name() const override { return "PianoBenchmark"; }
		bool run() override;

	private:
		bool full;
		std::string midiPath;
		std::string wavPath;
		bool lidClosed, boardSolo;
		std::string stringProfile;
	};
}
