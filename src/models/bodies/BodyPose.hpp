// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <JuceHeader.h>
#include "models/bodies/ModuleGeom.hpp"
#include "models/speech/MouthOrder.hpp"
#include "models/strings/StringsPose.hpp"
#include "models/strings/TablePose.hpp"

namespace ui
{
	// A body as it is drawn: its knobs as shares of their travel (0 to 1), and how much it moves now.
	struct BodyPose
	{
		int geom = instrument::GEOM_OFF, material = 0;
		float size = 0.5f, thickness = 0.4f, tension = 0.5f, shape = 0.0f, strike = 0.25f, listen = 0.8f;
		std::array<float, 6> organs{0.5f, 0.5f, 0.5f, 0.6f, 0.5f, 0.1f}; // in the order of mouth::ORGANS
		int singer = 0; // whose mouth it is
		bool inhales = false;
		float ring = 0.0f, folds = 0.5f; // of a voice: the tube above its folds drawn in, and their size
		float energy = 0.0f; // 0 still, 1 a strong stroke
		double time = 0.0;	 // s
		bool struck = false; // by something that touches one point
		juce::Colour colour;
		std::array<instrument::MouthStroke, instrument::SHUTTERS> strokes{}; // of the consonant that mouth makes
		TablePose table; // of a string
		StringsPose strings; // on that table
	};
}
