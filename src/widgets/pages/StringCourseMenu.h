// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/ParamMenu.h"

// Which string of the set plays: the one the key asks for, or always the same. The host keeps the number across the sets,
// also when a set has fewer strings and falls back to the first choice.
class StringCourseMenu final : public ParamMenu
{
public:
	StringCourseMenu(UiContext &context, int module);
	void setLayout(int stringSet);
};
