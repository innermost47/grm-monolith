// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/LanePhrase.h"
#include "widgets/shell/Deletion.h"
#include "widgets/rolls/phrase/PhrasePainter.h"
#include "style/IconLibrary.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/rolls/PhraseEdit.h"
#include "models/window/ChoiceIconSet.hpp"
#include "style/MenuPlace.h"

namespace
{
	constexpr int TOOLS = 26, GAP = 3, ROWS = 3, KEYS = 38, BAR = 7;
	constexpr double CLOSER = 1.5, ROWS_CLOSER = 1.3, PITCHES = 128.0; // for a click
	constexpr int NOTES_HEIGHT = 116, CURVE_HEIGHT = 56, DIVIDER = 10; // px
	constexpr int NOTES_ID = 1000; // after the knobs
	constexpr double WHOLE = 0.999; // of a phrase, or more
	constexpr const char *NOTES_ICON = "music-notes.svg";
}

LanePhrase::LanePhrase(UiContext &context, int m, TrackKnobs::ControlOf controls, instrument::SequenceClipboard &clipboard)
	: ui(context), data(context.processor.getSequencerData()), track(m), knobs(context, std::move(controls)), sheet(data, context.processor.edits(), clipboard), roll(context, sheet, PhraseRoll::Ruler::Without),
	  keys(context, roll, sheet), curve(sheet, PhraseCurve::Place::Track), shapes(sheet, knobs, curve),
	  open(ui::IconId::enterFullscreen, "Open the roll"), closer(ui::IconId::plus, "Zoom in. The wheel with Ctrl does it too: over the notes for time, over the keys for pitch."),
	  further(ui::IconId::minus, "Zoom out"), fit(ui::IconId::fitWidth, "Show the whole phrase", IconButton::Behaviour::momentary)
{
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(track));
	setName(prefix + "lane_phrase");
	knobs.setTrack(track);
	open.setName(prefix + "open_roll");
	open.onClick = [this] { if (onOpen) onOpen(getTarget()); };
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
	what.onClick = [this] { chooseTarget(false); };
	selector.setName(prefix + "curve_selector");
	setInterceptsMouseClicks(false, true); // the track controls remain reachable behind the empty left column
	selector.setTooltip("Select a curve to display under the roll.");
	divider.setName(prefix + "automation_divider");
	divider.onTake = [this] { takenHeight = curve.getHeight(); };
	divider.onPull = [this](int by)
	{
		if (!divider.isVisible())
			return;
		ui.view.laneCurveHeights[static_cast<std::size_t>(track)].store(juce::jlimit(CURVE_HEIGHT, maximumHeight, takenHeight + by));
		resized();
	};
	divider.onDoubleClick = [this]
	{
		ui.view.laneCurveHeights[static_cast<std::size_t>(track)].store(0);
		resized();
	};
	addChildComponent(divider);
	selector.onClick = [this] { chooseTarget(true); };
	addChildComponent(selector);
	addChildComponent(shapes);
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
		remember();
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

PhraseBoard &LanePhrase::board() { return roll.isVisible() && (!curve.isVisible() || sheet.hand == instrument::NOTE_LANE) ? static_cast<PhraseBoard &>(roll) : curve; }

bool LanePhrase::isWhole() const { return sheet.view().end - sheet.view().start >= WHOLE * sheet.drawn().length; }

void LanePhrase::remember()
{
	if (!shown.valid() || shown != sheet.getPattern() || sheet.view().rowHeight <= 0.0f)
		return;
	const std::lock_guard<std::mutex> lock(ui.view.rollMutex);
	if (restored == ui.view.restored.load())
		ui.view.laneViews[shown] = sheet.view();
}

void LanePhrase::load()
{
	shown = data.shown(track);
	instrument::PhraseView view;
	view.end = data.phrases.edit(shown).length;
	{
		const std::lock_guard<std::mutex> lock(ui.view.rollMutex);
		restored = ui.view.restored.load();
		if (const auto found = ui.view.laneViews.find(shown); found != ui.view.laneViews.end())
			view = found->second;
	}
	roll.reopen();
	sheet.open(shown, view, ui::moduleColour(track));
	write(sheet.view().lane);
}

