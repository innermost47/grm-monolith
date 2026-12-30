// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/rolls/PhraseFrame.hpp"
#include "models/sequencer/ClipAct.hpp"
#include "widgets/rolls/phrase/PhraseSheet.h"

// A board of the phrase editor: a stretch of time across, the grid, the selection and the playhead. What stands on it is up
// to the notes (PhraseRoll) and to each curve (PhraseCurve).
class PhraseBoard : public juce::Component, public juce::SettableTooltipClient
{
public:
	explicit PhraseBoard(PhraseSheet &sheet);

	virtual void follow();	// the sheet changed
	virtual void act(instrument::ClipAct act) = 0; // on what is selected here, or on the bars in sight
	virtual void movePlayhead();	// once per refresh
	void zoom(float x, double factor); // the moment under the pointer stays there
	float x(double time) const { return frame.x(time); }
	const ui::PhraseFrame &getFrame() const { return frame; }

	std::function<void(const juce::String &)> onReadout; // what stands under the pointer

	virtual bool displaysLock() const = 0;
	bool keyPressed(const juce::KeyPress &key) override;
	void paint(juce::Graphics &g) final;
	void resized() override;
	void mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel) override;
	void mouseMagnify(const juce::MouseEvent &e, float factor) override { zoom(e.position.x, factor); }
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &e) override;

protected:
	virtual juce::Rectangle<float> plotArea() const { return getLocalBounds().toFloat(); } // where time is told
	virtual void paintUnder(juce::Graphics &) {}			// behind the grid
	virtual void paintBoard(juce::Graphics &g) = 0;
	virtual juce::String describe(juce::Point<float> position) const = 0;
	virtual bool climb(double) { return false; } // by a share of what is in sight, for what goes up and down
	void tell(juce::Point<float> position);
	juce::Point<float> pasting() const { return {frame.x(sheet.piece().first), frame.area.getCentreY()}; }
	bool inSelection(double time) const { return sheet.view().hasSelection() && time >= sheet.view().selectionStart && time < sheet.view().selectionEnd; }
	// Pulls the board under the pointer.
	void beginPan(const juce::MouseEvent &e) { grab = e.position; }
	void pan(const juce::MouseEvent &e);

	static constexpr float REACH = 6.0f;	  // px around a point, an edge or a curve
	static constexpr float CLICK_SLOP = 3.0f; // px a click may move

	PhraseSheet &sheet;
	ui::PhraseFrame frame;
	juce::Point<float> grab;

private:
	double drawnPlayhead = -1.0;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PhraseBoard)
};
