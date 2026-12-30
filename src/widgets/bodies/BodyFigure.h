// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "core/bodies/BodyDesigns.h"
#include "core/bodies/BodySolver.h"
#include "core/modules/ParameterRegistry.h"
#include "widgets/shell/UiContext.h"

// The body the knobs of a module describe, and its figure. The solver draws it when it builds it, on its own thread: until
// then, the figure is the one before.
class BodyFigure
{
public:
	BodyFigure(UiContext &context, int module) : ui(context), prefix(instrument::ParameterRegistry::modulePrefix(module)) {}

	// Reads the knobs again. Whether the figure is now another one.
	bool refresh()
	{
		asked = instrument::BodyDesigns::read([this](const std::string &suffix) { return static_cast<double>(ui.state.getRawParameterValue(prefix + juce::String(suffix))->load()); });
		if (figure != nullptr && drawn.sameBody(asked))
			return false;
		auto made = instrument::BodySolver::figure(asked);
		if (made == nullptr)
			return false;
		figure = std::move(made);
		drawn = asked;
		return true;
	}
	void clear() { figure = nullptr; }

	const instrument::BodyDesign &design() const { return asked; }
	const instrument::TableFigure *get() const { return figure.get(); }

private:
	UiContext &ui;
	const juce::String prefix;
	instrument::BodyDesign asked, drawn;
	std::shared_ptr<const instrument::TableFigure> figure;
};
