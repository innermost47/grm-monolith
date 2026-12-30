// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/steps/StepCurveLanes.h"
#include "PluginProcessor.h"
#include <algorithm>
#include <cmath>

namespace
{
	constexpr float NAME_SHARE = 0.3f; // of the width, for the names of the curves
	constexpr float LANE_GAP = 4.0f, BAR_GAP = 1.0f, MOST_CORNER = 5.0f;
	constexpr float FOLLOWING = 0.5f; // opacity of a bar that is where the module has it
	constexpr int NO_TARGET_ID = 1; // a target's id in the menus is its number after this one
}

StepCurveLanes::StepCurveLanes(UiContext &context, ControlOf controls, int trackIndex, int step, juce::Range<int> visible, juce::Colour colour)
	: data(context.processor.getSequencerData()), edits(context.processor.edits()), controlOf(std::move(controls)), track(trackIndex), current(step),
	  hand(context, trackIndex), steps(visible), accent(colour),
	  shown(static_cast<size_t>(visible.getLength())), vblankAttachment(this, [this] { refresh(); })
{
	setName("Step curves");
	setTooltip("A drag across the steps draws; a right-click gives a step back the setting of its module. Under a menu, the knob sets what a full bar means.");
	for (auto &name : names)
		addAndMakeVisible(name);
	for (size_t c = 0; c < menus.size(); ++c)
	{
		menus[c].setName("Step curve " + juce::String(c + 1));
		menus[c].setTooltip("The knob this curve moves, step by step. The knob's setting is the top of the curve.");
		menus[c].onChange = [this, c]
		{
			edits.beginSequence();
			data.curveTargets(track)[c].store(std::max(0, menus[c].getSelectedId() - NO_TARGET_ID));
			edits.endSequence();
			refresh();
		};
		addAndMakeVisible(menus[c]);
	}
	fillMenus();
	refresh();
}

void StepCurveLanes::fillMenus()
{
	const auto name = [this](int lane, const juce::String &text, bool plays)
	{
		heard[static_cast<size_t>(lane)] = plays;
		auto &label = names[static_cast<size_t>(lane)];
		label.setText(text, juce::dontSendNotification);
		label.setColour(juce::Label::textColourId, juce::Colour(plays ? palette.warmWhite : palette.coolGrey));
	};
	const auto strike = controlOf(track, instrument::LfoPosition), hardness = controlOf(track, instrument::LfoHardness);
	name(Velocity, "Velocity", true);
	name(Strike, strike.label, strike.heard);
	name(Hardness, hardness.label, hardness.heard);
	const auto &chosen = data.curveTargets(track);
	for (size_t c = 0; c < menus.size(); ++c)
	{
		targets[c] = chosen[c].load();
		menus[c].clear(juce::dontSendNotification);
		menus[c].addItem("None", NO_TARGET_ID);
		for (int t = 1; t < instrument::StepCurves::TARGET_COUNT; ++t)
		{
			if (!instrument::StepCurves::offers(t))
				continue;
			// A knob this body and this exciter do not have is only listed while it is chosen.
			if (const auto view = controlOf(track, t); view.heard || t == targets[c])
				menus[c].addItem(view.label, t + NO_TARGET_ID);
		}
		menus[c].setSelectedId(targets[c] + NO_TARGET_ID, juce::dontSendNotification);
		heard[OWN + c] = targets[c] != instrument::LfoNone && controlOf(track, targets[c]).heard;
	}
}

StepCurveLanes::Reading StepCurveLanes::read(int step) const
{
	const auto &state = data.steps(track)[static_cast<size_t>(step)];
	Reading reading;
	reading.gate = state.gate.load();
	reading.share[Velocity] = state.velocity.load();
	reading.share[Strike] = hand.strike(state);
	reading.share[Hardness] = StepHand::hardness(state);
	reading.follows[Strike] = state.strikeZone.load() <= instrument::SEQ_ARTICULATION_INHERIT;
	reading.follows[Hardness] = state.hardness.load() < 0.0f;
	for (size_t c = 0; c < state.curves.size(); ++c)
		reading.share[OWN + c] = state.curves[c].load();
	return reading;
}

// Undo, another scene or the grid behind may change what is shown.
void StepCurveLanes::refresh()
{
	bool changed = false;
	for (size_t c = 0; c < targets.size(); ++c)
		changed |= targets[c] != data.curveTargets(track)[c].load();
	if (changed)
		fillMenus();
	for (int s = steps.getStart(); s < steps.getEnd(); ++s)
	{
		auto &drawn = shown[static_cast<size_t>(s - steps.getStart())];
		if (const auto now = read(s); !(now == drawn))
		{
			drawn = now;
			changed = true;
		}
	}
	if (changed)
		repaint();
}

juce::Rectangle<float> StepCurveLanes::laneBounds(int lane) const
{
	const auto area = getLocalBounds().toFloat();
	const float height = area.getHeight() / static_cast<float>(LANES);
	const auto across = columnsTo > columnsFrom ? area.withLeft(columnsFrom).withRight(columnsTo) : area.withTrimmedLeft(area.getWidth() * NAME_SHARE + LANE_GAP);
	return across.withHeight(height).translated(0.0f, height * static_cast<float>(lane)).withTrimmedTop(LANE_GAP);
}

juce::Rectangle<float> StepCurveLanes::barBounds(int lane, int step) const
{
	const auto area = laneBounds(lane);
	const float width = area.getWidth() / static_cast<float>(std::max(1, steps.getLength()));
	return area.withWidth(width).translated(width * static_cast<float>(step - steps.getStart()), 0.0f).reduced(BAR_GAP, 0.0f);
}

