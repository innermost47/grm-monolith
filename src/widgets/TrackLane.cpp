// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "TrackLane.h"
#include "MenuPill.h"
#include <cmath>
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../core/PhraseEdit.h"
#include "../core/StepCurves.h"
#include "../core/Tuning.h"
#include "../style/MenuPlace.h"
#include "../style/Theme.hpp"
#include "../style/BrushStroke.h"
#include "../style/TextWidth.h"
#include "PhrasePainter.h"
#include "StepEditor.h"

namespace
{
	constexpr float HEAD = 158.0f, NOTE_HEIGHT = 20.0f, SLIDE_HEIGHT = 15.0f, PAD = 8.0f;
	constexpr int LEFT = 12, EDGE = 6, THREE_ROWS = 70; // px: the name, the instrument and the buttons, one under the other from that height
	constexpr float SMALLEST = 4.0f, LARGEST = 14.0f; // radius of a stroke, from the softest to the strongest
	constexpr float VELOCITY_TRAVEL = 90.0f;		  // px of a sideways drag, from silent to full
	constexpr int DRAG_THRESHOLD = 3;
	constexpr float REACH = 2.0f; // px around a stroke, still on it
	enum StepItem { StrikeFollows = 1, HardnessFollows, Hold, Slide, Open, Remove };
	enum TrackItem { RandomSteps = 1, Clear, Up, Down, OctaveUp, OctaveDown, Rename };

	juce::Font nameFont() { return juce::FontOptions(17.0f, juce::Font::bold); }

	juce::String prefixOf(int module) { return juce::String(instrument::ParameterRegistry::modulePrefix(module)); }
}

TrackLane::TrackLane(UiContext &context, int m)
	: ui(context), module(m), colour(ui::moduleColour(m)), data(context.processor.getSequencerData()), watcher(context.state, prefixOf(m), [this] { repaint(); }),
	  position(context.state.getRawParameterValue(prefixOf(m) + "pos")), instrument(context, m),
	  launch(ui::IconId::play, "Play / stop at the next bar. Click again to cancel a pending change.", IconButton::Behaviour::momentary, ui::IconId::stop),
	  solo(ui::IconId::headphones, "Solo", IconButton::Behaviour::momentary), mute(ui::IconId::speakerSlash, "Mute", IconButton::Behaviour::momentary),
	  phrase(ui::IconId::phrase, "Phrase: held notes and gesture curves of any length, instead of the steps", IconButton::Behaviour::momentary),
	  more(ui::IconId::settings, "Random steps, clear, transpose", IconButton::Behaviour::momentary)
{
	setName(prefixOf(module) + "track");
	const auto add = [this](IconButton &button, const char *name, juce::Colour lit, std::function<void()> click)
	{
		button.setName(prefixOf(module) + name);
		button.setColour(juce::TextButton::buttonOnColourId, lit);
		button.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
		button.onClick = std::move(click);
		addAndMakeVisible(button);
	};
	auto &track = data.tracks[static_cast<size_t>(module)];
	add(launch, "launch", colour, [this, &track]
	{
		const bool wanted = !track.requested.load();
		track.requested.store(wanted);
		if (!(ui.processor.isHostDriven() ? data.hostPlaying.load() : data.isPlaying.load()))
			track.running.store(wanted);
		refreshButtons();
	});
	add(solo, "solo", juce::Colour(ui::palette().gold), [this, &track] { edit([&track] { track.solo.store(!track.solo.load()); }); });
	add(mute, "mute", juce::Colour(ui::palette().warmWhite), [this, &track] { edit([&track] { track.mute.store(!track.mute.load()); }); });
	add(phrase, "phrase", colour, [this] { if (onPhrase) onPhrase(); });
	add(more, "track_menu", colour, [this] { showTrackMenu(); });
	addAndMakeVisible(instrument);
	ui.frames.add(this);
	refreshButtons();
}

TrackLane::~TrackLane() { ui.frames.remove(this); }

template <class Change>
void TrackLane::edit(Change change)
{
	ui.processor.edits().beginSequence();
	change();
	ui.processor.edits().endSequence();
	refreshButtons();
	repaint();
}

