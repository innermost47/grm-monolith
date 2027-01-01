// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/tracks/TrackLane.h"
#include "widgets/shell/Deletion.h"
#include "widgets/shell/MenuPill.h"
#include <cmath>
#include <utility>
#include "PluginProcessor.h"
#include "core/drums/Drums.h"
#include "core/modules/ParameterRegistry.h"
#include "core/rolls/PhraseEdit.h"
#include "core/modules/PlayerLinks.h"
#include "core/gestures/StepCurves.h"
#include "core/gestures/PhraseLane.h"
#include "core/tuning/Tuning.h"
#include "style/MenuPlace.h"
#include "style/Theme.hpp"
#include "style/BrushStroke.h"
#include "style/LiveMark.h"
#include "style/TuningTint.h"
#include "widgets/rolls/RollChoice.h"
#include "widgets/sequencer/steps/StepEditor.h"
#include "widgets/sequencer/steps/StepPads.h"
#include "widgets/dice/RandomNotes.h"
#include "widgets/sequencer/tracks/TrackHead.hpp"

namespace
{
	constexpr float LOOP = trackHead::LOOP, NAMES = trackHead::WIDTH, NOTE_HEIGHT = 20.0f, SLIDE_HEIGHT = 15.0f, PAD = 8.0f;
	constexpr int LEFT = trackHead::LEFT, EDGE = 6, THREE_ROWS = 70; // px: the name, the instrument and the buttons, one under the other from that height
	constexpr float SMALLEST = 4.0f, LARGEST = 14.0f; // radius of a stroke, from the softest to the strongest
	constexpr float VELOCITY_TRAVEL = 90.0f;		  // px of a sideways drag, from silent to full
	constexpr int DRAG_THRESHOLD = 3;
	constexpr float REACH = 2.0f; // px around a stroke, still on it
	constexpr int TOOLS = 88; // px, the rows under the patterns, at the most
	constexpr unsigned OWN_PLAY = 512u, CHOSEN = 64u, OFFERS = 1024u, FLUTE = 2048u, SINGER = 4096u, ASLEEP = 8192u;
	constexpr int CHOICE = 42; // px, the row over the cards: who plays, its buttons, its patterns
	constexpr int CURVE = 28;	  // px, of each curve in detail
	constexpr float CURVES = 0.56f; // of the lane, at the most
	enum StepItem { StrikeFollows = 1, HardnessFollows, Hold, Slide, Open, Remove, Clip }; // then the clipboard
	enum TrackItem { Draw = 1, Clear, Up, Down, OctaveUp, OctaveDown, Rename, Kind }; // then the RollKind

	juce::String prefixOf(int module) { return juce::String(instrument::ParameterRegistry::modulePrefix(module)); }
}

