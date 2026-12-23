// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include "PhraseBoard.h"

// The movement of one knob along a phrase. The mouse draws it as soon as it touches the board; Shift selects a stretch, Alt
// takes a point or bends the line.
class PhraseCurve final : public PhraseBoard
{
public:
	explicit PhraseCurve(PhraseSheet &sheet);

	void show(int target);
	void showNotes(bool shown) { withNotes = shown; } // faint, behind
	void setFlat(bool on); // a line to look at: a click goes to who holds it
	void follow() override;
	int getTarget() const { return target; }

	std::function<juce::String(int target, float travel)> value; // a knob's travel in words
	std::function<void(juce::PopupMenu &, juce::Point<float>)> extendMenu;
	std::function<void(int result)> onMenu; // an entry of extendMenu

	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;
	bool keyPressed(const juce::KeyPress &key) override;
	void act(instrument::ClipAct act) override;

private:
	enum class Drag { None, Pan, Draw, Stretch, Point, Bend };
	void paintUnder(juce::Graphics &g) override;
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
	double grabTime = 0.0;
	bool editing = false, withNotes = false, flat = false;
};