instrument::ControlView TrackLane::control(int target) const { return watcher.view(instrument::StepCurves::suffix(target)); }
bool TrackLane::playsPhrase() const { return data.phrases.enabled(data.editedPattern.load(), module); }
double TrackLane::phrasePosition() const
{
	return data.phrasePattern.load() == data.editedPattern.load() ? data.phrasePositions[static_cast<size_t>(module)].load() : -1.0;
}

int TrackLane::playhead() const
{
	const auto *mode = ui.state.getRawParameterValue(instrument::SEQ_MIDI_MODE_ID);
	const bool rolling = data.hostPlaying.load() || data.isPlaying.load() || juce::roundToInt(mode->load()) == instrument::SEQ_MIDI_MODE_PATTERNS;
	// Not on a pattern that is edited while another one plays.
	return rolling && data.playingPattern.load() == data.editedPattern.load() ? data.currentStep.load() : -1;
}

void TrackLane::showSteps(int from, int to)
{
	first = from;
	last = to;
	repaint();
}

void TrackLane::refreshButtons()
{
	const auto &track = data.tracks[static_cast<size_t>(module)];
	launch.setToggleState(track.requested.load(), juce::dontSendNotification);
	solo.setToggleState(track.solo.load(), juce::dontSendNotification);
	mute.setToggleState(track.mute.load(), juce::dontSendNotification);
	phrase.setToggleState(playsPhrase(), juce::dontSendNotification);
}

void TrackLane::frame(double)
{
	if (!isShowing())
		return;
	const auto &track = data.tracks[static_cast<size_t>(module)];
	const unsigned now = (track.running.load() ? 1u : 0u) | (track.requested.load() ? 2u : 0u) | (track.solo.load() ? 4u : 0u) | (track.mute.load() ? 8u : 0u) |
		(playsPhrase() ? 16u : 0u) | (data.isAudible(module) ? 32u : 0u);
	const int pattern = data.editedPattern.load();
	const auto shown = data.phrases.get(pattern, module);
	if (now != drawnState || pattern != drawnPattern || shown != drawnPhrase || std::abs(position->load() - drawnPosition) > 1e-4f)
	{
		drawnState = now;
		drawnPattern = pattern;
		drawnPhrase = shown;
		drawnPosition = position->load();
		refreshButtons();
		repaint();
	}
	const int step = playhead();
	if (step != drawnStep)
	{
		if (!playsPhrase())
			for (const int one : {drawnStep, step})
				if (one >= first && one < last)
					repaint(column(one).expanded(2.0f).getSmallestIntegerContainer());
		drawnStep = step;
	}
	const double at = playsPhrase() ? phrasePosition() : -1.0;
	if (at != drawnPhraseAt && shown != nullptr)
		for (const double one : {drawnPhraseAt, at})
			if (one >= 0.0)
				repaint(PhrasePainter::previewPlayhead(stepsArea(), *shown, one));
	drawnPhraseAt = at;
}

juce::Rectangle<float> TrackLane::stepsArea() const { return getLocalBounds().toFloat().withTrimmedLeft(HEAD).reduced(PAD, 4.0f); }

juce::Rectangle<float> TrackLane::column(int step) const
{
	const auto area = stepsArea();
	const float width = area.getWidth() / static_cast<float>(last - first);
	return area.withX(area.getX() + static_cast<float>(step - first) * width).withWidth(width).reduced(1.5f, 0.0f);
}

juce::Rectangle<float> TrackLane::noteBounds(int step) const { return column(step).removeFromTop(NOTE_HEIGHT); }
juce::Rectangle<float> TrackLane::slideBounds(int step) const
{
	auto box = column(step).reduced(0.0f, 2.0f);
	return box.removeFromBottom(SLIDE_HEIGHT).withSizeKeepingCentre(juce::jmin(SLIDE_HEIGHT, box.getWidth()), SLIDE_HEIGHT);
}

juce::Rectangle<float> TrackLane::field(int step) const { return column(step).withTrimmedTop(NOTE_HEIGHT).withTrimmedBottom(SLIDE_HEIGHT).reduced(0.0f, juce::jmin(LARGEST, getHeight() * 0.11f)); }

int TrackLane::stepAt(float x) const
{
	const auto area = stepsArea();
	if (x < area.getX() || x >= area.getRight())
		return -1;
	return first + juce::jmin(last - first - 1, static_cast<int>((x - area.getX()) * static_cast<float>(last - first) / area.getWidth()));
}

