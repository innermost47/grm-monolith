// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/window/VisitScene.hpp"

// The visit, from the curtain to the seat.
class VisitScenes
{
public:
	static const std::vector<instrument::VisitScene> &all();
};
