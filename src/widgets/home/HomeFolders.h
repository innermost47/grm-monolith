// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/home/HomeRows.h"
#include "widgets/projects/FileQuestion.h"

namespace instrument
{
	struct StandaloneSession;
}

// Where the files of the user are.
class HomeFolders final : public HomeRows
{
public:
	explicit HomeFolders(instrument::StandaloneSession *alone); // null in a host, that keeps the projects and the recordings

private:
	void fill();
	void fillLater(); // the button that asks for it is still in its click
	instrument::StandaloneSession *alone;
	FileQuestion files;
};
