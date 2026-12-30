// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/recording/ExportFormat.hpp"
#include "widgets/shell/MenuPill.h"

namespace instrument
{
	class TakeExporter;
}

// What the file will be: its format, how fine it is, its rate. Only what that format can hold is offered.
class ExportChoice final : public juce::Component
{
public:
	explicit ExportChoice(instrument::TakeExporter &exporter);
	void refresh(double recorded); // Hz, of the take
	void resized() override;
	juce::PopupMenu kinds(), qualities(), rates(); // what each button offers
	static constexpr int LINE = 30, GAP = 6; // px

private:
	void choose(const instrument::ExportFormat &format);
	void ask(MenuPill &button, juce::PopupMenu menu);
	static juce::String told(double rate);

	instrument::TakeExporter &exporter;
	MenuPill kind{"Export format"}, quality{"Export quality"}, rate{"Export rate"};
	double recorded = 0.0;
};
