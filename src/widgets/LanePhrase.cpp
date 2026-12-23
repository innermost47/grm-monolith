// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "LanePhrase.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../models/ChoiceIconSet.hpp"
#include "../style/MenuPlace.h"

namespace
{
	constexpr int TOOLS = 26, GAP = 3, TOOL_COUNT = 3;
	constexpr int NOTES_ID = 1000; // after the knobs
	constexpr double WHOLE = 0.999; // of a phrase, or more
	constexpr const char *NOTES_ICON = "music-notes.svg";
}

LanePhrase::LanePhrase(UiContext &context, int m, TrackKnobs::ControlOf controls)
	: ui(context), data(context.processor.getSequencerData()), track(m), knobs(context, std::move(controls)), sheet(data, context.processor.edits()), roll(sheet, PhraseRoll::Ruler::Without),
	  curve(sheet), open(ui::IconId::enterFullscreen, "Open the roll", IconButton::Behaviour::momentary), fit(ui::IconId::cornersOut, "Show the whole phrase", IconButton::Behaviour::momentary)
{
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(track));
	setName(prefix + "lane_phrase");
	knobs.setTrack(track);
	open.setName(prefix + "open_roll");
	open.onClick = [this] { if (onOpen) onOpen(target); };
	fit.setName(prefix + "fit_phrase");
	fit.onClick = [this]
	{
		sheet.fit();
		roll.fitPitch();
	};
	what.setName(prefix + "written_here");
	what.onClick = [this] { chooseTarget(); };
	const auto tell = [this](const juce::String &text)
	{
		readout = text;
		repaint();
	};
	roll.onReadout = curve.onReadout = tell;
	curve.value = [this](int which, float travel) { return knobs.describe(which, travel); };
	curve.showNotes(true);
	sheet.onChange = [this] { refresh(); };
	for (auto *child : std::initializer_list<juce::Component *>{&roll, &open, &what})
		addAndMakeVisible(child);
	addChildComponent(curve);
	addChildComponent(fit);
	ui.frames.add(this);
}

LanePhrase::~LanePhrase() { ui.frames.remove(this); }

PhraseBoard &LanePhrase::board() { return target == instrument::NOTE_LANE ? static_cast<PhraseBoard &>(roll) : curve; }

bool LanePhrase::isWhole() const { return sheet.view().end - sheet.view().start >= WHOLE * sheet.drawn().length; }

void LanePhrase::load()
{
	if (pattern >= 0)
		views[pattern] = sheet.view();
	pattern = data.editedPattern.load();
	auto view = views.find(pattern);
	if (view == views.end())
	{
		instrument::PhraseView fresh;
		fresh.end = data.phrases.edit(pattern, track).length;
		view = views.emplace(pattern, fresh).first;
	}
	sheet.open(pattern, track, view->second, ui::moduleColour(track));
	write(sheet.view().lane);
}

void LanePhrase::write(int which)
{
	target = which;
	sheet.setLane(target);
	const bool notes = target == instrument::NOTE_LANE;
	if (!notes)
		curve.show(target);
	roll.setVisible(notes);
	curve.setVisible(!notes);
	const auto knob = notes ? instrument::ControlView{"Notes", {}, true} : knobs.control(target);
	what.setChoice({}, notes ? std::string(NOTES_ICON) : ui::targetIcon(knob.meaning));
	what.setTooltip("Written here: " + juce::String(knob.label).toLowerCase() + ". Click for the notes, or the curve of a knob.");
	repaint();
}

void LanePhrase::refresh()
{
	sheet.snap = sheet.grid().quarters();
	roll.follow();
	curve.follow();
	if (fit.isVisible() == isWhole())
		fit.setVisible(!isWhole());
}

void LanePhrase::visibilityChanged()
{
	if (isVisible())
		frame(0.0);
}

void LanePhrase::frame(double)
{
	if (!isVisible() || data.phrases.get(data.editedPattern.load(), track) == nullptr)
		return;
	if (data.editedPattern.load() != pattern)
		load();
	const bool whole = isWhole();
	const double length = sheet.drawn().length;
	sheet.refresh();
	if (whole && sheet.drawn().length != length) // as it was: all of it
		sheet.fit();
	const auto &view = sheet.view();
	if (const double at = sheet.playhead(); ui.view.pagesFollow.load() && at >= 0.0 && !isMouseButtonDown(true) && (at < view.start || at > view.end))
		sheet.setView(at, at + view.end - view.start);
	board().movePlayhead();
}

void LanePhrase::paintOverChildren(juce::Graphics &g)
{
	const auto area = board().getBounds().reduced(6, 2).toFloat();
	const auto text = readout.isNotEmpty() ? readout : target != instrument::NOTE_LANE ? juce::String(knobs.control(target).label) : juce::String();
	g.setColour(juce::Colour(ui::palette().warmWhite).withAlpha(0.7f));
	g.setFont(juce::FontOptions(ui::Typography{}.small));
	g.drawText(text, area.withHeight(15.0f), juce::Justification::centredLeft);
}

void LanePhrase::resized()
{
	auto area = getLocalBounds();
	const int side = juce::jmin(TOOLS, (area.getHeight() - (TOOL_COUNT - 1) * GAP) / TOOL_COUNT);
	auto tools = area.removeFromRight(TOOLS).withSizeKeepingCentre(TOOLS, area.getHeight());
	area.removeFromRight(GAP);
	for (auto *tool : std::initializer_list<juce::Component *>{&open, &what, &fit})
	{
		tool->setBounds(tools.removeFromTop(side).withSizeKeepingCentre(side, side));
		tools.removeFromTop(GAP);
	}
	roll.setBounds(area);
	curve.setBounds(area);
}

void LanePhrase::chooseTarget()
{
	juce::PopupMenu menu;
	juce::PopupMenu::Item notes("Notes");
	menu.addItem(notes.setID(NOTES_ID).setImage(MenuPill::menuIcon(NOTES_ICON)));
	menu.addSeparator();
	knobs.fill(menu, sheet.drawn());
	menu.showMenuAsync(ui::menuOptions(what), [self = juce::Component::SafePointer<LanePhrase>(this)](int result)
	{
		if (self != nullptr && result != 0)
			self->write(result == NOTES_ID ? static_cast<int>(instrument::NOTE_LANE) : result);
	});
}