TrackLane::TrackLane(UiContext &context, int m, StepSheet &shared)
	: ui(context), module(m), colour(ui::moduleColour(m)), data(context.processor.getSequencerData()), steps(shared), watcher(context.state, prefixOf(m), [this] { repaint(); }),
	  hand(context, m), kit(hand.kit()), pen(context, hand, m), fold(context, m, FoldButton::Track::Open), instrument(context, m),
	  written(context, m, [this](int, int target) { return control(target); }, shared.clipboard), loop(context, m, written),
	  switches(context, m), patterns(context, m, shared.clipboard), tools(context, m),
	  more(ui::IconId::settings, "Random notes, clear, transpose", IconButton::Behaviour::momentary),
	  drone(context, prefixOf(m) + instrument::AUTO_TANPURA_ID, ui::moduleColour(m), ui::IconId::drone, "The tanpura plays by itself, its four strings in turn. Its play button starts it even at rest."), ribbons(context, m), asleep(context, m)
{
	setName(prefixOf(module) + "track");
	setWantsKeyboardFocus(true); // for the shortcuts, which the sequencer hears
	const auto add = [this](IconButton &button, const char *name, juce::Colour lit, std::function<void()> click)
	{
		button.setName(prefixOf(module) + name);
		button.setColour(juce::TextButton::buttonOnColourId, lit);
		button.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
		button.onClick = std::move(click);
		addAndMakeVisible(button);
	};
	fold.onClick = [this] { if (onFold) onFold(); };
	addAndMakeVisible(fold);
	addAndMakeVisible(switches);
	addAndMakeVisible(patterns);
	tools.onAct = [this](SlotMenu::Act wanted) { patterns.act(wanted, data.shown(module)); };
	tools.onTranspose = [this](int semitones) { edit([&] { transpose(semitones); }); };
	tools.onDice = [this] { RandomNotes::roll(ui, *this, module); };
	tools.onKeep = [this] { ui.processor.getLiveKeeper().keep(instrument::PlayerLinks(ui.state).read().handsOf(module)); };
	addAndMakeVisible(tools);
	switches.onPhrase = [this] { if (onPhrase) onPhrase(playsPhrase() ? written.getTarget() : static_cast<int>(instrument::NOTE_LANE)); };
	add(more, "track_menu", colour, [this] { showTrackMenu(); });
	addAndMakeVisible(instrument);
	written.onOpen = [this](int target) { if (onPhrase) onPhrase(target); };
	addChildComponent(written);
	loop.onChange = [this]
	{
		if (curves != nullptr)
			curves->showSteps({first(), last()});
		repaint();
	};
	loop.canPaste = [this] { return canPaste(); };
	loop.onClip = [this](instrument::ClipAct wanted, bool all) { actOn(wanted, all); };
	addAndMakeVisible(loop);
	addChildComponent(drone);
	addChildComponent(ribbons);
	cards.onPick = [this](instrument::RollKind kind) { RollChoice::take(ui, module, kind); };
	addChildComponent(cards);
	addChildComponent(asleep);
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

instrument::ControlView TrackLane::control(int target) const { return watcher.view(instrument::ofMouth(target) ? instrument::PhraseLane::id(target) : instrument::StepCurves::suffix(target)); }

// What is in sight, or everything, whatever is selected.
void TrackLane::actOn(instrument::ClipAct wanted, bool all)
{
	steps.clear();
	suit(wanted);
	if (playsPhrase())
		return written.act(wanted, all);
	if (all)
		steps.select(module, {0, data.trackGrid(module).count()});
	act(wanted);
	if (all)
		steps.clear();
}

void TrackLane::act(instrument::ClipAct wanted)
{
	if (watcher.playsItself())
		return;
	suit(wanted);
	if (playsPhrase())
		return written.board().act(wanted);
	if (const auto there = steps.act(wanted, module, {first(), last()}); there.second > there.first)
		loop.showStep(there.first);
}

bool TrackLane::canPaste() const
{
	const auto &clip = steps.clipboard;
	return !watcher.playsItself() && (clip.holds(playsPhrase()) || (clip.holds(!playsPhrase()) && !data.isEdited(data.shown(module))));
}

// A blank pattern takes what was copied the way it was written, steps or notes, whatever roll it had borrowed.
void TrackLane::suit(instrument::ClipAct wanted)
{
	if (wanted == instrument::ClipAct::Paste && canPaste() && !steps.clipboard.holds(playsPhrase()))
		data.lendRoll(data.shown(module), playsPhrase() ? instrument::RollKind::Steps : instrument::RollKind::Piano);
	if (playsPhrase())
		written.follow();
}

bool TrackLane::choosesBy(const juce::Component &pressed) const
{
	if (&pressed == this)
		return true;
	for (const auto *apart : std::initializer_list<const juce::Component *>{&fold, &switches, &patterns})
		if (&pressed == apart || apart->isParentOf(&pressed))
			return false;
	return isParentOf(&pressed);
}

bool TrackLane::playsPhrase() const { return data.phrases.enabled(data.shown(module)); }

int TrackLane::curvesHeight() const
{
	return curves == nullptr || playsPhrase() || watcher.playsItself() || isBlank() ? 0 : juce::jmin(StepCurveLanes::LANES * CURVE, juce::roundToInt(CURVES * static_cast<float>(getHeight())));
}

bool TrackLane::showsCards() const { return RollChoice::isDue(ui, module) && cards.fits(blankArea()); }

bool TrackLane::isWide() const { return curves != nullptr && cards.fits(getLocalBounds().withTrimmedTop(CHOICE)); }

// In the place of its steps, or under one row that says whose they are.
juce::Rectangle<int> TrackLane::blankArea() const
{
	return isWide() ? getLocalBounds().withTrimmedTop(CHOICE)
						: getLocalBounds().withTrimmedLeft(trackHead::WIDTH + trackHead::patternsWidth(getWidth())).withTrimmedRight(trackHead::LOOP).reduced(static_cast<int>(PAD), 2);
}

void TrackLane::setDetailed(bool wanted)
{
	if (wanted == (curves != nullptr))
		return;
	curves.reset();
	fold.setAlone(wanted);
	if (wanted)
	{
		curves = std::make_unique<StepCurveLanes>(ui, [this](int, int target) { return control(target); }, module, -1, juce::Range<int>(first(), last()), colour);
		addAndMakeVisible(*curves);
	}
	refreshButtons();
	resized();
	repaint();
}

int TrackLane::playhead() const
{
	const bool rolling = data.hostPlaying.load() || data.isPlaying.load() || ui.processor.keysPlayScenes();
	// Not on a pattern that is shown while another one plays.
	return rolling && data.hears(data.shown(module)) ? data.stepOf(module) : -1;
}

void TrackLane::refreshButtons()
{
	const auto &track = data.tracks[static_cast<size_t>(module)];
	const bool itself = watcher.playsItself(), written = !itself && playsPhrase();
	this->written.setVisible(written && !TrackOff::isDue(ui, module));
	drone.setVisible(watcher.isTanpura());
	ribbons.setVisible(itself);
	cards.offer(ui, module);
	const bool offered = showsCards(), off = TrackOff::isDue(ui, module), blank = offered || off;
	cards.setVisible(offered);
	asleep.setVisible(off);
	loop.setVisible(!blank); // there is nothing yet to loop, to copy or to move
	tools.setVisible(!off && !(offered && isWide())); // the dice may choose for it
	loop.setLoops(!itself);
	if (curves != nullptr)
		curves->setVisible(!itself && !written && !blank);
	const bool heard = track.running.load() && data.isAudible(module);
	fold.setHeard(heard);
	this->written.setAlpha(heard ? 1.0f : 0.5f);
}

void TrackLane::frame(double)
{
	if (!isShowing())
		return;
	const auto &track = data.tracks[static_cast<size_t>(module)];
	const unsigned now = (track.running.load() ? 1u : 0u) | (track.requested.load() ? 2u : 0u) | (track.solo.load() ? 4u : 0u) | (track.mute.load() ? 8u : 0u) |
		(playsPhrase() ? 16u : 0u) | (data.isAudible(module) ? 32u : 0u) |
		(watcher.isTanpura() ? 256u : 0u) | (watcher.playsItself() ? OWN_PLAY : 0u) | (isChosen() ? CHOSEN : 0u) | (RollChoice::isDue(ui, module) ? OFFERS : 0u) | (TrackOff::isDue(ui, module) ? ASLEEP : 0u) |
		(ui.modules.of(module).isFlute() ? FLUTE : 0u) | (ui.modules.of(module).isSinger() ? SINGER : 0u);
	const auto pattern = data.shown(module);
	const auto shown = data.phrases.get(pattern);
	const auto drums = kit.signature();
	const auto revision = ui.processor.edits().sequenceVersion();
	if (revision != drawnRevision || now != drawnState || pattern != drawnPattern || shown != drawnPhrase || drums != drawnKit || std::abs(hand.knob() - drawnPosition) > 1e-4f)
	{
		drawnRevision = revision;
		drawnKit = drums;
		drawnPattern = pattern;
		const bool other = ((now ^ drawnState) & (16u | 256u | OWN_PLAY | OFFERS | ASLEEP | FLUTE | SINGER)) != 0; // steps, a phrase, a tanpura, or nothing yet
		drawnState = now;
		drawnPhrase = shown;
		drawnPosition = hand.knob();
		refreshButtons();
		if (other)
			resized();
		repaint();
	}
	if (tools.isVisible())
	{
		tools.allow(patterns.offerOf(data.shown(module)), RandomNotes::canDraw(ui, data.shown(module)), !kit.plays(), !watcher.playsItself(), RandomNotes::followers(ui, module));
		tools.setTurning(ui.processor.dicePads().isTurning(instrument::midibutton::Dice + module));
	}
	const auto &added = ui.processor.getLiveKeeper().shown(module);
	tools.offerKeep(added.count, added.accented, ui.processor.getLiveKeeper().needsRoll(module));
	if (std::exchange(drawnTurn, added.stamp) != added.stamp && !playsPhrase())
		repaint(stepsArea().getSmallestIntegerContainer());
	const int step = playhead();
	if (curves != nullptr)
		curves->setPlaying(step);
	if (step != drawnStep)
	{
		if (!playsPhrase())
			for (const int one : {drawnStep, step})
				if (one >= first() && one < last())
					repaint(column(one).expanded(2.0f).getSmallestIntegerContainer());
		drawnStep = step;
	}
}

juce::Rectangle<float> TrackLane::stepsArea() const { return getLocalBounds().toFloat().withHeight(static_cast<float>(laneHeight())).withTrimmedLeft(NAMES + static_cast<float>(trackHead::patternsWidth(getWidth()))).withTrimmedRight(LOOP).reduced(PAD, 4.0f); }

juce::Rectangle<float> TrackLane::column(int step) const
{
	const auto area = stepsArea();
	const float width = area.getWidth() / static_cast<float>(last() - first());
	return area.withX(area.getX() + static_cast<float>(step - first()) * width).withWidth(width).reduced(1.5f, 0.0f);
}

juce::Rectangle<float> TrackLane::noteBounds(int step) const { return column(step).removeFromTop(NOTE_HEIGHT); }
juce::Rectangle<float> TrackLane::slideBounds(int step) const
{
	auto box = column(step).reduced(0.0f, 2.0f);
	return box.removeFromBottom(SLIDE_HEIGHT).withSizeKeepingCentre(juce::jmin(SLIDE_HEIGHT, box.getWidth()), SLIDE_HEIGHT);
}

juce::Rectangle<float> TrackLane::field(int step) const { return column(step).withTrimmedTop(NOTE_HEIGHT).withTrimmedBottom(SLIDE_HEIGHT).reduced(0.0f, juce::jmin(LARGEST, laneHeight() * 0.11f)); }

int TrackLane::stepAt(float x) const
{
	if (isBlank())
		return -1;
	const auto area = stepsArea();
	if (watcher.playsItself() || x < area.getX() || x >= area.getRight())
		return -1;
	return first() + juce::jmin(last() - first() - 1, static_cast<int>((x - area.getX()) * static_cast<float>(last() - first()) / area.getWidth()));
}

juce::String TrackLane::nameOf(const instrument::StepState &step) const
{
	if (!kit.plays())
		return juce::String(instrument::Tuning::noteName(step.note.load()));
	const auto label = kit.labelOf(instrument::Drums::padOf(step.note.load()));
	return label.isNotEmpty() ? label : juce::String("-");
}

juce::Point<float> TrackLane::strokeAt(int step) const
{
	const auto area = field(step);
	return {area.getCentreX(), area.getBottom() - area.getHeight() * hand.strike(data.steps(module)[static_cast<size_t>(step)])};
}

float TrackLane::radiusOf(float velocity) const
{
	const auto box = column(first());
	return SMALLEST + (juce::jmin(LARGEST, box.getWidth() * 0.46f, box.getHeight() * 0.2f) - SMALLEST) * velocity;
}

void TrackLane::paintStep(juce::Graphics &g, int index, bool sounding, bool heard) const
{
	const auto &step = data.steps(module)[static_cast<size_t>(index)];
	const bool on = step.gate.load();
	const auto box = column(index);
	const auto &p = ui::palette();
	g.setColour(sounding ? juce::Colour(p.darkGrey) : juce::Colour(data.grid().groupOf(index) % 2 == 0 ? p.charcoalLight : p.charcoal).withAlpha(0.75f));
	g.fillRoundedRectangle(box, 8.0f);
	if (on)
		TuningTint::wash(g, noteBounds(index), 6.0f, TuningShifts::at(ui.modules.shiftsOf(module), step.note.load()), 0.6f);
	g.setColour(juce::Colour(on ? p.warmWhite : p.coolGrey));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawFittedText(nameOf(step), noteBounds(index).toNearestInt(), juce::Justification::centred, 1, 0.6f);
	const auto centre = strokeAt(index);
	if (!on)
	{
		g.setColour(juce::Colour(p.coolGrey).withAlpha(0.7f));
		g.fillEllipse(juce::Rectangle<float>(4.0f, 4.0f).withCentre({centre.x, field(index).getCentreY()}));
		return;
	}
	const auto ink = heard ? colour : juce::Colour(p.darkGrey);
	const float velocity = step.velocity.load();
	const float hardness = StepHand::hardness(step);
	const float radius = radiusOf(step.velocity.load());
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
		const auto end = flows && index + 1 < last() ? strokeAt(index + 1) : juce::Point<float>(box.getRight() + 2.0f, centre.y);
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
	if (isChosen())
	{
		g.setColour(colour);
		g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1.0f), 14.0f, 2.0f);
	}
	if (tellsState)
	{
		const bool waiting = track.requested.load() != running;
		const auto kind = RollChoice::of(ui, module);
		const auto state = isBlank() ? "" : waiting ? "Next bar" : !running ? "Stopped" : track.mute.load() ? "Muted" : kind != instrument::RollKind::Steps ? instrument::rollInfo(kind).name : data.phrases.moves(data.shown(module)) && drawnPhrase != nullptr && drawnPhrase->hasCurves() ? "Steps and curves" : "Steps";
		g.setColour(juce::Colour(p.mediumGrey));
		g.setFont(juce::FontOptions(ui::Typography{}.regular));
		g.drawText(state, title, juce::Justification::centredLeft);
	}

	if (playsPhrase() || watcher.playsItself() || isBlank())
		return;
	const int sounding = playhead();
	for (int i = first(); i < last(); ++i)
		if (g.clipRegionIntersects(column(i).expanded(4.0f).getSmallestIntegerContainer()))
			paintStep(g, i, i == sounding, heard);
	paintAdded(g);
	paintSelection(g);
}

