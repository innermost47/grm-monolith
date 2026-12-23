// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PhraseEditor.h"
#include "../PluginProcessor.h"
#include "../core/GestureShapes.h"
#include "../core/GestureTargets.h"
#include "../core/ParameterRegistry.h"
#include "../core/PhraseEdit.h"
#include "../models/ChoiceIconSet.hpp"
#include "../style/IconLibrary.h"
#include "../style/MenuPlace.h"

using instrument::GestureShapes;
using instrument::GestureTargets;
using instrument::Phrase;
using instrument::PhraseEdit;
using Touched = PhraseSheet::Touched;

namespace
{
	constexpr int TOOLBAR = 34, SCROLL = 9, BUTTON = 28, GAP = 5, LEFT = 112;
	constexpr int CURVE = 50, CURVE_MOST = 84, ROLL_LEAST = 116, MOST_CURVES = 8; // px
	constexpr float ROLL_SHARE = 0.42f; // of the height, at least
	constexpr int STEPS = 0, PHRASE = 1;										   // what the track plays
	constexpr int SHAPE_ID = 1000;
	enum Shape { Reset, Flat, FirstReady };

	struct Snap
	{
		const char *name;
		double quarters; // 0: free, negative: a bar
	};
	constexpr Snap SNAPS[] = {{"Free", 0.0}, {"Bar", -1.0}, {"1/2", 2.0}, {"1/4", 1.0}, {"1/4 T", 2.0 / 3.0}, {"1/8", 0.5}, {"1/8 T", 1.0 / 3.0}, {"1/16", 0.25}, {"1/16 T", 1.0 / 6.0}, {"1/32", 0.125}};
	constexpr int DEFAULT_SNAP = 7;
}

