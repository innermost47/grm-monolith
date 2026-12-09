// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// User presets (the only presets): saved and read back unchanged, listed sorted, names made legal for the file
	// system, an empty name or a missing preset refused; renamed (never onto another preset), replaced, deleted. A preset is a sound: the MIDI mode, an automatable session
	// parameter, is neither saved in it nor changed by loading it.
	class PresetLibraryTest final : public TestCase
	{
	public:
		const char *name() const override { return "PresetLibrary"; }
		bool run() override;
	};
}