void TrackLane::paintAdded(juce::Graphics &g) const
{
	const double step = data.trackGrid(module).quarters();
	const auto shown = stepsArea();
	const float width = shown.getWidth() / static_cast<float>(last() - first()), radius = juce::jmin(LARGEST, column(first()).getWidth() * 0.46f, static_cast<float>(laneHeight()) * 0.2f);
	const auto &turn = ui.processor.getLiveKeeper().shown(module);
	for (int i = 0; i < turn.accented; ++i)
	{
		const auto &one = turn.accents[static_cast<std::size_t>(i)];
		if (const int at = juce::roundToInt(one.at / step); at >= first() && at < last())
			LiveMark::accent(g, strokeAt(at), radiusOf(one.velocity));
	}
	const auto mark = [&](const instrument::LiveTurn::Note &one)
	{
		const auto at = static_cast<float>(one.at / step); // three for two stand between the steps
		if (at < static_cast<float>(first()) || at >= static_cast<float>(last()))
			return;
		const auto place = field(static_cast<int>(at));
		LiveMark::paint(g, {shown.getX() + (at - static_cast<float>(first()) + 0.5f) * width, place.getBottom() - place.getHeight() * hand.strike(one.key)}, radius, one.velocity);
	};
	std::for_each(turn.begin(), turn.end(), mark);
	std::for_each(turn.answers.begin(), turn.answers.begin() + turn.answered, mark);
}

