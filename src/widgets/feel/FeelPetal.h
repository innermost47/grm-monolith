// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include "models/feel/FeelAnswer.hpp"
#include "models/light/PetalLook.hpp"
#include "widgets/shell/UiContext.h"

// One petal of the Feel view, alive: it glides to what its source says, and remembers where it stood and what was struck there.
class FeelPetal
{
public:
	static constexpr int STRUCK = 6;
	struct Bead // a stroke, on the outline
	{
		float place = 0.0f, height = 0.0f;
		double age = -1.0; // s; below 0: none
	};

	FeelPetal(UiContext &context, juce::Colour itsColour) : ui(context), tint(itsColour) {}
	virtual ~FeelPetal() = default;

	bool advance(double elapsedSeconds); // false when nothing moved
	const PetalLook &look() const { return shown; }
	float place() const { return at; }
	bool alive() const { return shown.awake > 0.02f && shown.now > SEEN; }
	const std::array<Bead, STRUCK> &struck() const { return beads; }
	double beadLife() const { return BEAD_LIFE; }
	const std::optional<float> &stroke() const { return begun; } // how firm, on the refresh where it starts
	float swelling() const { return firm; }						 // how firm the last one turned out to be

protected:
	virtual bool recut() { return false; } // follows its body
	virtual FeelAnswer answer() = 0;
	virtual bool sound(double elapsedSeconds) = 0; // moves its figure
	virtual float struckNow() const = 0;		   // the firmness of what sounds
	virtual bool strikes(double elapsedSeconds) = 0; // a stroke starts

	UiContext &ui;
	instrument::light::PetalFigure figure;

private:
	static constexpr float SEEN = 0.004f;
	static constexpr double BEAD_LIFE = 6.0;					  // s
	static constexpr int RATE = 8, KEPT = 40 * RATE;			  // of what it remembers of itself, per second
	static constexpr double GROWS = 0.12;						  // s a stroke takes to tell how firm it is
	void remember(double elapsedSeconds);
	float stood(double secondsAgo) const;

	PetalLook shown;
	const juce::Colour tint;
	std::array<float, KEPT> past{};
	std::size_t head = 0;
	double due = 0.0, sinceStroke = 1.0;
	std::array<Bead, STRUCK> beads{};
	std::size_t bead = 0;
	std::optional<float> begun;
	float at = 0.0f, firm = 0.0f;
};
