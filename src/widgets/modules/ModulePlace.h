// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/UiContext.h"

// Where a module stands in the room: its pan and its distance, read and moved together by the mouse.
class ModulePlace final
{
public:
	ModulePlace(UiContext &context, int module);

	double metres() const;	// from the listener, inside the walls
	double azimuth() const; // rad, 0 straight ahead
	double wall() const;	// how far it can go on this side, m
	void begin();
	void move(double pan, double metres); // -1 to 1; the distance stays with the keys when they hold it
	void end();
	void reset(); // straight ahead, at the usual distance
	void learn(bool distance, juce::Component *target) const;
	juce::String text() const;

	// The room as it is drawn: near things apart, far ones close together.
	static double stretched(double metres);
	static double metresOf(double stretch);

private:
	UiContext &ui;
	const int module;
	const juce::String prefix;
	juce::RangedAudioParameter &pan, &distance;
};
