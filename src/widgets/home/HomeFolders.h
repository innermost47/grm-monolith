// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/home/HomeRows.h"

// Where the files of the user are.
class HomeFolders final : public HomeRows
{
public:
	explicit HomeFolders(bool withProjects);
};