void TrackLane::paintSelection(juce::Graphics &g) const
{
	const auto [from, to] = steps.selected();
	if (steps.getTrack() != module || from >= last() || to <= first() || !steps.hasSelection())
		return;
	const auto area = column(juce::jmax(from, first())).getUnion(column(juce::jmin(to, last()) - 1));
	const auto light = juce::Colour(ui::palette().warmWhite);
	g.setColour(light.withAlpha(0.1f));
	g.fillRoundedRectangle(area, 8.0f);
	g.setColour(light.withAlpha(0.75f));
	g.drawRoundedRectangle(area.reduced(0.75f), 8.0f, 1.5f);
}

void TrackLane::resized()
{
	refreshButtons(); // a window that grows has room for the cards
	cards.setBounds(blankArea());
	asleep.setBounds(blankArea());
	if (isBlank() && isWide())
		return placeChoice();
	if (curves != nullptr)
	{
		const auto steps = stepsArea();
		curves->setBounds(getLocalBounds().removeFromBottom(curvesHeight()).withTrimmedLeft(LEFT));
		curves->setColumns(steps.getX() - LEFT, steps.getRight() - LEFT);
	}
	loop.setBounds(getLocalBounds().withHeight(laneHeight()).removeFromRight(trackHead::LOOP));
	const int side = juce::jlimit(22, 34, laneHeight() / 3);
	tellsState = laneHeight() >= THREE_ROWS;
	const int line = tellsState ? juce::jlimit(19, 23, (laneHeight() - side) / 2 - EDGE) : 24, lines = tellsState ? 2 * line : line;
	auto head = getLocalBounds().withWidth(static_cast<int>(NAMES)).withTrimmedTop(juce::jlimit(0, EDGE, (laneHeight() - lines - side) / 2));
	auto names = head.removeFromTop(lines).withTrimmedLeft(LEFT);
	title = names.removeFromTop(line).withRight(head.getRight());
	fold.setBounds(title.withLeft(0));
	title.setLeft(fold.nameEnd() + trackHead::NAME_PAD);
	fold.setBounds(fold.getBounds().withRight(title.getX()));
	patterns.setBounds(trackHead::WIDTH, title.getY(), trackHead::patternsWidth(getWidth()), line); // at the top, beside the name
	tools.setBounds(patterns.getBounds().withTop(patterns.getBottom() + EDGE).withBottom(juce::jmin(laneHeight() - EDGE, patterns.getBottom() + EDGE + TOOLS)));
	written.place(stepsArea().toNearestInt(), tools.getBounds());
	instrument.setBounds(tellsState ? names : title);
	auto row = head.withTrimmedLeft(8).withTrimmedTop(tellsState ? 3 : 0).withHeight(side);
	std::vector<juce::Component *> buttons;
	if (watcher.isTanpura())
		buttons.push_back(&drone);
	buttons.push_back(&more);
	const int each = juce::jmin(side, (row.getWidth() + trackHead::BETWEEN) / (TrackSwitches::COUNT + static_cast<int>(buttons.size())) - trackHead::BETWEEN);
	switches.setBounds(row.removeFromLeft(TrackSwitches::widthFor(each)).withSizeKeepingCentre(TrackSwitches::widthFor(each), each));
	row.removeFromLeft(trackHead::BETWEEN);
	for (auto *button : buttons)
	{
		button->setBounds(row.removeFromLeft(each).withSizeKeepingCentre(each, each));
		row.removeFromLeft(trackHead::BETWEEN);
	}
	ribbons.setBounds(stepsArea().toNearestInt());
}

