// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/TarabWire.h"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/sympathetic/TarabTuning.h"
#include "core/tuning/Tuning.h"
#include "style/MenuPlace.h"
#include "widgets/keys/tuning/PitchMenu.hpp"

using namespace instrument;

namespace
{
	constexpr int UNDER = 14, OVER = 21; // semitones shown around Sa
	constexpr float HEAD = 40.0f, KNOB = 5.5f;
}

TarabWire::TarabWire(UiContext &context, int module, int i)
	: ParamControl(context, juce::String(ParameterRegistry::modulePrefix(module)) + juce::String(TarabTuning::wireId(i)), ui::moduleColour(module)), index(i),
	  link(parameter, [this](float value) { choice = juce::roundToInt(value); describe(); })
{
	setName(getParameterId());
	setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
	link.sendInitialUpdate();
}

int TarabWire::pitch() const { return TarabTuning::pitch(raga, tonic, index, choice); }
bool TarabWire::isPinned() const { return choice >= tarab::FIRST_PIN; }

void TarabWire::setRaga(int r, int sa)
{
	raga = r;
	tonic = sa;
	describe();
}

void TarabWire::describe()
{
	const int note = pitch();
	const auto text = note < 0 ? juce::String("Silent")
							   : juce::String(TarabTuning::swara(note, tonic)) + " / " + juce::String::fromUTF8(TarabTuning::solfege(note).c_str()) + " / " + juce::String(TarabTuning::noteLabel(note));
	setTitle("String " + juce::String(index + 1));
	setDescription(text);
	repaint();
}

juce::Rectangle<float> TarabWire::run() const { return getLocalBounds().toFloat().withTrimmedTop(HEAD + KNOB).withTrimmedBottom(2.0f); }

float TarabWire::heightOf(int note) const
{
	const auto way = run();
	return way.getBottom() - way.getHeight() * juce::jlimit(0.05f, 1.0f, static_cast<float>(note - tonic + UNDER) / static_cast<float>(UNDER + OVER));
}

void TarabWire::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const int note = pitch();
	const auto way = run();
	const float x = way.getCentreX(), alpha = isEnabled() ? 1.0f : 0.45f;
	auto head = getLocalBounds().removeFromTop(static_cast<int>(HEAD));
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	g.setColour(juce::Colour(isBeingLearned() ? p.amber : note < 0 ? p.mediumGrey : p.warmWhite).withMultipliedAlpha(alpha));
	g.drawFittedText(isBeingLearned() ? "CC?" : note < 0 ? "Off" : juce::String(Tuning::noteName(note)), head.removeFromTop(20), juce::Justification::centred, 1, 0.7f);
	g.setFont(juce::FontOptions(ui::Typography{}.small));
	g.setColour(juce::Colour(p.mediumGrey).withMultipliedAlpha(alpha));
	if (note >= 0)
		g.drawFittedText(TarabTuning::swara(note, tonic), head, juce::Justification::centredTop, 2, 0.8f);
	g.setColour(juce::Colour(p.obsidian));
	g.fillRoundedRectangle(way.withSizeKeepingCentre(4.0f, way.getHeight()), 2.0f);
	if (note < 0)
		return;
	const float top = heightOf(note);
	g.setColour(accent.withMultipliedAlpha(alpha));
	g.fillRoundedRectangle(x - 1.5f, top, 3.0f, way.getBottom() - top, 1.5f);
	const auto end = juce::Rectangle<float>(2.0f * KNOB, 2.0f * KNOB).withCentre({x, top});
	if (isPinned()) // tuned by hand
	{
		g.setColour(juce::Colour(p.warmWhite).withMultipliedAlpha(alpha));
		g.fillEllipse(end);
	}
	else
		g.fillEllipse(end.reduced(1.0f));
}

void TarabWire::mouseDown(const juce::MouseEvent &e)
{
	pulled = false;
	from = juce::jmax(0, pitch() < 0 ? tonic : pitch());
	ParamControl::mouseDown(e);
}

void TarabWire::mouseDrag(const juce::MouseEvent &e)
{
	if (e.mods.isPopupMenu() || (!pulled && std::abs(e.getDistanceFromDragStartY()) < 4))
		return;
	if (!std::exchange(pulled, true))
		link.beginGesture();
	const float step = juce::jmax(5.0f, run().getHeight() / static_cast<float>(UNDER + OVER)); // px a semitone
	const int note = juce::jlimit(MIDI_NOTE_MIN, MIDI_NOTE_MAX, from - juce::roundToInt(static_cast<float>(e.getDistanceFromDragStartY()) / step));
	link.setValueAsPartOfGesture(static_cast<float>(tarab::FIRST_PIN + note));
}

void TarabWire::mouseUp(const juce::MouseEvent &e)
{
	if (std::exchange(pulled, false))
		link.endGesture();
	else if (!e.mods.isPopupMenu() && e.getNumberOfClicks() == 1 && e.getPosition().y < static_cast<int>(HEAD))
		open();
}

void TarabWire::mouseDoubleClick(const juce::MouseEvent &e)
{
	if (!e.mods.isPopupMenu())
		link.setValueAsCompleteGesture(static_cast<float>(tarab::AUTOMATIC));
}

void TarabWire::open()
{
	const auto names = parameter.getAllValueStrings();
	juce::PopupMenu menu;
	for (int i = 0; i < tarab::FIRST_PIN; ++i)
		menu.addItem(i + 1, names[i], true, i == choice);
	pitchMenu::addPitches(menu, tarab::FIRST_PIN, choice, names);
	menu.showMenuAsync(ui::choiceOptions(*this, menu), [self = juce::Component::SafePointer<TarabWire>(this)](int result)
	{
		if (self != nullptr && result > 0)
			self->link.setValueAsCompleteGesture(static_cast<float>(result - 1));
	});
}
