// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "LanePhrase.h"
#include "Deletion.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../core/PhraseEdit.h"
#include "../models/ChoiceIconSet.hpp"
#include "../style/MenuPlace.h"

namespace
{
	constexpr int TOOLS = 26, GAP = 3, ROWS = 3, KEYS = 38, BAR = 7;
	constexpr double CLOSER = 1.5, ROWS_CLOSER = 1.3, PITCHES = 128.0; // for a click
	constexpr int NOTES_ID = 1000; // after the knobs
	constexpr double WHOLE = 0.999; // of a phrase, or more
	constexpr const char *NOTES_ICON = "music-notes.svg";
}

LanePhrase::LanePhrase(UiContext &context, int m, TrackKnobs::ControlOf controls, instrument::SequenceClipboard &clipboard)
	: ui(context), data(context.processor.getSequencerData()), track(m), knobs(context, std::move(controls)), sheet(data, context.processor.edits(), clipboard), roll(context, sheet, PhraseRoll::Ruler::Without),
	  keys(context, roll, sheet), curve(sheet), open(ui::IconId::enterFullscreen, "Open the roll"), closer(ui::IconId::plus, "Zoom in. The wheel with Ctrl does it too: over the notes for time, over the keys for pitch."),
	  further(ui::IconId::minus, "Zoom out"), fit(ui::IconId::fitWidth, "Show the whole phrase", IconButton::Behaviour::momentary)
{
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(track));
	setName(prefix + "lane_phrase");
	knobs.setTrack(track);
	open.setName(prefix + "open_roll");
	open.onClick = [this] { if (onOpen) onOpen(target); };
	closer.setName(prefix + "zoom_in");
	closer.onClick = [this] { zoom(1); };
	further.setName(prefix + "zoom_out");
	further.onClick = [this] { zoom(-1); };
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
	roll.control = [this](int which) { return knobs.control(which); };
	curve.showNotes(true);
	sheet.onChange = [this] { refresh(); };
	sheet.confirm = Deletion::asking(ui, *this);
	roll.onPitchChange = [this]
	{
		const auto &frame = roll.getFrame();
		up.setRangeLimits(0.0, PITCHES, juce::dontSendNotification);
		up.setCurrentRange(PITCHES - frame.high, frame.rows(), juce::dontSendNotification);
		keys.repaint();
		roll.repaint();
	};
	for (auto *child : std::initializer_list<juce::Component *>{&keys, &roll, &open, &what, &closer, &further, &fit})
		addAndMakeVisible(child);
	addChildComponent(curve);
	for (auto *bar : {&along, &up})
	{
		bar->setColour(juce::ScrollBar::thumbColourId, juce::Colour(ui::palette().darkGrey));
		bar->addListener(this);
		addAndMakeVisible(bar);
	}
	ui.frames.add(this);
}

LanePhrase::~LanePhrase() { ui.frames.remove(this); }

PhraseBoard &LanePhrase::board() { return target == instrument::NOTE_LANE ? static_cast<PhraseBoard &>(roll) : curve; }

bool LanePhrase::isWhole() const { return sheet.view().end - sheet.view().start >= WHOLE * sheet.drawn().length; }

void LanePhrase::load()
{
	if (shown.valid())
		views[shown] = sheet.view();
	shown = data.shown(track);
	auto view = views.find(shown);
	if (view == views.end())
	{
		instrument::PhraseView fresh;
		fresh.end = data.phrases.edit(shown).length;
		view = views.emplace(shown, fresh).first;
	}
	sheet.open(shown, view->second, ui::moduleColour(track));
	write(sheet.view().lane);
}

void LanePhrase::follow()
{
	if (data.shown(track) != shown)
		load();
}

void LanePhrase::write(int which)
{
	target = which;
	sheet.setLane(target);
	const bool notes = target == instrument::NOTE_LANE;
	if (!notes)
		curve.show(target);
	roll.setVisible(notes);
	keys.setVisible(notes);
	up.setVisible(notes);
	curve.setVisible(!notes);
	const auto knob = notes ? instrument::ControlView{"Notes", {}, true} : knobs.control(target);
	what.setChoice({}, notes ? std::string(NOTES_ICON) : ui::targetIcon(knob.meaning));
	what.setTooltip("Written here: " + juce::String(knob.label).toLowerCase() + ". A click chooses the notes, or the curve of a knob.");
	repaint();
}

