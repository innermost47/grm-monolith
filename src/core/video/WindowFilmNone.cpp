// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/video/WindowFilm.h"

// Only Windows films a window, for now.
namespace instrument
{
	bool WindowFilm::possible() { return false; }

	std::unique_ptr<WindowFilm> WindowFilm::open(void *, const std::filesystem::path &, int, std::string &why)
	{
		why = "The window is only filmed under Windows, for now.";
		return nullptr;
	}
}