void LanePhrase::follow()
{
	if (data.shown(track) != shown || restored != ui.view.restored.load())
		load();
}

void LanePhrase::place(juce::Rectangle<int> grid, juce::Rectangle<int> tools)
{
	const auto previous = controls;
	controls = tools.translated(0, -grid.getY());
	const bool moved = std::exchange(gridLeft, grid.getX()) != grid.getX() || controls != previous;
	const auto bounds = grid.withLeft(0);
	const bool sameSize = bounds.getWidth() == getWidth() && bounds.getHeight() == getHeight();
	setBounds(bounds);
	if (sameSize && moved)
		resized();
}

void LanePhrase::write(int which)
{
	target = which;
	sheet.setLane(target);
	const bool notes = target == instrument::NOTE_LANE;
	if (!notes)
		curve.show(target);
	sheet.hand = target;
	const auto knob = notes ? instrument::ControlView{"Notes", {}, true} : knobs.control(target);
	what.setChoice({}, notes ? std::string(NOTES_ICON) : ui::targetIcon(knob.meaning));
	what.setTooltip("Written here: " + juce::String(knob.label).toLowerCase() + ". A click chooses the notes, or the curve of a knob.");
	readout.clear();
	resized();
	repaint();
}

void LanePhrase::refresh()
{
	sheet.snap = sheet.drawn().paint ? sheet.drawn().paintGrid(sheet.grid().barQuarters()) : sheet.grid().quarters();
	roll.follow();
	curve.follow();
	remember();
	const auto &view = sheet.view();
	along.setRangeLimits(0.0, juce::jmax(view.end, sheet.drawn().length), juce::dontSendNotification);
	along.setCurrentRange(view.start, view.end - view.start, juce::dontSendNotification);
	keys.repaint();
	if (divider.isVisible() && !curve.isVisible())
		repaint(curve.getBounds());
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
	updateShapes();
	if (whole && sheet.drawn().length != length) // as it was: all of it
		sheet.fit();
	if (ui.view.pagesFollow.load())
		sheet.followPlayhead();
	if (roll.isVisible())
		roll.movePlayhead();
	if (curve.isVisible())
		curve.movePlayhead();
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
	if (roll.isVisible())
		roll.zoomPitch(std::pow(ROWS_CLOSER, way), roll.getFrame().area.getCentreY());
}

void LanePhrase::scrollBarMoved(juce::ScrollBar *bar, double start)
{
	if (bar == &along)
		look(start);
	else
		roll.shiftPitch(PITCHES - start - roll.getFrame().high);
}

void LanePhrase::selectCurve(int which)
{
	selectedCurve = which;
	sheet.hand = which;
	readout.clear();
	resized();
}

bool LanePhrase::hitTest(int x, int y)
{
	// Empty automation space must not pass mouse gestures to the step editor.
	return x >= gridLeft || juce::Component::hitTest(x, y);
}

void LanePhrase::paint(juce::Graphics &g)
{
	if (!divider.isVisible())
		return;
	const auto &palette = ui::palette();
	const auto edge = divider.getBounds().toFloat();
	g.setColour(juce::Colour(palette.mediumGrey).withAlpha(0.25f));
	g.drawHorizontalLine(juce::roundToInt(edge.getCentreY()), edge.getX(), edge.getRight());

	// Only the label has a backing. The grid keeps the same surface as the roll.
	auto label = selector.getBounds().toFloat().expanded(GAP);
	label = label.withLeft(label.getX() - TOOLS);
	g.setColour(juce::Colour(palette.charcoalDark).brighter(0.045f));
	g.fillRoundedRectangle(label, 8.0f);
	IconLibrary::getInstance().draw(g, "wave-sine.svg", label.removeFromLeft(TOOLS).withSizeKeepingCentre(17.0f, 17.0f), ui::moduleColour(track));
	if (!curve.isVisible() && curve.getWidth() > 0)
	{
		auto frame = curve.getFrame();
		frame.area.translate(static_cast<float>(curve.getX()), static_cast<float>(curve.getY()));
		PhrasePainter::grid(g, frame, sheet.grid(), sheet.snap);
	}
}

