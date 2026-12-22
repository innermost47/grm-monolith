// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PhraseEditor.h"
#include "../core/GestureShapes.h"
#include "../core/GestureTargets.h"
#include "../core/PhraseEdit.h"
#include "../models/ChoiceIconSet.hpp"
#include "../style/IconLibrary.h"

using instrument::GestureShapes;
using instrument::GestureTargets;
using instrument::Phrase;
using instrument::PhraseEdit;

namespace
{
	constexpr int TOOLBAR_HEIGHT = 26, SCROLL_HEIGHT = 9, BUTTON = 24, GAP = 4;
	constexpr int NOTES_ID = 1; // the lanes' menu ids are their LfoTarget, plus one
	constexpr int SHAPE_ID = 1000;

	struct Snap
	{
		const char *name;
		double quarters; // 0: free, negative: a bar
	};
	constexpr Snap SNAPS[] = {{"Free", 0.0}, {"Bar", -1.0}, {"1/2", 2.0}, {"1/4", 1.0}, {"1/4 T", 2.0 / 3.0}, {"1/8", 0.5}, {"1/8 T", 1.0 / 3.0}, {"1/16", 0.25}, {"1/16 T", 1.0 / 6.0}, {"1/32", 0.125}};
	constexpr int DEFAULT_SNAP = 7;
}

PhraseEditor::PhraseEditor(instrument::SequencerData &sequencer, instrument::EditHistory &history, instrument::PhraseRecorder &recorder, ControlOf controls)
	: data(sequencer), edits(history), tape(recorder), controlOf(std::move(controls)), canvas(sequencer, history),
	  vblankAttachment(this, [this](double) { follow(); })
{
	setName("Phrase editor");
	name.setFont(juce::FontOptions(12.0f, juce::Font::bold));
	readout.setFont(juce::FontOptions(10.5f));
	readout.setJustificationType(juce::Justification::centredRight);
	readout.setColour(juce::Label::textColourId, juce::Colour(palette.mediumGrey));
	readout.setMinimumHorizontalScale(0.8f);
	lengthLabel.setText("Bars", juce::dontSendNotification);
	lengthLabel.setFont(juce::FontOptions(10.5f));
	lengthLabel.setColour(juce::Label::textColourId, juce::Colour(palette.mediumGrey));
	length.setName("Phrase length");
	length.setEditable(true);
	length.setFont(juce::FontOptions(11.0f, juce::Font::bold));
	length.setJustificationType(juce::Justification::centred);
	length.setColour(juce::Label::backgroundColourId, juce::Colour(palette.charcoalDark));
	length.setTooltip("Length of the phrase in bars, as long as wanted. Click to type.");
	length.onTextChange = [this] { setLength(length.getText()); };

	lane.setName("Phrase lane");
	lane.setTooltip("What is drawn: the notes, or one of the module's knobs. A dot marks the curves in use.");
	lane.onChange = [this]
	{
		if (lane.getSelectedId() >= NOTES_ID)
			canvas.setLane(lane.getSelectedId() - NOTES_ID);
	};
	snap.setName("Phrase snap");
	snap.setTooltip("Magnetic grid. Hold Ctrl to ignore it for one gesture.");
	for (int i = 0; i < static_cast<int>(std::size(SNAPS)); ++i)
		snap.addItem(SNAPS[i].name, i + 1);
	snap.onChange = [this] { refresh(); };
	snap.setSelectedId(DEFAULT_SNAP + 1, juce::dontSendNotification);

	steps.setTooltip("Give the track back to its steps. The phrase is kept.");
	steps.onClick = [this]
	{
		edits.beginSequence();
		auto phrase = canvas.phrase();
		phrase.enabled = false;
		data.phrases.set(pattern, track, std::move(phrase));
		edits.endSequence();
		close();
	};
	shapes.setTooltip("Write a ready-made gesture in the selection, or in the whole phrase");
	shapes.onClick = [this] { chooseShape(); };
	close_.setTooltip("Back to the four tracks. Click the preview to come back here.");
	close_.onClick = [this] { close(); };
	record.setName("Phrase record");
	record.setColour(juce::TextButton::buttonOnColourId, juce::Colour(palette.terracottaDark));
	record.onClick = [this] { record.getToggleState() ? startTake() : finishTake(); };
	pencil.onClick = [this] { canvas.pencil = pencil.getToggleState(); };
	loop.onClick = [this]
	{
		canvas.edit([this](Phrase &p) { p.loop = loop.getToggleState(); });
	};
	ghosts.setToggleState(true, juce::dontSendNotification);
	ghosts.onClick = [this]
	{
		canvas.ghosts = ghosts.getToggleState();
		canvas.repaint();
	};
	followHead.setToggleState(true, juce::dontSendNotification);
	followHead.onClick = [this] { canvas.followPlayhead = followHead.getToggleState(); };
	fit.onClick = [this] { canvas.fit(); };
	tall.onClick = [this]
	{
		if (onResize)
			onResize(tall.getToggleState());
	};
	scroll.setAutoHide(false);
	scroll.setColour(juce::ScrollBar::thumbColourId, juce::Colour(palette.darkGrey));
	scroll.addListener(this);

	canvas.onChange = [this] { refresh(); };
	canvas.onReadout = [this](const juce::String &text) { readout.setText(text, juce::dontSendNotification); };
	canvas.describe = [this](int target, float travel) { return describe(target, travel); };

	const std::initializer_list<juce::Component *> children = {&name, &steps, &lane, &shapes, &record, &pencil, &snap, &loop, &lengthLabel, &length, &ghosts,
		&followHead, &fit, &readout, &tall, &close_, &canvas, &scroll};
	for (auto *child : children)
		addAndMakeVisible(child);
	setVisible(false);
}

