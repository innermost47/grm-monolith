// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/feel/FeelReading.h"
#include "widgets/feel/FeelPetal.h"

// The petal of a module, cut by its own body. When it follows the others: from the energy it is given to what becomes of its strokes, with
// Min at its shoulders, Middle halfway and Max at its tip. When it leads: how firmly it is played.
class ModulePetal final : public FeelPetal
{
public:
	ModulePetal(UiContext &context, int itsModule);

private:
	bool recut() override;
	FeelAnswer answer() override;
	bool sound(double elapsedSeconds) override;
	float struckNow() const override;
	bool strikes(double elapsedSeconds) override;

	float played() const; // how loud it sounds, as an input would stand on its petal

	const int module;
	const instrument::FeelReading feel;
	std::array<float, instrument::light::PITCHES> cut{};
	unsigned solved = 0;
};