void LanePhrase::paintOverChildren(juce::Graphics &g)
{
	auto area = board().getBounds().reduced(6, 2).toFloat();
	if (roll.isVisible())
		area.removeFromTop(RollBrushBar::HEIGHT);
	const auto text = readout.isNotEmpty() ? readout : target != instrument::NOTE_LANE ? juce::String(knobs.control(target).label) : juce::String();
	g.setColour(juce::Colour(ui::palette().warmWhite).withAlpha(0.7f));
	g.setFont(juce::FontOptions(ui::Typography{}.small));
	g.drawText(text, area.withHeight(15.0f), juce::Justification::centredLeft);
}

void LanePhrase::updateShapes()
{
	const bool show = selector.isVisible() && curve.isVisible() && ui.view.shown() != instrument::MainView::Focus;
	shapes.setVisible(show);
	if (show)
		shapes.setEnabled(!curve.displaysLock());
}

void LanePhrase::resized()
{
	auto area = getLocalBounds().withTrimmedLeft(gridLeft);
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
	const bool notes = target == instrument::NOTE_LANE;
	const int first = juce::jmax(NOTES_HEIGHT, controls.getBottom() + GAP);
	maximumHeight = getHeight() - BAR - DIVIDER - first;
	const bool roomy = notes && maximumHeight >= CURVE_HEIGHT;
	const bool split = roomy && selectedCurve != instrument::NOTE_LANE;
	divider.setVisible(roomy);
	selector.setVisible(roomy);
	if (roomy)
		selector.setChoice(split ? juce::String(knobs.control(selectedCurve).label) : juce::String("No curve"));
	const int lane = split ? selectedCurve : target;
	if (lane != instrument::NOTE_LANE && curve.getTarget() != lane)
		curve.show(lane);
	curve.showNotes(!split);
	roll.setVisible(notes);
	keys.setVisible(notes);
	up.setVisible(notes);
	curve.setVisible(!notes || split);
	updateShapes();
	column({&open, &what});
	column({&closer, &further, &fit});
	const auto rightEdge = area.removeFromRight(BAR);
	const auto under = area.removeFromBottom(BAR);
	if (roomy)
	{
		const int asked = ui.view.laneCurveHeights[static_cast<std::size_t>(track)].load();
		const int height = juce::jlimit(CURVE_HEIGHT, maximumHeight, asked > 0 ? asked : area.getHeight() * 2 / 5);
		curve.setBounds(area.removeFromBottom(height).withTrimmedLeft(KEYS));
		divider.setBounds(area.removeFromBottom(DIVIDER).withLeft(GAP).withRight(getWidth() - GAP));
		selector.setBounds(curve.getX() - controls.getWidth() - 2 * GAP, curve.getY(), controls.getWidth(), TOOLS);
		constexpr int SHAPES_WIDTH = 88;
		shapes.setBounds(selector.getRight() - SHAPES_WIDTH, selector.getBottom() + GAP, SHAPES_WIDTH, TOOLS);
	}
	else
		curve.setBounds(area);
	up.setBounds(rightEdge.withTop(area.getY()).withBottom(area.getBottom()));
	keys.setBounds(area.removeFromLeft(KEYS));
	roll.setBounds(area);
	along.setBounds(under.withLeft(area.getX()));
	if (shown.valid() && sheet.view().rowHeight <= 0.0f && roll.getHeight() > 0)
		roll.fitPitch();
	repaint();
}

void LanePhrase::chooseTarget(bool below)
{
	const int selected = below ? selectedCurve : target;
	juce::PopupMenu menu;
	juce::PopupMenu::Item notes(below ? "No curve" : "Notes");
	menu.addItem(notes.setID(NOTES_ID).setTicked(selected == instrument::NOTE_LANE).setImage(MenuPill::menuIcon(NOTES_ICON)));
	menu.addSeparator();
	knobs.fill(menu, sheet.drawn(), selected);
	menu.showMenuAsync(ui::choiceOptions(below ? selector : what, menu), [self = juce::Component::SafePointer<LanePhrase>(this), below](int result)
	{
		if (self == nullptr || result == 0)
			return;
		const int which = result == NOTES_ID ? static_cast<int>(instrument::NOTE_LANE) : result;
		if (below)
			self->selectCurve(which);
		else
			self->write(which);
	});
}
