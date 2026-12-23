// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <vector>

// A list of soft lines: a text, a few words at its right, one of them lit.
class RowList final : public juce::Component, private juce::ListBoxModel
{
public:
	struct Row
	{
		juce::String text, note;
		bool marked = false; // a drop of colour before it
		bool titled = false; // its note tells it apart: brighter
	};

	explicit RowList(const juce::String &name);
	void setRows(std::vector<Row> wanted);
	const std::vector<Row> &getRows() const { return rows; }
	void light(int row); // -1 for none
	int lit() const { return lighted; }
	void step(int way);	 // to the next line, and picks it
	std::function<void(int row)> onPick, onConfirm, onMenu; // a click, a double click, a right click

	void resized() override { list.setBounds(getLocalBounds()); }

private:
	int getNumRows() override { return static_cast<int>(rows.size()); }
	void paintListBoxItem(int row, juce::Graphics &g, int width, int height, bool selected) override;
	void listBoxItemClicked(int row, const juce::MouseEvent &e) override;
	void listBoxItemDoubleClicked(int row, const juce::MouseEvent &) override;
	juce::String getTooltipForRow(int row) override;
	juce::MouseCursor getMouseCursorForRow(int) override { return juce::MouseCursor::PointingHandCursor; }

	std::vector<Row> rows;
	int lighted = -1;
	juce::ListBox list;
};