int PhraseEditor::laneOf(int whichPattern, int whichTrack) const
{
	if (whichPattern == pattern && whichTrack == track && isVisible())
		return canvas.view().lane;
	const auto found = views.find({whichPattern, whichTrack});
	return found != views.end() ? found->second.lane : static_cast<int>(instrument::NOTE_LANE);
}

void PhraseEditor::open(int newTrack, juce::Colour newColour)
{
	finishTake();
	remember();
	track = newTrack;
	colour = newColour;
	const int edited = data.editedPattern.load();
	if (const auto existing = data.phrases.get(edited, track); existing == nullptr || !existing->enabled)
	{
		edits.beginSequence();
		auto phrase = existing != nullptr ? *existing : PhraseEdit::fromSteps(data.steps(edited, track), data.grid(), instrument::SEQ_DEFAULT_NOTES[track]);
		phrase.enabled = true;
		data.phrases.set(edited, track, std::move(phrase));
		edits.endSequence();
	}
	name.setText(juce::String(instrument::MODULE_NAMES[track]).toUpperCase(), juce::dontSendNotification);
	name.setColour(juce::Label::textColourId, colour);
	setVisible(true);
	load(edited);
}

void PhraseEditor::remember()
{
	if (pattern >= 0 && isVisible())
		views[{pattern, track}] = canvas.view();
}

void PhraseEditor::load(int newPattern)
{
	pattern = newPattern;
	auto view = views.find({pattern, track});
	if (view == views.end())
	{
		instrument::PhraseView fresh;
		fresh.end = data.phrases.edit(pattern, track).length;
		view = views.emplace(std::pair{pattern, track}, fresh).first;
	}
	canvas.show(pattern, track, view->second, colour);
	fillLanes();
	refresh();
}

void PhraseEditor::startTake()
{
	finishTake();
	take = {};
	beforeTake = data.phrases.get(pattern, track);
	taking = true;
	rolling = false;
	canvas.recording = true;
	record.setToggleState(true, juce::dontSendNotification);
	tape.arm(track);
}

