// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/room/keys/RoomKeyConstants.hpp"
#include "core/room/keys/RoomKeyPen.h"
#include "widgets/knobs/ParamMenu.h"

// The curve of a module along the keyboard: the ready-made ones, and the present one to draw on.
class RoomKeyMenu final : public ParamMenu
{
public:
	RoomKeyMenu(UiContext &context, int module)
		: ParamMenu(context, juce::String(instrument::ParameterRegistry::modulePrefix(module)) + instrument::roomkeys::CURVE_ID, ui::moduleColour(module))
	{
		write = [&context, module](int curve)
		{ context.processor.edits().changeSound([&] { instrument::RoomKeyPen(context.state, module).choose(curve); }); };
	}
};
