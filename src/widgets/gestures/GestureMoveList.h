// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "core/gestures/GestureMoves.h"
#include "widgets/gestures/GestureMoveRow.h"

// What a gesture moves, a row for each.
class GestureMoveList final : public juce::Component, private FrameClock::Listener
{
public:
	GestureMoveList(UiContext &context, int module, int slot);
	~GestureMoveList() override;

	int rows() const { return static_cast<int>(shown.size()); }
	int fullHeight() const { return rows() * (GestureMoveRow::HEIGHT + GAP); }
	int leastHeight() const { return rows() * (GestureMoveRow::LOW + GAP); }
	std::function<void()> onChange; // the rows are not the same any more

	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	std::vector<instrument::GestureRoute> held() const;

	static constexpr int GAP = 4;
	UiContext &ui;
	const int module, slot;
	const instrument::GestureMoves moves;
	std::vector<instrument::GestureRoute> known; // what the rows were made for
	int names = -1;
	std::vector<std::unique_ptr<GestureMoveRow>> shown;
};