PhraseEditor::PhraseEditor(UiContext &context, ControlOf controls)
	: ui(context), data(context.processor.getSequencerData()), controlOf(std::move(controls)), sheet(data, context.processor.edits()), roll(sheet), keys(roll, sheet),
	  instrument(context, 0), source("Track plays", {"Steps", "Phrase"}),
	  pencil(ui::IconId::pencil, "Pencil: a click writes a note", IconButton::Behaviour::toggle), loop(ui::IconId::loop, "Loop the gold range of the ruler", IconButton::Behaviour::toggle),
	  ghosts(ui::IconId::ghost, "Show the curves behind the notes", IconButton::Behaviour::toggle), followHead(ui::IconId::crosshair, "Follow the playhead", IconButton::Behaviour::toggle),
	  fit(ui::IconId::cornersOut, "Show the whole phrase"), whole(ui::IconId::caretUp, "Take the room of the view, or give it back. The edge above can be pulled too.", IconButton::Behaviour::toggle, ui::IconId::caretDown)
{
	setName("Phrase editor");
	const auto grey = juce::Colour(ui::palette().mediumGrey);
	name.setFont(juce::FontOptions(ui::Typography{}.subtitle, juce::Font::bold));
	name.setBorderSize({});
	readout.setFont(juce::FontOptions(ui::Typography{}.regular));
	readout.setJustificationType(juce::Justification::centredRight);
	readout.setColour(juce::Label::textColourId, grey);
	readout.setMinimumHorizontalScale(0.7f);
	lengthLabel.setText("Bars", juce::dontSendNotification);
	lengthLabel.setFont(juce::FontOptions(ui::Typography{}.regular));
	lengthLabel.setColour(juce::Label::textColourId, grey);
	length.setName("Phrase length");
	length.setEditable(true);
	length.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	length.setJustificationType(juce::Justification::centred);
	length.setColour(juce::Label::backgroundColourId, juce::Colour(ui::palette().charcoalDark));
	length.setTooltip("Length of the phrase in bars, as long as wanted. Click to type.");
	length.onTextChange = [this] { setLength(length.getText()); };

	kind.setTooltip("How the phrase is written");
	kind.onClick = [this] { chooseRoll(!rolls.isVisible()); };
	rolls.onPick = [this](int picked)
	{
		ui.view.roll[static_cast<std::size_t>(track)].store(picked);
		chooseRoll(false);
	};
	source.setTooltip("What the track plays: its steps, or this phrase. Back on the steps, its first notes are written in them, as far as their pages go; the phrase is kept. The curves play over both.");
	source.onChoose = [this](int index) { playPhrase(index == PHRASE); };
	knobs.setName("Phrase curves");
	knobs.setTooltip("Open the curve of a knob. A dot marks those that are drawn. Turning a knob opens its curve too.");
	knobs.setTextWhenNothingSelected("Curve of...");
	knobs.onChange = [this]
	{
		if (const int target = knobs.getSelectedId(); target > instrument::LfoNone)
			showCurve(target);
	};
	snap.setName("Phrase snap");
	snap.setTooltip("Magnetic grid. Hold Ctrl to ignore it for one gesture.");
	for (int i = 0; i < static_cast<int>(std::size(SNAPS)); ++i)
		snap.addItem(SNAPS[i].name, i + 1);
	snap.onChange = [this] { refresh(); };
	snap.setSelectedId(DEFAULT_SNAP + 1, juce::dontSendNotification);

	close_.setTooltip("Back to the four tracks. Everything is kept.");
	close_.onClick = [this] { close(); };
	pencil.onClick = [this] { sheet.pencil = pencil.getToggleState(); };
	loop.onClick = [this] { sheet.edit(Touched::Curves, [this](Phrase &p) { p.loop = loop.getToggleState(); }); };
	ghosts.setToggleState(true, juce::dontSendNotification);
	ghosts.onClick = [this]
	{
		sheet.ghosts = ghosts.getToggleState();
		roll.repaint();
	};
	followHead.setToggleState(true, juce::dontSendNotification);
	followHead.onClick = [this] { sheet.followPlayhead = followHead.getToggleState(); };
	fit.setName("Whole phrase");
	fit.onClick = [this]
	{
		sheet.fit();
		roll.fitPitch();
	};
	whole.setName("Whole height");
	whole.onClick = [this]
	{
		ui.view.phraseWhole.store(!ui.view.phraseWhole.load());
		if (onResize)
			onResize();
	};
	scroll.setAutoHide(false);
	scroll.setColour(juce::ScrollBar::thumbColourId, juce::Colour(ui::palette().darkGrey));
	scroll.addListener(this);

	const auto tell = [this](const juce::String &text) { readout.setText(text, juce::dontSendNotification); };
	sheet.onChange = [this] { refresh(); };
	roll.onReadout = tell;
	roll.onPitchChange = [this] { keys.repaint(); roll.repaint(); };
	keys.onPlay = [this](int note, float velocity) { ui.processor.screenKeys().play(note, velocity); };
	for (auto *child : std::initializer_list<juce::Component *>{&name, &instrument, &kind, &source, &knobs, &pencil, &snap, &loop, &lengthLabel, &length, &ghosts, &followHead, &fit, &readout, &whole, &close_, &keys, &roll, &scroll})
		addAndMakeVisible(child);
	for (int i = 0; i < MOST_CURVES; ++i)
	{
		Lane lane{std::make_unique<PhraseCurve>(sheet), std::make_unique<PhraseCurveHead>()};
		auto &board = *lane.board;
		auto &head = *lane.head;
		board.onReadout = tell;
		board.value = [this](int target, float travel) { return describe(target, travel); };
		board.extendMenu = [this, &board](juce::PopupMenu &menu, juce::Point<float>) { fillShapes(menu, board.getTarget(), SHAPE_ID); };
		board.onMenu = [this, &board](int result) { applyShape(board.getTarget(), result - SHAPE_ID); };
		head.onShapes = [this, &board, &head] { chooseShape(board.getTarget(), head); };
		head.onReset = [this, &board] { applyShape(board.getTarget(), Reset); };
		addChildComponent(board);
		addChildComponent(head);
		lanes.push_back(std::move(lane));
	}
	addChildComponent(rolls);
	setVisible(false);
	ui.frames.add(this);
}