void TrackLane::placeChoice()
{
	tellsState = false;
	auto row = getLocalBounds().removeFromTop(CHOICE).withTrimmedLeft(LEFT).withTrimmedRight(LEFT);
	constexpr int HIGH = 30, NAMED = 150, APART = 18, SLOT = 30;
	fold.setBounds(row.withWidth(NAMED).withSizeKeepingCentre(NAMED, 24).withX(0));
	title = fold.getBounds().withLeft(fold.nameEnd() + trackHead::NAME_PAD).withRight(LEFT + NAMED);
	fold.setBounds(fold.getBounds().withRight(title.getX()));
	instrument.setBounds(title);
	row.removeFromLeft(NAMED + APART);
	switches.setBounds(row.removeFromLeft(TrackSwitches::widthFor(HIGH)).withSizeKeepingCentre(TrackSwitches::widthFor(HIGH), HIGH));
	for (auto *button : std::initializer_list<juce::Component *>{&drone, &more})
		if (button->isVisible())
		{
			row.removeFromLeft(trackHead::BETWEEN);
			button->setBounds(row.removeFromLeft(HIGH).withSizeKeepingCentre(HIGH, HIGH));
		}
	row.removeFromLeft(APART);
	patterns.setBounds(row.removeFromLeft(juce::jmin(row.getWidth(), ::instrument::SEQ_PATTERNS * SLOT)).reduced(0, (CHOICE - 24) / 2));
}