void StepCurveLanes::showSteps(juce::Range<int> visible)
{
	if (visible == steps)
		return;
	steps = visible;
	shown.assign(static_cast<size_t>(steps.getLength()), {});
	refresh();
	repaint();
}

void StepCurveLanes::setPlaying(int step)
{
	const int before = std::exchange(playing, step);
	if (before == step)
		return;
	for (const int one : {before, step})
		if (steps.contains(one))
			repaint(barBounds(0, one).withBottom(static_cast<float>(getHeight())).getSmallestIntegerContainer());
}

void StepCurveLanes::setColumns(float from, float to)
{
	columnsFrom = from;
	columnsTo = to;
	resized();
	repaint();
}

void StepCurveLanes::resized()
{
	for (int lane = 0; lane < LANES; ++lane)
	{
		const auto row = laneBounds(lane);
		const auto name = juce::Rectangle<float>(0.0f, row.getY(), row.getX() - LANE_GAP, row.getHeight())
							  .withSizeKeepingCentre(row.getX() - LANE_GAP, std::min(row.getHeight(), static_cast<float>(dimensions.buttonHeight)));
		if (lane < OWN)
			names[static_cast<size_t>(lane)].setBounds(name.toNearestInt());
		else
			menus[static_cast<size_t>(lane - OWN)].setBounds(name.toNearestInt());
	}
}

void StepCurveLanes::paint(juce::Graphics &g)
{
	for (int lane = 0; lane < LANES; ++lane)
		for (int s = steps.getStart(); s < steps.getEnd(); ++s)
		{
			const auto bar = barBounds(lane, s);
			const float corner = juce::jmin(MOST_CORNER, bar.getWidth() * 0.12f);
			g.setColour(juce::Colour(s == playing ? palette.darkGrey : palette.obsidian).withAlpha(aimed(lane) ? 1.0f : opacity.alpha04));
			g.fillRoundedRectangle(bar, corner);
			const auto &reading = shown[static_cast<size_t>(s - steps.getStart())];
			if (aimed(lane))
			{
				const float height = bar.getHeight() * juce::jlimit(0.0f, 1.0f, reading.share[static_cast<size_t>(lane)]);
				g.setColour(accent.withAlpha(!reading.gate ? opacity.alpha02 : lane < OWN && reading.follows[lane] ? FOLLOWING : 1.0f));
				g.fillRoundedRectangle(bar.withTop(bar.getBottom() - height), corner);
			}
			if (s == current)
			{
				g.setColour(juce::Colour(palette.warmWhite));
				g.drawRoundedRectangle(bar, corner, 1.0f);
			}
		}
}

void StepCurveLanes::write(int step, float share)
{
	auto &state = data.steps(track)[static_cast<size_t>(step)];
	if (drawing == Velocity)
		instrument::SequencerData::setVelocity(state, share);
	else if (drawing == Strike)
		hand.strikeAt(state, share);
	else if (drawing == Hardness)
		state.hardness.store(share);
	else
		state.curves[static_cast<size_t>(drawing - OWN)].store(share);
}

void StepCurveLanes::giveBack(int step)
{
	auto &state = data.steps(track)[static_cast<size_t>(step)];
	if (drawing == Strike)
		state.strikeZone.store(instrument::SEQ_ARTICULATION_INHERIT);
	else if (drawing == Hardness)
		state.hardness.store(instrument::SEQ_ARTICULATION_INHERIT);
	else
		write(step, drawing == Velocity ? instrument::SEQ_DEFAULT_VELOCITY : instrument::SEQ_CURVE_DEFAULT);
}

// Every step the pen crossed since the last event, so that a quick drag leaves no hole.
void StepCurveLanes::draw(juce::Point<float> from, juce::Point<float> to, bool reset)
{
	if (drawing < 0 || steps.isEmpty())
		return;
	const auto area = laneBounds(drawing);
	const float width = area.getWidth() / static_cast<float>(steps.getLength());
	const auto stepAt = [&](float x) { return juce::jlimit(steps.getStart(), steps.getEnd() - 1, steps.getStart() + static_cast<int>(std::floor((x - area.getX()) / width))); };
	const int start = stepAt(from.x), end = stepAt(to.x), way = end < start ? -1 : 1;
	for (int s = start;; s += way)
	{
		const float along = start == end ? 1.0f : static_cast<float>(s - start) / static_cast<float>(end - start);
		const float y = from.y + (to.y - from.y) * along;
		const float drawn = juce::jlimit(0.0f, 1.0f, (area.getBottom() - y) / std::max(1.0f, area.getHeight()));
		reset ? giveBack(s) : write(s, drawn);
		if (s == end)
			break;
	}
	refresh();
}

void StepCurveLanes::mouseDown(const juce::MouseEvent &e)
{
	drawing = -1;
	for (int lane = 0; lane < LANES; ++lane)
		if (aimed(lane) && laneBounds(lane).contains(e.position))
			drawing = lane;
	if (drawing < 0)
		return;
	edits.beginSequence();
	pen = e.position;
	draw(pen, pen, e.mods.isPopupMenu());
}

void StepCurveLanes::mouseDrag(const juce::MouseEvent &e)
{
	if (drawing < 0)
		return;
	draw(pen, e.position, e.mods.isPopupMenu());
	pen = e.position;
}

void StepCurveLanes::mouseUp(const juce::MouseEvent &)
{
	if (drawing < 0)
		return;
	drawing = -1;
	edits.endSequence();
}