PhraseEditor::~PhraseEditor()
{
	ui.frames.remove(this);
	ui.processor.getPhraseRecorder().listenTo(-1);
}

int PhraseEditor::laneOf(int whichPattern, int whichTrack) const
{
	if (whichPattern == pattern && whichTrack == track && isVisible())
		return sheet.view().lane;
	const auto found = views.find({whichPattern, whichTrack});
	return found != views.end() ? found->second.lane : static_cast<int>(instrument::NOTE_LANE);
}

void PhraseEditor::open(int newTrack)
{
	remember();
	track = newTrack;
	name.setText(juce::String(instrument::MODULE_NAMES[track]), juce::dontSendNotification);
	name.setColour(juce::Label::textColourId, ui::moduleInk(track));
	instrument.setModule(track);
	setVisible(true);
	chooseRoll(false);
	ui.processor.getPhraseRecorder().listenTo(track);
	const bool first = views.find({data.editedPattern.load(), track}) == views.end();
	load(data.editedPattern.load());
	if (onResize)
		onResize();
	if (first)
		roll.fitPitch(); // its height is known now
	roll.grabKeyboardFocus();
}

void PhraseEditor::chooseRoll(bool choosing)
{
	const int now = ui.view.roll[static_cast<std::size_t>(track)].load();
	const auto &info = instrument::ROLLS[static_cast<std::size_t>(now)];
	kind.setChoice(info.name, info.icon);
	if (choosing)
		rolls.open(ui::moduleColour(track), now);
	else
		rolls.setVisible(false);
}

void PhraseEditor::remember()
{
	if (pattern >= 0 && isVisible())
		views[{pattern, track}] = sheet.view();
}

void PhraseEditor::load(int newPattern)
{
	pattern = newPattern;
	const auto grid = data.grid(pattern);
	if (data.phrases.get(pattern, track) == nullptr)
	{
		const auto &steps = data.steps(pattern, track);
		auto phrase = PhraseEdit::fromSteps(steps, grid, instrument::SEQ_DEFAULT_NOTES[track]);
		// A track without a step starts with one held note; otherwise it goes on with its steps until a note is touched.
		phrase.enabled = PhraseEdit::notesOf(steps, grid, grid.patternQuarters()).empty();
		phrase.automates = !phrase.enabled;
		if (phrase.enabled)
			ui.processor.edits().beginSequence(pattern);
		data.phrases.set(pattern, track, std::move(phrase));
		if (data.phrases.enabled(pattern, track))
			ui.processor.edits().endSequence();
	}
	auto view = views.find({pattern, track});
	if (view == views.end())
	{
		instrument::PhraseView fresh;
		fresh.end = data.phrases.edit(pattern, track).length;
		view = views.emplace(std::pair{pattern, track}, fresh).first;
	}
	shown.clear();
	sheet.open(pattern, track, view->second, ui::moduleColour(track));
	fillKnobs();
}

void PhraseEditor::close()
{
	remember();
	ui.processor.getPhraseRecorder().listenTo(-1);
	setVisible(false);
	if (onClose)
		onClose();
}

void PhraseEditor::followSteps()
{
	const auto &phrase = sheet.drawn();
	if (phrase.enabled)
		return;
	const auto &steps = data.steps(pattern, track);
	const auto grid = sheet.grid();
	const bool shorter = !phrase.hasCurves() && phrase.length < grid.patternQuarters(); // pages were added
	if (!shorter && PhraseEdit::tells(steps, phrase, grid))
		return;
	auto now = sheet.phrase();
	if (shorter)
		PhraseEdit::resize(now, grid.patternQuarters());
	now.notes = PhraseEdit::notesOf(steps, grid, now.length);
	data.phrases.set(pattern, track, std::move(now));
}