void TrackLane::mouseMove(const juce::MouseEvent &e)
{
	const int step = stepAt(e.position.x);
	if (step < 0)
		setTooltip({});
	else if (noteBounds(step).contains(e.position))
	{
		const auto name = kit.plays() ? kit.nameOf(instrument::Drums::padOf(data.steps(module)[static_cast<size_t>(step)].note.load())) : juce::String();
		setTooltip(kit.plays() ? (name.isNotEmpty() ? name : juce::String("No stroke")) + ". A click opens the strokes, their names and the curves of the steps. The wheel changes the stroke."
							   : juce::String("A click opens the note and the curves of the steps. The wheel moves the note."));
	}
	else if (isLit(step) && slideBounds(step).contains(e.position))
		setTooltip("Slide to the next step, with no new attack");
	else
		setTooltip("Click: the note is there. Double-click: remove it. Shift-click: hold. Shift-drag: select. Up or down: " + juce::String(watcher.view("pos").label).toLowerCase() +
			". Drag sideways: velocity. Wheel: " + juce::String(watcher.view("hardness").label).toLowerCase() + ". Right-click: more.");
}

void TrackLane::mouseDown(const juce::MouseEvent &e)
{
	const int step = stepAt(e.position.x);
	held = framed = -1;
	moved = false;
	if (step < 0)
		return;
	if (e.mods.isPopupMenu())
	{
		showStepMenu(step);
		return;
	}
	if (steps.framing || e.mods.isShiftDown())
	{
		framed = step;
		return;
	}
	steps.clear();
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
			removeNote(step);
		return;
	}
	ui.processor.edits().beginSequence();
	held = step;
	placed = !lit;
	write(step, e);
	if (placed)
		pen.hear(step);
	heldStrike = hand.strike(state);
	heldVelocity = state.velocity.load();
	repaint();
}

void TrackLane::write(int step, const juce::MouseEvent &e)
{
	auto &state = data.steps(module)[static_cast<size_t>(step)];
	const bool lit = state.gate.load();
	pen.place(state);
	// The stroke comes under the hand, unless the hand is already on it.
	if (!lit || (!e.mods.isShiftDown() && strokeAt(step).getDistanceFrom(e.position) > radiusOf(state.velocity.load()) + REACH))
		hand.strikeAt(state, (field(step).getBottom() - e.position.y) / juce::jmax(1.0f, field(step).getHeight()));
}

void TrackLane::holdStep(int step, const juce::MouseEvent &e)
{
	edit([&]
	{
		write(step, e);
		auto &state = data.steps(module)[static_cast<size_t>(step)];
		state.slide.store(false);
		state.hold.store(!state.hold.load());
	});
}

