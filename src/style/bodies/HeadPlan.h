// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <vector>
#include "models/bodies/BodyPose.hpp"
#include "models/winds/AirwayShape.hpp"
#include "style/SketchShapes.h"

// Where everything stands in a head cut in two, from the airway that the mouth of the engine leaves (see Mouth). The roof of the
// mouth and the back of the throat stay; the tongue lies as far from them as the air is wide. It is drawn on a plan of its own, 430 by 392,
// the face to the left; onSheet() turns it to the right. `u` goes along the roof: 0 behind the teeth, 1 at the folds.
class HeadPlan
{
public:
	struct Puff { sketch::Spot at; float alpha; }; // of the air on its way

	explicit HeadPlan(const ui::BodyPose &pose);
	static juce::AffineTransform onSheet();

	float width(float u) const; // of the air there
	float top() const { return hump; } // where the tongue is the highest
	sketch::Spot under(float u, float distance) const; // from the roof, straight into the mouth
	std::vector<sketch::Spot> roof(float from, float to, const std::function<float(float)> &distance) const;
	std::vector<sketch::Spot> palate() const; // the soft one
	std::vector<Puff> puffs() const;

	float gap = 0.0f, round = 0.0f; // between the lips, and how far forward they come
	float jaw = 0.0f, folds = 0.0f; // how low the one is, the height of the others
	float parted = 0.0f;			// half of what is left between the folds
	bool sings = false;

private:
	const ui::BodyPose &pose;
	double wide[instrument::AIRWAY_SECTIONS];
	float hump = 0.5f;
};