void PhraseEditor::playPhrase(bool on)
{
	if (on == sheet.drawn().enabled)
		return;
	if (on)
		return sheet.edit(Touched::Notes, [](Phrase &) {});
	sheet.begin();
	auto phrase = sheet.phrase();
	auto &steps = data.steps(pattern, track);
	const auto grid = sheet.grid();
	// A held note that was never touched does not become a step.
	if (!(phrase.notes == PhraseEdit::fromSteps(steps, grid, instrument::SEQ_DEFAULT_NOTES[track]).notes))
		PhraseEdit::toSteps(phrase, steps, grid);
	phrase.enabled = false;
	sheet.publish(std::move(phrase), Touched::Curves);
	sheet.end();
}

void PhraseEditor::frame(double)
{
	if (!isShowing())
		return;
	if (const int edited = data.editedPattern.load(); edited != pattern || data.phrases.get(edited, track) == nullptr)
	{
		remember();
		load(edited);
	}
	followSteps();
	sheet.refresh();
	sheet.recording = ui.processor.take().isOn();
	const auto &view = sheet.view();
	if (const double at = sheet.playhead(); sheet.followPlayhead && at >= 0.0 && !isMouseButtonDown(true) && (at < view.start || at > view.end))
		sheet.setView(at, at + view.end - view.start);
	keys.refresh();
	roll.movePlayhead();
	for (auto &lane : lanes)
		if (lane.board->isVisible())
			lane.board->movePlayhead();
	for (int t = instrument::LfoNone + 1; t < instrument::LfoRateBase; ++t)
		if (const auto now = control(t); now.label != listed[static_cast<std::size_t>(t)].label || now.heard != listed[static_cast<std::size_t>(t)].heard)
		{
			fillKnobs();
			listCurves();
			break;
		}
}

void PhraseEditor::fillKnobs()
{
	const auto &phrase = sheet.drawn();
	knobs.clear(juce::dontSendNotification);
	used = {};
	auto &menu = *knobs.getRootMenu();
	const auto &icons = IconLibrary::getInstance();
	for (int t = instrument::LfoNone + 1; t < instrument::LfoRateBase; ++t)
	{
		const auto i = static_cast<std::size_t>(t);
		listed[i] = control(t);
		used[i] = !phrase.curve(t).empty();
		if (!listed[i].heard && !used[i])
			continue; // a knob this body and this exciter do not have
		juce::PopupMenu::Item item(juce::String(listed[i].label) + (used[i] ? juce::String::fromUTF8("  \xe2\x80\xa2") : juce::String()));
		item.itemID = t;
		item.colour = juce::Colour(listed[i].heard ? ui::palette().warmWhite : ui::palette().mediumGrey);
		auto image = std::make_unique<juce::DrawablePath>();
		if (const auto *icon = icons.find(ui::targetIcon(listed[i].meaning)))
			image->setPath(icon->outline);
		image->setFill(item.colour);
		item.image = std::move(image);
		menu.addItem(item);
	}
	knobs.setSelectedId(0, juce::dontSendNotification);
}

int PhraseEditor::room() const
{
	const int boards = getHeight() - TOOLBAR - SCROLL;
	return juce::jlimit(0, MOST_CURVES, (boards - juce::jmax(ROLL_LEAST, juce::roundToInt(ROLL_SHARE * static_cast<float>(boards)))) / CURVE);
}

void PhraseEditor::showCurve(int target)
{
	if (std::find(shown.begin(), shown.end(), target) == shown.end())
		shown.insert(shown.begin(), target);
	sheet.setLane(target);
}

// The curves that are drawn, and the one that was asked for: those already in view keep their place.
void PhraseEditor::listCurves()
{
	const auto &phrase = sheet.drawn();
	const int front = sheet.view().lane;
	shown.erase(std::remove_if(shown.begin(), shown.end(), [&](int t) { return t != front && phrase.curve(t).empty(); }), shown.end());
	const auto has = [this](int t) { return std::find(shown.begin(), shown.end(), t) != shown.end(); };
	if (front != instrument::NOTE_LANE && !has(front))
		shown.insert(shown.begin(), front);
	for (int t = instrument::LfoNone + 1; t < instrument::LfoRateBase; ++t)
		if (!phrase.curve(t).empty() && !has(t))
			shown.push_back(t);
	placeCurves();
}