void TrackLane::frameTo(float x)
{
	const auto area = stepsArea();
	const int step = stepAt(juce::jlimit(area.getX(), area.getRight() - 1.0f, x));
	steps.select(module, {juce::jmin(framed, step), juce::jmax(framed, step) + 1});
}

void TrackLane::mouseDrag(const juce::MouseEvent &e)
{
	if (framed >= 0 && (moved || e.getOffsetFromDragStart().toFloat().getDistanceFromOrigin() >= DRAG_THRESHOLD))
	{
		moved = true;
		frameTo(e.position.x);
	}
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
		hand.strikeAt(state, heldStrike - way.y / juce::jmax(20.0f, field(held).getHeight()));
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
	if (const int step = std::exchange(framed, -1); step >= 0 && !moved)
	{
		if (!steps.framing)
			holdStep(step, e);
		else if (steps.holds(module, step))
			steps.clear();
		else
			steps.select(module, {step, step + 1});
	}
	if (held < 0)
		return;
	held = -1;
	ui.processor.edits().endSequence();
	repaint();
}

void TrackLane::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel)
{
	const int step = stepAt(e.position.x);
	if (step < 0)
		return Component::mouseWheelMove(e, wheel); // the tracks may scroll
	if (wheel.isInertial) // fingers that have left change nothing more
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
			state.note.store(kit.plays() ? instrument::DrumKit::keyOf(kit.nextPad(instrument::Drums::padOf(state.note.load()), way > 0 ? 1 : -1))
									 : juce::jlimit(instrument::SEQ_NOTE_MIN, instrument::SEQ_NOTE_MAX, state.note.load() + way));
		else if (state.gate.load())
		{
			const float now = StepHand::hardness(state);
			state.hardness.store(juce::jlimit(0.0f, 1.0f, now + 0.05f * static_cast<float>(way)));
		}
	});
	if (noteBounds(step).contains(e.position))
		pen.hear(step);
}

void TrackLane::openStep(int index)
{
	auto &step = data.steps(module)[static_cast<size_t>(index)];
	juce::Component::SafePointer<TrackLane> self(this);
	const auto target = noteBounds(index);
	const auto write = [self, &step](int note)
	{
		if (self != nullptr)
			self->edit([&] { step.note.store(note); step.gate.store(true); });
	};
	std::unique_ptr<juce::Component> notes;
	if (kit.plays())
	{
		auto pads = std::make_unique<StepPads>(ui, module, instrument::Drums::padOf(step.note.load())); // it stays open: one looks for a stroke by ear
		pads->onPick = [write](int pad) { write(instrument::DrumKit::keyOf(pad)); };
		notes = std::move(pads);
	}
	else
		notes = std::make_unique<NoteGridPicker>(target.getWidth(), step.note.load(), colour, [self, write, index](int note)
		{
			write(note);
			if (self != nullptr)
				self->pen.hear(index);
		});
	auto below = curves != nullptr ? nullptr : std::make_unique<StepCurveLanes>(ui, [self](int, int control) { return self != nullptr ? self->control(control) : instrument::ControlView{}; },
		module, index, juce::Range<int>(first(), last()), colour);
	StepEditor::show(*this, target.toNearestInt(), std::make_unique<StepEditor>(std::move(notes), std::move(below), std::make_unique<instrument::PatternHold>(data, module)));
}

void TrackLane::removeNote(int index)
{
	pen.remove(*this, index, [this] { repaint(); });
}