void LanePhrase::refresh()
{
	sheet.snap = sheet.grid().quarters();
	roll.follow();
	curve.follow();
	const auto &view = sheet.view();
	along.setRangeLimits(0.0, juce::jmax(view.end, sheet.drawn().length), juce::dontSendNotification);
	along.setCurrentRange(view.start, view.end - view.start, juce::dontSendNotification);
	keys.repaint();
}

void LanePhrase::visibilityChanged()
{
	if (isVisible())
		frame(0.0);
}

void LanePhrase::frame(double elapsed)
{
	if (!isVisible() || data.phrases.get(data.shown(track)) == nullptr)
		return;
	follow();
	const bool whole = isWhole();
	const double length = sheet.drawn().length;
	sheet.setVoice(knobs.voice());
	sheet.refresh();
	if (whole && sheet.drawn().length != length) // as it was: all of it
		sheet.fit();
	if (ui.view.pagesFollow.load())
		sheet.followPlayhead();
	board().movePlayhead();
	if (keys.isVisible())
		keys.advance(elapsed);
}

void LanePhrase::look(double from) { sheet.setView(from, from + sheet.view().end - sheet.view().start); }

void LanePhrase::setLength(double quarters)
{
	sheet.edit(PhraseSheet::Touched::Notes, [&](instrument::Phrase &p) { instrument::PhraseEdit::resize(p, juce::jlimit(instrument::PHRASE_MIN_QUARTERS, instrument::PHRASE_MAX_QUARTERS, quarters)); });
	sheet.fit();
}

void LanePhrase::act(instrument::ClipAct wanted, bool all)
{
	const auto every = instrument::PhraseEdit::everyLane();
	sheet.select(0.0, 0.0);
	const auto part = all ? sheet.stretch() : sheet.piece();
	switch (wanted)
	{
	case instrument::ClipAct::Copy: return sheet.copy(every, part);
	case instrument::ClipAct::Cut:
		sheet.copy(every, part);
		return sheet.erase(every, part);
	case instrument::ClipAct::Paste: return sheet.paste(instrument::NOTE_LANE, part.first);
	case instrument::ClipAct::Duplicate: return sheet.duplicate(every, part);
	default: return;
	}
}

void LanePhrase::zoom(int way)
{
	const auto &view = sheet.view();
	const double at = sheet.playhead(), middle = at > view.start && at < view.end ? at : 0.5 * (view.start + view.end);
	board().zoom(board().x(middle), std::pow(CLOSER, way));
	if (target == instrument::NOTE_LANE)
		roll.zoomPitch(std::pow(ROWS_CLOSER, way), roll.getFrame().area.getCentreY());
}

void LanePhrase::scrollBarMoved(juce::ScrollBar *bar, double start)
{
	if (bar == &along)
		look(start);
	else
		roll.shiftPitch(PITCHES - start - roll.getFrame().high);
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
	const int side = juce::jmin(TOOLS, (area.getHeight() - (ROWS - 1) * GAP) / ROWS);
	const auto column = [&](std::initializer_list<juce::Component *> tools)
	{
		auto place = area.removeFromRight(side);
		for (auto *tool : tools)
		{
			tool->setBounds(place.removeFromTop(side));
			place.removeFromTop(GAP);
		}
		area.removeFromRight(GAP);
	};
	column({&open, &what});
	column({&closer, &further, &fit});
	const auto rightEdge = area.removeFromRight(BAR);
	const auto under = area.removeFromBottom(BAR);
	up.setBounds(rightEdge.withTrimmedBottom(BAR));
	curve.setBounds(area);
	keys.setBounds(area.removeFromLeft(KEYS));
	roll.setBounds(area);
	along.setBounds(under.withLeft(area.getX()));
}

void LanePhrase::chooseTarget()
{
	juce::PopupMenu menu;
	juce::PopupMenu::Item notes("Notes");
	menu.addItem(notes.setID(NOTES_ID).setTicked(target == instrument::NOTE_LANE).setImage(MenuPill::menuIcon(NOTES_ICON)));
	menu.addSeparator();
	knobs.fill(menu, sheet.drawn(), target);
	menu.showMenuAsync(ui::choiceOptions(what, menu), [self = juce::Component::SafePointer<LanePhrase>(this)](int result)
	{
		if (self != nullptr && result != 0)
			self->write(result == NOTES_ID ? static_cast<int>(instrument::NOTE_LANE) : result);
	});
}