void PhraseEditor::placeCurves()
{
	auto area = getLocalBounds().withTrimmedTop(TOOLBAR).withTrimmedBottom(SCROLL);
	const int count = juce::jmin(room(), static_cast<int>(shown.size()));
	const int each = count > 0 ? juce::jlimit(CURVE, CURVE_MOST, (area.getHeight() - ROLL_LEAST) / (count + 2)) : 0;
	for (int i = MOST_CURVES - 1; i >= 0; --i)
	{
		auto &lane = lanes[static_cast<std::size_t>(i)];
		lane.board->setVisible(i < count);
		lane.head->setVisible(i < count);
		if (i >= count)
			continue;
		const int target = shown[static_cast<std::size_t>(i)];
		auto row = area.removeFromBottom(each);
		if (lane.board->getTarget() != target)
			lane.board->show(target);
		lane.head->show(control(target), ui::moduleInk(track), !sheet.drawn().curve(target).empty(), target == sheet.view().lane);
		lane.head->setBounds(row.removeFromLeft(LEFT));
		lane.board->setBounds(row);
		lane.board->follow();
	}
	keys.setBounds(area.removeFromLeft(LEFT));
	roll.setBounds(area);
}

void PhraseEditor::refresh()
{
	const auto &phrase = sheet.drawn();
	const double bar = sheet.grid().barQuarters();
	const auto &chosen = SNAPS[std::max(0, snap.getSelectedId() - 1)];
	sheet.snap = chosen.quarters < 0.0 ? bar : chosen.quarters;
	loop.setToggleState(phrase.loop, juce::dontSendNotification);
	source.choose(phrase.enabled ? PHRASE : STEPS, false);
	if (!length.isBeingEdited())
		length.setText(juce::String(phrase.length / bar, 3).trimCharactersAtEnd("0").trimCharactersAtEnd("."), juce::dontSendNotification);
	const auto &view = sheet.view();
	scroll.setRangeLimits(0.0, std::max(view.end, phrase.length * 1.05), juce::dontSendNotification);
	scroll.setCurrentRange(view.start, view.end - view.start, juce::dontSendNotification);
	roll.follow();
	listCurves();
	keys.repaint();
	for (int t = instrument::LfoNone + 1; t < instrument::LfoRateBase; ++t)
		if (used[static_cast<std::size_t>(t)] != !phrase.curve(t).empty())
		{
			fillKnobs();
			break;
		}
}

void PhraseEditor::setLength(const juce::String &text)
{
	const double wanted = text.replaceCharacter(',', '.').getDoubleValue() * sheet.grid().barQuarters();
	if (wanted > 0.0)
		sheet.edit(Touched::Curves, [&](Phrase &p)
		{
			PhraseEdit::resize(p, juce::jlimit(instrument::PHRASE_MIN_QUARTERS, instrument::PHRASE_MAX_QUARTERS, wanted));
			if (!p.enabled)
				p.notes = PhraseEdit::notesOf(data.steps(pattern, track), sheet.grid(), p.length);
		});
	sheet.fit();
}

float PhraseEditor::knobTravel(int target) const
{
	const auto *value = ui.state.getRawParameterValue(instrument::ParameterRegistry::modulePrefix(track) + instrument::ParameterRegistry::lfoTargetSuffix(target));
	return value != nullptr ? GestureTargets::travel(target, value->load()) : 0.0f;
}

void PhraseEditor::fillShapes(juce::PopupMenu &menu, int target, int firstId) const
{
	menu.addSectionHeader(control(target).label);
	menu.addItem(firstId + Reset, "Reset: give the knob back", !sheet.drawn().curve(target).empty());
	menu.addItem(firstId + Flat, "Flat, where the knob stands");
	menu.addSeparator();
	int id = firstId + FirstReady;
	const auto &own = GestureShapes::of(target);
	for (const auto &shape : own)
		menu.addItem(id++, shape.name);
	if (!own.empty())
		menu.addSeparator();
	for (const auto &shape : GestureShapes::common())
		menu.addItem(id++, shape.name);
}

