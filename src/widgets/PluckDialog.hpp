// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "Modal.h"
#include "core/PluckConstants.hpp"
#include "models/ModuleGeom.hpp"

class PluckDialog final : public Modal
{
public:
	PluckDialog(juce::AudioProcessorValueTreeState &state, const juce::String &prefix, const juce::String &module)
		: Modal(module + " / Pluck"),
		  tool(addParameterMenu(state, prefix + instrument::pluck::TOOL)),
		  span(addParameterMenu(state, prefix + instrument::pluck::SPAN)),
		  width(addParameterMenu(state, prefix + instrument::pluck::WIDTH)),
		  selection(*state.getParameter(prefix + instrument::pluck::TOOL), [this](float value)
		  {
			  choice = juce::roundToInt(value);
			  refresh();
		  }),
		  body(*state.getParameter(prefix + "geom"), [this](float value)
		  {
			  string = juce::roundToInt(value) == instrument::GEOM_STRING;
			  refresh();
		  })
	{
		tool.setTooltip("Select a finger or pick for any body.");
		span.setTooltip("Exposed length from grip to tip.");
		width.setTooltip("Width of the contact along the string.");
		addButton("Done");
		body.sendInitialUpdate();
		selection.sendInitialUpdate();
	}

private:
	void refresh()
	{
		using namespace instrument::pluck;
		span.setEnabled(choice >= Mizrab);
		width.setEnabled(string && choice != Classic);
		if (choice == Classic)
			setMessage("Classic preserves the original pluck. Choose a finger or pick to change the release on any body.");
		else
			setMessage(juce::String(choice >= Mizrab ? "A longer tip bends more and releases more slowly. "
				: "The finger sets the release. Hardness controls the push. ") +
				(string ? "A wider contact softens the upper partials." : "Contact width applies to strings only."));
	}

	juce::ComboBox &tool, &span, &width;
	int choice = instrument::pluck::Classic;
	bool string = false;
	juce::ParameterAttachment selection, body;
};