// The whole take is one step of the history, however many times the loop turned.
void PhraseEditor::finishTake()
{
	record.setToggleState(false, juce::dontSendNotification);
	if (!taking)
		return;
	auto phrase = data.phrases.edit(pattern, track);
	take.drain(tape, phrase);
	take.finish(phrase);
	tape.arm(-1);
	taking = canvas.recording = false;
	if (beforeTake != nullptr && !(phrase == *beforeTake) && pattern == data.editedPattern.load())
	{
		data.phrases.restore(pattern, track, beforeTake);
		edits.beginSequence();
		data.phrases.set(pattern, track, std::move(phrase));
		edits.endSequence();
	}
	canvas.repaint();
}

void PhraseEditor::close()
{
	finishTake();
	remember();
	if (tall.getToggleState())
		tall.setToggleState(false, juce::sendNotificationSync);
	if (onResize)
		onResize(false);
	setVisible(false);
	if (onClose)
		onClose();
}

// The edited pattern, an undo or a loaded session can change under the editor.
void PhraseEditor::follow()
{
	if (!isShowing())
		return;
	const int edited = data.editedPattern.load();
	if (!data.phrases.enabled(edited, track))
	{
		close();
		return;
	}
	if (taking)
	{
		if (auto phrase = data.phrases.edit(pattern, track); take.drain(tape, phrase))
			data.phrases.set(pattern, track, std::move(phrase));
		const bool playing = data.phrasePattern.load() == pattern;
		if ((rolling && !playing) || edited != pattern)
			finishTake();
		rolling = playing;
	}
	if (edited != pattern)
	{
		remember();
		load(edited);
	}
	for (int t = instrument::LfoNone + 1; t < instrument::LfoRateBase; ++t)
		if (const auto view = controlOf(track, t); view.label != listed[static_cast<size_t>(t)].label || view.heard != listed[static_cast<size_t>(t)].heard)
		{
			fillLanes();
			break;
		}
}

juce::String PhraseEditor::laneName(int target) const
{
	return target == instrument::NOTE_LANE ? juce::String("Notes") : juce::String(listed[static_cast<size_t>(target)].label);
}

void PhraseEditor::fillLanes()
{
	const auto phrase = canvas.phrase();
	lane.clear(juce::dontSendNotification);
	lane.addItem("Notes", NOTES_ID);
	used = {};
	auto &menu = *lane.getRootMenu();
	const auto &icons = IconLibrary::getInstance();
	for (int t = instrument::LfoNone + 1; t < instrument::LfoRateBase; ++t)
	{
		const auto i = static_cast<size_t>(t);
		listed[i] = controlOf(track, t);
		used[i] = !phrase.curve(t).empty();
		if (!listed[i].heard && !used[i])
			continue; // a knob this body and this exciter do not have
		juce::PopupMenu::Item item(laneName(t) + (used[i] ? juce::String::fromUTF8("  \xe2\x80\xa2") : juce::String()));
		item.itemID = t + NOTES_ID;
		item.colour = juce::Colour(listed[i].heard ? palette.warmWhite : palette.mediumGrey);
		auto image = std::make_unique<juce::DrawablePath>();
		if (const auto *icon = icons.find(ui::targetIcon(listed[i].meaning)))
			image->setPath(icon->outline);
		image->setFill(item.colour);
		item.image = std::move(image);
		menu.addItem(item);
	}
	lane.setSelectedId(canvas.view().lane + NOTES_ID, juce::dontSendNotification);
	if (lane.getSelectedId() == 0)
	{
		canvas.setLane(instrument::NOTE_LANE);
		lane.setSelectedId(NOTES_ID, juce::dontSendNotification);
	}
}

void PhraseEditor::refresh()
{
	const auto phrase = canvas.phrase();
	const double bar = data.grid().barQuarters();
	const auto &chosen = SNAPS[std::max(0, snap.getSelectedId() - 1)];
	if (const double quarters = chosen.quarters < 0.0 ? bar : chosen.quarters; canvas.snap != quarters)
	{
		canvas.snap = quarters;
		canvas.repaint();
	}
	loop.setToggleState(phrase.loop, juce::dontSendNotification);
	if (!length.isBeingEdited())
		length.setText(juce::String(phrase.length / bar, 3).trimCharactersAtEnd("0").trimCharactersAtEnd("."), juce::dontSendNotification);
	const auto &view = canvas.view();
	scroll.setRangeLimits(0.0, std::max(view.end, phrase.length * 1.05), juce::dontSendNotification);
	scroll.setCurrentRange(view.start, view.end - view.start, juce::dontSendNotification);
	shapes.setEnabled(view.lane != instrument::NOTE_LANE);
	for (int t = instrument::LfoNone + 1; t < instrument::LfoRateBase; ++t)
		if (used[static_cast<size_t>(t)] != !phrase.curve(t).empty())
		{
			fillLanes();
			break;
		}
}