float TrackLane::strikeOf(const instrument::StepState &step) const
{
	const float own = step.strikeZone.load();
	constexpr auto low = static_cast<float>(instrument::PARAM_POSITION_MIN), high = static_cast<float>(instrument::PARAM_POSITION_MAX);
	return juce::jlimit(0.0f, 1.0f, own >= 0.0f ? own : (position->load() - low) / (high - low));
}

juce::Point<float> TrackLane::strokeAt(int step) const
{
	const auto area = field(step);
	return {area.getCentreX(), area.getBottom() - area.getHeight() * strikeOf(data.steps(module)[static_cast<size_t>(step)])};
}

float TrackLane::radiusOf(const instrument::StepState &step) const
{
	const auto box = column(first);
	return SMALLEST + (juce::jmin(LARGEST, box.getWidth() * 0.46f, box.getHeight() * 0.2f) - SMALLEST) * step.velocity.load();
}

void TrackLane::strikeAt(instrument::StepState &step, int index, float y) const
{
	const auto area = field(index);
	step.strikeZone.store(juce::jlimit(0.0f, 1.0f, (area.getBottom() - y) / juce::jmax(1.0f, area.getHeight())));
}

void TrackLane::paintStep(juce::Graphics &g, int index, bool sounding, bool heard) const
{
	const auto &step = data.steps(module)[static_cast<size_t>(index)];
	const bool on = step.gate.load();
	const auto box = column(index);
	const auto &p = ui::palette();
	g.setColour(sounding ? juce::Colour(p.darkGrey) : juce::Colour(data.grid().groupOf(index) % 2 == 0 ? p.charcoalLight : p.charcoal).withAlpha(0.75f));
	g.fillRoundedRectangle(box, 8.0f);
	g.setColour(juce::Colour(on ? p.warmWhite : p.coolGrey));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawFittedText(juce::String(instrument::Tuning::noteName(step.note.load())), noteBounds(index).toNearestInt(), juce::Justification::centred, 1, 0.6f);
	const auto centre = strokeAt(index);
	if (!on)
	{
		g.setColour(juce::Colour(p.coolGrey).withAlpha(0.7f));
		g.fillEllipse(juce::Rectangle<float>(4.0f, 4.0f).withCentre({centre.x, field(index).getCentreY()}));
		return;
	}
	const auto ink = heard ? colour : juce::Colour(p.darkGrey);
	const float velocity = step.velocity.load();
	const float hardness = step.hardness.load() >= 0.0f ? step.hardness.load() : static_cast<float>(std::pow(velocity, instrument::MIDI_VELOCITY_HARDNESS_CURVE));
	const float radius = radiusOf(step);
	const auto letter = slideBounds(index);
	const bool flows = step.slide.load();
	g.setColour(flows ? ink : juce::Colour(p.obsidian).withAlpha(0.55f));
	g.fillRoundedRectangle(letter, 4.0f);
	g.setColour(juce::Colour(flows ? p.obsidian : p.mediumGrey));
	g.setFont(juce::FontOptions(ui::Typography{}.small, juce::Font::bold));
	g.drawText("S", letter, juce::Justification::centred);
	if (step.slide.load() || step.hold.load())
	{
		// It flows into the next step, or stays until something else is played.
		const auto end = flows && index + 1 < last ? strokeAt(index + 1) : juce::Point<float>(box.getRight() + 2.0f, centre.y);
		juce::Path tail;
		tail.startNewSubPath(centre);
		tail.quadraticTo({(centre.x + end.x) * 0.5f, centre.y}, end);
		g.setColour(ink.withAlpha(0.8f));
		g.fillPath(BrushStroke::along(tail, flows ? 5.0f : radius * 1.3f));
	}
	const auto drop = BrushStroke::drop(centre, radius, index);
	g.setColour(ink.interpolatedWith(juce::Colour(p.obsidian), 0.75f * (1.0f - juce::jlimit(0.0f, 1.0f, hardness))));
	g.fillPath(drop);
	g.setColour(ink.brighter(0.2f));
	g.strokePath(drop, juce::PathStrokeType(1.4f));
}