// Its steps, or its phrase with every curve.
void TrackLane::clear()
{
	const bool written = playsPhrase();
	Deletion::ask(ui, *this, written ? "Clear a phrase" : "Clear a track", juce::String(written ? "Clear the notes and the curves of this phrase?" : "Clear every step of this track?") + Deletion::UNDO,
		[this, written, id = data.shown(module)]
		{
			edit([&]
			{
				if (!written)
					return data.clearTrack(module);
				auto whole = data.phrases.edit(id);
				instrument::PhraseEdit::erase(whole, instrument::PhraseEdit::everyLane() & ~whole.locked, 0.0, whole.length);
				data.phrases.set(id, std::move(whole));
			});
		}, "Clear");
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
	const juce::String of = steps.holds(module, index) ? " the selection" : " this step";
	const auto clip = [&menu](instrument::ClipAct wanted, const juce::String &text, bool enabled = true) { menu.addItem(Clip + static_cast<int>(wanted), text, enabled); };
	clip(instrument::ClipAct::Copy, "Copy" + of);
	clip(instrument::ClipAct::Cut, "Cut" + of);
	clip(instrument::ClipAct::Paste, "Paste from here", canPaste());
	clip(instrument::ClipAct::Duplicate, "Duplicate" + of);
	clip(instrument::ClipAct::SelectAll, "Select every step");
	menu.addSeparator();
	menu.addItem(StrikeFollows, juce::String(watcher.view("pos").label) + " follows the module", true, step.strikeZone.load() <= instrument::SEQ_ARTICULATION_INHERIT);
	menu.addItem(HardnessFollows, juce::String(watcher.view("hardness").label) + " follows the velocity", true, step.hardness.load() < 0.0f);
	menu.showMenuAsync(ui::menuOptions(*this).withTargetScreenArea(localAreaToGlobal(column(index).toNearestInt())), [self = juce::Component::SafePointer<TrackLane>(this), index, &step, hold = std::make_shared<instrument::PatternHold>(data, module)](int result)
	{
		if (self == nullptr || result == 0)
			return;
		if (result == Open)
			return self->openStep(index);
		if (result >= Clip)
		{
			const auto wanted = static_cast<instrument::ClipAct>(result - Clip);
			if (wanted == instrument::ClipAct::Paste || !self->steps.holds(self->module, index))
				self->steps.select(self->module, {index, index + 1});
			return self->act(wanted);
		}
		if (result == Remove)
			return self->removeNote(index);
		self->edit([&]
		{
			if (result == StrikeFollows)
				step.strikeZone.store(instrument::SEQ_ARTICULATION_INHERIT);
			else if (result == HardnessFollows)
				step.hardness.store(instrument::SEQ_ARTICULATION_INHERIT);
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
	if (!playsPhrase())
	{
		data.transposeTrack(module, semitones);
		return;
	}
	const auto id = data.shown(module);
	auto whole = data.phrases.edit(id);
	instrument::PhraseEdit::shift(whole, instrument::PhraseEdit::lane(instrument::NOTE_LANE) & ~whole.locked, 0.0, whole.length, 0.0, semitones, 0.0f);
	data.phrases.set(id, std::move(whole));
}

void TrackLane::showTrackMenu()
{
	const bool written = playsPhrase(), itself = watcher.playsItself();
	juce::PopupMenu menu;
	const auto line = [&menu](int id, const char *text, const char *icon, bool enabled = true)
	{
		juce::PopupMenu::Item item(text);
		item.setID(id).setEnabled(enabled).setImage(MenuPill::menuIcon(icon));
		menu.addItem(std::move(item));
	};
	line(Draw, "Random notes", "steps-dice.svg", RandomNotes::canDraw(ui, data.shown(module)));
	line(Clear, written ? "Clear the phrase" : "Clear the steps", "eraser.svg", !itself);
	menu.addSeparator();
	line(Up, "Up a semitone", "plus.svg", !itself);
	line(Down, "Down a semitone", "minus.svg", !itself);
	line(OctaveUp, "Up an octave", "caret-up.svg", !itself);
	line(OctaveDown, "Down an octave", "caret-down.svg", !itself);
	menu.addSeparator();
	juce::PopupMenu kinds;
	const auto now = RollChoice::of(ui, module);
	for (int k = 0; k < instrument::ROLL_KINDS; ++k)
	{
		const auto kind = static_cast<instrument::RollKind>(k);
		juce::PopupMenu::Item item(instrument::rollInfo(kind).name);
		item.setID(Kind + k).setTicked(kind == now).setEnabled(*RollChoice::refusal(ui, module, kind) == 0).setImage(MenuPill::menuIcon(instrument::rollInfo(kind).icon));
		kinds.addItem(std::move(item));
	}
	menu.addSubMenu("Played by", kinds);
	line(Rename, "Name the instrument...", "phrase-pencil.svg", !watcher.bodyOff());
	menu.showMenuAsync(ui::choiceOptions(more, menu), [self = juce::Component::SafePointer<TrackLane>(this), hold = std::make_shared<instrument::PatternHold>(data, module)](int result)
	{
		if (self == nullptr || result == 0)
			return;
		if (result == Rename)
			return self->instrument.edit();
		if (result == Clear)
			return self->clear();
		if (result == Draw)
			return RandomNotes::roll(self->ui, *self, self->module);
		if (result >= Kind)
			return RollChoice::take(self->ui, self->module, static_cast<instrument::RollKind>(result - Kind));
		self->edit([&]
		{
			switch (result)
			{
						case Up: self->transpose(1); break;
			case Down: self->transpose(-1); break;
			case OctaveUp: self->transpose(instrument::OCTAVE_SEMITONES); break;
			case OctaveDown: self->transpose(-instrument::OCTAVE_SEMITONES); break;
			default: break;
			}
		});
	});
}
