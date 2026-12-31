// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include "models/rolls/LaneLevel.hpp"
#include "widgets/rolls/phrase/PhraseBoard.h"

// Draw a knob's movement, drag a point, Shift-select a stretch or Alt-bend a segment.
class PhraseCurve final : public PhraseBoard
{
public:
	enum class Place { Rack, Track };
	PhraseCurve(PhraseSheet &sheet, Place place);
	void takeHand();

	void show(int target);
	void showNotes(bool shown) { withNotes = shown; } // faint, behind
	void setFlat(bool on); // a line to look at: a click goes to who holds it
	void follow() override;
	int getTarget() const { return target; }

	std::function<juce::String(int target, float travel)> value; // a knob's travel in words
	std::function<juce::PopupMenu()> shapesMenu;
	std::function<std::vector<instrument::LaneLevel>(int target)> levels; // the heights that mean something

	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel) override;
	bool displaysLock() const override { return sheet.isLocked(target); }
	bool keyPressed(const juce::KeyPress &key) override;
	void act(instrument::ClipAct act) override;

private:
	const Place place;
	enum class Drag { None, Pan, Draw, Stretch, Point, Bend };
	void paintUnder(juce::Graphics &g) override;
	void paintLevels(juce::Graphics &g) const;
	void paintBoard(juce::Graphics &g) override;
	juce::String describe(juce::Point<float> position) const override;
	bool isSwitch() const;
	const instrument::Phrase::Curve &curve() const { return sheet.drawn().curve(target); }
	std::optional<std::size_t> pointAt(juce::Point<float> position) const;
	std::optional<std::size_t> segmentAt(juce::Point<float> position) const; // the point it leaves from
	Drag dragAt(const juce::MouseEvent &e) const;
	void drawTo(juce::Point<float> position);
	void run(int item, juce::Point<float> position);
	void showMenu(juce::Point<float> position);

	int target = instrument::LfoNone + 1;
	Drag drag = Drag::None;
	instrument::Phrase before; // when the button went down
	instrument::Phrase::Curve stroke;
	std::size_t grabbed = 0;
	PhraseSheet::Stretch group{}; // time selection at the start of a point drag
	std::optional<instrument::GesturePoint> selected;
	double grabTime = 0.0, lastTime = 0.0;
	bool editing = false, withNotes = false, flat = false;
};