void TrackLane::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto &track = data.tracks[static_cast<size_t>(module)];
	const bool running = track.running.load(), heard = running && data.isAudible(module);
	g.setColour(juce::Colour(p.charcoalDark));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 14.0f);
	g.setColour(ui::moduleInk(module).withMultipliedAlpha(heard ? 1.0f : 0.5f));
	g.setFont(nameFont());
	g.drawText(instrument::MODULE_NAMES[module], title, juce::Justification::centredLeft);
	if (tellsState)
	{
		const bool waiting = track.requested.load() != running;
		const auto state = waiting ? "Next bar" : !running ? "Stopped" : track.mute.load() ? "Muted" : playsPhrase() ? "Phrase" : data.phrases.moves(data.editedPattern.load(), module) && drawnPhrase != nullptr && drawnPhrase->hasCurves() ? "Steps and curves" : "Steps";
		g.setColour(juce::Colour(p.mediumGrey));
		g.setFont(juce::FontOptions(ui::Typography{}.regular));
		g.drawText(state, title.withTrimmedLeft(ui::textWidth(nameFont(), instrument::MODULE_NAMES[module]) + 8), juce::Justification::centredLeft);
	}

	if (playsPhrase())
	{
		if (const auto shown = data.phrases.get(data.editedPattern.load(), module))
			PhrasePainter::preview(g, stepsArea(), *shown, data.grid(), laneShown ? laneShown() : instrument::LfoNone, heard ? colour : juce::Colour(p.darkGrey), phrasePosition());
		return;
	}
	const int sounding = playhead();
	for (int i = first; i < last; ++i)
		if (g.clipRegionIntersects(column(i).expanded(4.0f).getSmallestIntegerContainer()))
			paintStep(g, i, i == sounding, heard);
}

void TrackLane::resized()
{
	const int side = juce::jlimit(22, 28, getHeight() / 3);
	tellsState = getHeight() >= THREE_ROWS;
	const int line = tellsState ? juce::jlimit(19, 23, (getHeight() - side) / 2 - EDGE) : 24, lines = tellsState ? 2 * line : line;
	auto head = getLocalBounds().withWidth(static_cast<int>(HEAD)).withTrimmedTop(juce::jlimit(0, EDGE, (getHeight() - lines - side) / 2));
	auto names = head.removeFromTop(lines).withTrimmedLeft(LEFT);
	title = names.removeFromTop(line);
	instrument.setBounds(tellsState ? names : title.withTrimmedLeft(ui::textWidth(nameFont(), instrument::MODULE_NAMES[module]) + 8));
	auto row = head.withTrimmedLeft(8).withTrimmedTop(tellsState ? 3 : 0).withHeight(side);
	for (auto *button : {&launch, &solo, &mute, &phrase, &more})
	{
		button->setBounds(row.removeFromLeft(side));
		row.removeFromLeft(2);
	}
}

void TrackLane::mouseMove(const juce::MouseEvent &e)
{
	const int step = stepAt(e.position.x);
	if (step < 0)
		setTooltip({});
	else if (playsPhrase())
		setTooltip("Click to open the phrase");
	else if (noteBounds(step).contains(e.position))
		setTooltip("Click for the note and the curves of the steps. The wheel moves the note.");
	else if (isLit(step) && slideBounds(step).contains(e.position))
		setTooltip("Slide to the next step, with no new attack");
	else
		setTooltip("Click: the note is there. Double-click: remove it. Shift-click: hold. Up or down: " + juce::String(watcher.view("pos").label).toLowerCase() +
			". Drag sideways: velocity. Wheel: " + juce::String(watcher.view("hardness").label).toLowerCase() + ". Right-click for more.");
}