void PhraseEditor::setLength(const juce::String &text)
{
	const double bar = data.grid().barQuarters();
	const double wanted = text.replaceCharacter(',', '.').getDoubleValue() * bar;
	if (wanted > 0.0)
		canvas.edit([&](Phrase &p) { PhraseEdit::resize(p, juce::jlimit(instrument::PHRASE_MIN_QUARTERS, instrument::PHRASE_MAX_QUARTERS, wanted)); });
	canvas.fit();
}

void PhraseEditor::fillShapes(juce::PopupMenu &menu)
{
	const int target = canvas.view().lane;
	int id = SHAPE_ID;
	menu.addSectionHeader(laneName(target));
	const auto &own = GestureShapes::of(target);
	const auto &common = GestureShapes::common();
	for (const auto &shape : own)
		menu.addItem(id++, shape.name);
	if (!own.empty())
		menu.addSeparator();
	for (const auto &shape : common)
		menu.addItem(id++, shape.name);
}

void PhraseEditor::chooseShape()
{
	juce::PopupMenu menu;
	fillShapes(menu);
	menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(shapes),
					   [safe = juce::Component::SafePointer<PhraseEditor>(this)](int result)
					   {
						   if (safe != nullptr && result >= SHAPE_ID)
							   safe->applyShape(result - SHAPE_ID);
					   });
}

void PhraseEditor::applyShape(int index)
{
	const int target = canvas.view().lane;
	const auto &own = GestureShapes::of(target), &common = GestureShapes::common();
	const auto i = static_cast<size_t>(index);
	const auto &shape = i < own.size() ? own[i] : common[i - own.size()];
	const auto [from, to] = canvas.stretch();
	const double bar = data.grid().barQuarters();
	canvas.edit([&, from = from, to = to](Phrase &p) { GestureShapes::write(p, target, shape, from, to, bar, 0.0f, 1.0f); });
}

juce::String PhraseEditor::describe(int target, float travel) const
{
	if (GestureTargets::isSwitch(target))
		return laneName(target) + (travel >= 0.5f ? " on" : " off");
	return laneName(target) + " " + juce::String(juce::roundToInt(100.0f * travel)) + " %";
}

void PhraseEditor::scrollBarMoved(juce::ScrollBar *, double start)
{
	const auto &view = canvas.view();
	canvas.setView(start, start + view.end - view.start);
}

void PhraseEditor::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(palette.charcoal));
	g.fillRect(getLocalBounds());
	g.setColour(colour.withAlpha(0.6f));
	g.fillRect(getLocalBounds().removeFromTop(TOOLBAR_HEIGHT).removeFromLeft(3).reduced(0, 3));
}

void PhraseEditor::resized()
{
	auto area = getLocalBounds();
	auto bar = area.removeFromTop(TOOLBAR_HEIGHT).reduced(0, 2);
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
	bar.removeFromLeft(6);
	left(name, 64);
	left(steps, 48);
	left(lane, 170, 3 * GAP);
	left(shapes, 60);
	left(pencil, BUTTON);
	left(record, BUTTON, 3 * GAP);
	left(snap, 74, 3 * GAP);
	left(loop, BUTTON);
	left(lengthLabel, 34, 0);
	left(length, 48, 3 * GAP);
	left(ghosts, BUTTON);
	left(followHead, BUTTON);
	left(fit, BUTTON);
	right(close_, 52);
	right(tall, BUTTON);
	readout.setBounds(bar);
	scroll.setBounds(area.removeFromBottom(SCROLL_HEIGHT));
	canvas.setBounds(area);
}