void PhraseEditor::chooseShape(int target, juce::Component &from)
{
	sheet.setLane(target);
	juce::PopupMenu menu;
	fillShapes(menu, target, SHAPE_ID);
	menu.showMenuAsync(ui::menuOptions(from), [safe = juce::Component::SafePointer<PhraseEditor>(this), target](int result)
	{
		if (safe != nullptr && result >= SHAPE_ID)
			safe->applyShape(target, result - SHAPE_ID);
	});
}

void PhraseEditor::applyShape(int target, int index)
{
	if (index == Reset)
		return sheet.erase(PhraseEdit::lane(target));
	const auto [from, to] = sheet.stretch();
	const double bar = sheet.grid().barQuarters();
	if (index == Flat)
	{
		const float level = knobTravel(target);
		return sheet.edit(Touched::Curves, [&, from = from, to = to](Phrase &p) { PhraseEdit::write(p, target, from, to, {{from, level}, {to, level}}); });
	}
	const auto &own = GestureShapes::of(target), &common = GestureShapes::common();
	const auto i = static_cast<std::size_t>(index - FirstReady);
	const auto &shape = i < own.size() ? own[i] : common[i - own.size()];
	sheet.edit(Touched::Curves, [&, from = from, to = to](Phrase &p) { GestureShapes::write(p, target, shape, from, to, bar, 0.0f, 1.0f); });
}

juce::String PhraseEditor::describe(int target, float travel) const
{
	const juce::String label = control(target).label;
	if (GestureTargets::isSwitch(target))
		return label + (travel >= 0.5f ? " on" : " off");
	const auto *parameter = ui.state.getParameter(instrument::ParameterRegistry::modulePrefix(track) + instrument::ParameterRegistry::lfoTargetSuffix(target));
	return label + " " + (parameter != nullptr ? ui::formatCompactSliderValue(GestureTargets::value(target, travel), parameter->getLabel())
											   : juce::String(juce::roundToInt(100.0f * travel)) + " %");
}

void PhraseEditor::scrollBarMoved(juce::ScrollBar *, double start) { sheet.setView(start, start + sheet.view().end - sheet.view().start); }

void PhraseEditor::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().charcoal));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 10.0f);
}

void PhraseEditor::resized()
{
	auto bar = getLocalBounds().removeFromTop(TOOLBAR).reduced(6, 3);
	const auto left = [&](juce::Component &c, int width, int gap = GAP)
	{
		c.setBounds(bar.removeFromLeft(width));
		bar.removeFromLeft(gap);
	};
	const auto right = [&](juce::Component &c, int width)
	{
		c.setBounds(bar.removeFromRight(width));
		bar.removeFromRight(GAP);
	};
	auto names = bar.removeFromLeft(LEFT - 38).expanded(0, 2).withTrimmedLeft(6);
	name.setBounds(names.removeFromTop(names.getHeight() / 2));
	instrument.setBounds(names);
	bar.removeFromLeft(GAP);
	left(kind, 128);
	left(source, 142, 3 * GAP);
	left(knobs, 150, 3 * GAP);
	left(pencil, BUTTON);
	left(snap, 86, 3 * GAP);
	left(loop, BUTTON);
	left(lengthLabel, 40, 0);
	left(length, 48, 3 * GAP);
	left(ghosts, BUTTON);
	left(followHead, BUTTON);
	left(fit, BUTTON);
	right(close_, 64);
	right(whole, BUTTON);
	whole.setToggleState(ui.view.phraseWhole.load(), juce::dontSendNotification);
	readout.setBounds(bar);
	scroll.setBounds(getLocalBounds().removeFromBottom(SCROLL).withTrimmedLeft(LEFT));
	rolls.setBounds(getLocalBounds().withTrimmedTop(TOOLBAR));
	placeCurves();
}