void TrackLane::mouseDown(const juce::MouseEvent &e)
{
	const int step = stepAt(e.position.x);
	held = -1;
	if (step < 0)
		return;
	if (playsPhrase())
	{
		if (onPhrase)
			onPhrase();
		return;
	}
	if (e.mods.isPopupMenu())
	{
		showStepMenu(step);
		return;
	}
	if (noteBounds(step).contains(e.position))
	{
		openStep(step);
		return;
	}
	auto &state = data.steps(module)[static_cast<size_t>(step)];
	const bool lit = state.gate.load(), again = e.getNumberOfClicks() > 1;
	if (lit && slideBounds(step).contains(e.position))
	{
		edit([&state] { instrument::SequencerData::setSlide(state, !state.slide.load()); });
		return;
	}
	if (lit && again)
	{
		if (!placed) // or a double click on an empty place would write nothing
			edit([&state] { instrument::SequencerData::silence(state); });
		return;
	}
	ui.processor.edits().beginSequence();
	held = step;
	moved = false;
	placed = !lit;
	// The stroke comes under the hand, unless the hand is already on it.
	if (!lit || (!e.mods.isShiftDown() && strokeAt(step).getDistanceFrom(e.position) > radiusOf(state) + REACH))
		strikeAt(state, step, e.position.y);
	state.gate.store(true);
	heldStrike = strikeOf(state);
	heldVelocity = state.velocity.load();
	repaint();
}

void TrackLane::mouseDrag(const juce::MouseEvent &e)
{
	if (held < 0)
		return;
	const auto way = e.getOffsetFromDragStart().toFloat();
	if (!moved && way.getDistanceFromOrigin() < DRAG_THRESHOLD)
		return;
	moved = true;
	auto &state = data.steps(module)[static_cast<size_t>(held)];
	// The hand goes one way or the other: the longer one is what it means.
	if (std::abs(way.y) >= std::abs(way.x))
	{
		state.strikeZone.store(juce::jlimit(0.0f, 1.0f, heldStrike - way.y / juce::jmax(20.0f, field(held).getHeight())));
		instrument::SequencerData::setVelocity(state, heldVelocity);
	}
	else
	{
		instrument::SequencerData::setVelocity(state, juce::jlimit(0.0f, 1.0f, heldVelocity + way.x / VELOCITY_TRAVEL));
	}
	repaint();
}

void TrackLane::mouseUp(const juce::MouseEvent &e)
{
	if (held < 0)
		return;
	auto &state = data.steps(module)[static_cast<size_t>(held)];
	if (!moved && e.mods.isShiftDown())
	{
		state.slide.store(false);
		state.hold.store(!state.hold.load());
	}
	held = -1;
	ui.processor.edits().endSequence();
	repaint();
}

void TrackLane::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel)
{
	const int step = stepAt(e.position.x);
	if (step < 0 || playsPhrase() || wheel.isInertial) // fingers that have left change nothing more
		return;
	if (std::exchange(turned, step) != step)
		turns = {};
	const int way = turns.steps(wheel);
	if (way == 0)
		return;
	auto &state = data.steps(module)[static_cast<size_t>(step)];
	edit([&]
	{
		if (noteBounds(step).contains(e.position))
			state.note.store(juce::jlimit(instrument::SEQ_NOTE_MIN, instrument::SEQ_NOTE_MAX, state.note.load() + way));
		else if (state.gate.load())
		{
			const float now = state.hardness.load() >= 0.0f ? state.hardness.load() : static_cast<float>(std::pow(state.velocity.load(), instrument::MIDI_VELOCITY_HARDNESS_CURVE));
			state.hardness.store(juce::jlimit(0.0f, 1.0f, now + 0.05f * static_cast<float>(way)));
		}
	});
}

void TrackLane::openStep(int index)
{
	auto &step = data.steps(module)[static_cast<size_t>(index)];
	juce::Component::SafePointer<TrackLane> self(this);
	const auto target = noteBounds(index);
	auto notes = std::make_unique<NoteGridPicker>(target.getWidth(), step.note.load(), colour, [self, &step](int note)
	{
		if (self != nullptr)
			self->edit([&] { step.note.store(note); step.gate.store(true); });
	});
	auto curves = std::make_unique<StepCurveLanes>(data, ui.processor.edits(), [self](int, int control) { return self != nullptr ? self->control(control) : instrument::ControlView{}; },
		module, index, juce::Range<int>(first, last), colour);
	StepEditor::show(*this, target.toNearestInt(), std::make_unique<StepEditor>(std::move(notes), std::move(curves)));
}

