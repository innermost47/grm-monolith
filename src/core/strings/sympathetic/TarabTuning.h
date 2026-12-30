// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "core/strings/sympathetic/TarabConstants.hpp"

namespace instrument
{
	class TarabTuning
	{
	public:
		static std::string wireId(int index);
		static int pitch(int raga, int tonic, int index, int choice);
		static const char *swara(int pitch, int tonic);
		static std::string solfege(int pitch);
		static std::string noteLabel(int pitch);
	};
}
