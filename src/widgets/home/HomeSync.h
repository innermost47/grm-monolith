// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "HomeRows.h"
#include "../../core/MidiSync.h"

class HomeSync final : public HomeRows
{
public:
	explicit HomeSync(instrument::MidiSync &clock);
	~HomeSync() override;

private:
	void refresh();
	instrument::MidiSync &sync;
};