void TrackLane::showStepMenu(int index)
{
	auto &step = data.steps(module)[static_cast<size_t>(index)];
	juce::PopupMenu menu;
	menu.addSectionHeader("Step " + juce::String(index + 1));
	menu.addItem(Open, "Note and curves...");
	menu.addItem(Remove, "Remove the note", step.gate.load());
	menu.addItem(Slide, "Slide to the next step", true, step.gate.load() && step.slide.load());
	menu.addItem(Hold, "Hold until the next attack or stop", true, step.gate.load() && step.hold.load());
	menu.addSeparator();
	menu.addItem(StrikeFollows, juce::String(watcher.view("pos").label) + " follows the module", true, step.strikeZone.load() < 0.0f);
	menu.addItem(HardnessFollows, juce::String(watcher.view("hardness").label) + " follows the velocity", true, step.hardness.load() < 0.0f);
	menu.showMenuAsync(ui::menuOptions(*this).withTargetScreenArea(localAreaToGlobal(column(index).toNearestInt())), [self = juce::Component::SafePointer<TrackLane>(this), index, &step](int result)
	{
		if (self == nullptr || result == 0)
			return;
		if (result == Open)
			return self->openStep(index);
		self->edit([&]
		{
			if (result == StrikeFollows)
				step.strikeZone.store(instrument::SEQ_ARTICULATION_INHERIT);
			else if (result == HardnessFollows)
				step.hardness.store(instrument::SEQ_ARTICULATION_INHERIT);
			else if (result == Remove)
				instrument::SequencerData::silence(step);
			else
			{
				const bool slide = result == Slide && !(step.gate.load() && step.slide.load()), hold = result == Hold && !(step.gate.load() && step.hold.load());
				step.gate.store(true);
				step.slide.store(slide);
				step.hold.store(hold);
			}
		});
	});
}

void TrackLane::transpose(int semitones)
{
	const int pattern = data.editedPattern.load();
	if (!playsPhrase())
	{
		data.transposeTrack(module, semitones);
		return;
	}
	auto whole = data.phrases.edit(pattern, module);
	instrument::PhraseEdit::shift(whole, instrument::PhraseEdit::lane(instrument::NOTE_LANE), 0.0, whole.length, 0.0, semitones, 0.0f);
	data.phrases.set(pattern, module, std::move(whole));
}

void TrackLane::showTrackMenu()
{
	const bool written = playsPhrase();
	juce::PopupMenu menu;
	const auto line = [&menu](int id, const char *text, const char *icon, bool enabled = true)
	{
		juce::PopupMenu::Item item(text);
		item.setID(id).setEnabled(enabled).setImage(MenuPill::menuIcon(icon));
		menu.addItem(std::move(item));
	};
	line(RandomSteps, "Random steps", "steps-dice.svg", !written); // nothing in a phrase is drawn at random
	line(Clear, written ? "Clear the phrase" : "Clear the steps", "eraser.svg");
	menu.addSeparator();
	line(Up, "Up a semitone", "plus.svg");
	line(Down, "Down a semitone", "minus.svg");
	line(OctaveUp, "Up an octave", "caret-up.svg");
	line(OctaveDown, "Down an octave", "caret-down.svg");
	menu.addSeparator();
	line(Rename, "Name the instrument...", "phrase-pencil.svg", !watcher.bodyOff());
	menu.showMenuAsync(ui::menuOptions(more), [self = juce::Component::SafePointer<TrackLane>(this)](int result)
	{
		if (self == nullptr || result == 0)
			return;
		if (result == Rename)
			return self->instrument.edit();
		self->edit([&]
		{
			auto &data = self->data;
			const int m = self->module, pattern = data.editedPattern.load();
			switch (result)
			{
			case RandomSteps: data.randomizeTrack(m); break;
			case Clear:
				if (self->playsPhrase())
				{
					auto whole = data.phrases.edit(pattern, m);
					instrument::PhraseEdit::erase(whole, instrument::PhraseEdit::everyLane(), 0.0, whole.length);
					data.phrases.set(pattern, m, std::move(whole));
				}
				else
					data.clearTrack(m);
				break;
			case Up: self->transpose(1); break;
			case Down: self->transpose(-1); break;
			case OctaveUp: self->transpose(instrument::OCTAVE_SEMITONES); break;
			case OctaveDown: self->transpose(-instrument::OCTAVE_SEMITONES); break;
			default: break;
			}
		});
	});
}
