// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "StepCurveLanes.h"
#include <algorithm>
#include <cmath>

namespace
{
	constexpr float NAME_SHARE = 0.3f; // of the width, for the names of the curves
	constexpr float LANE_GAP = 4.0f, BAR_GAP = 1.0f, BAR_CORNER = 1.5f;
	constexpr int NO_TARGET_ID = 1; // a target's id in the menus is its number after this one
}

StepCurveLanes::StepCurveLanes(instrument::SequencerData &sequencer, instrument::EditHistory &history, ControlOf controls, int trackIndex,
							   int step, juce::Range<int> visible, juce::Colour colour)
	: data(sequencer), edits(history), controlOf(std::move(controls)), track(trackIndex), current(step), steps(visible), accent(colour),
	  shown(static_cast<size_t>(visible.getLength())), vblankAttachment(this, [this] { refresh(); })
{
	setName("Step curves");
	setTooltip("Drag across the steps to draw. The knob sets what a full bar means; right-click a step to give it back that setting.");
	velocity.setText("Velocity", juce::dontSendNotification);
	velocity.setColour(juce::Label::textColourId, juce::Colour(palette.warmWhite));
	addAndMakeVisible(velocity);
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
	}
}

StepCurveLanes::Reading StepCurveLanes::read(int step) const
{
	const auto &state = data.steps(track)[static_cast<size_t>(step)];
	Reading reading;
	reading.gate = state.gate.load();
	reading.share[0] = state.velocity.load();
	for (size_t c = 0; c < state.curves.size(); ++c)
		reading.share[c + 1] = state.curves[c].load();
	return reading;
}

// Undo, another pattern or the grid behind may change what is shown.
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
	return area.withTrimmedLeft(area.getWidth() * NAME_SHARE + LANE_GAP).withHeight(height).translated(0.0f, height * static_cast<float>(lane)).withTrimmedTop(LANE_GAP);
}

juce::Rectangle<float> StepCurveLanes::barBounds(int lane, int step) const
{
	const auto area = laneBounds(lane);
	const float width = area.getWidth() / static_cast<float>(std::max(1, steps.getLength()));
	return area.withWidth(width).translated(width * static_cast<float>(step - steps.getStart()), 0.0f).reduced(BAR_GAP, 0.0f);
}

void StepCurveLanes::resized()
{
	for (int lane = 0; lane < LANES; ++lane)
	{
		const auto row = laneBounds(lane);
		const auto name = juce::Rectangle<float>(0.0f, row.getY(), row.getX() - LANE_GAP, row.getHeight())
							  .withSizeKeepingCentre(row.getX() - LANE_GAP, std::min(row.getHeight(), static_cast<float>(dimensions.buttonHeight)));
		if (lane == 0)
			velocity.setBounds(name.toNearestInt());
		else
			menus[static_cast<size_t>(lane - 1)].setBounds(name.toNearestInt());
	}
}

void StepCurveLanes::paint(juce::Graphics &g)
{
	for (int lane = 0; lane < LANES; ++lane)
		for (int s = steps.getStart(); s < steps.getEnd(); ++s)
		{
			const auto bar = barBounds(lane, s);
			g.setColour(juce::Colour(palette.obsidian).withAlpha(aimed(lane) ? 1.0f : opacity.alpha04));
			g.fillRoundedRectangle(bar, BAR_CORNER);
			const auto &reading = shown[static_cast<size_t>(s - steps.getStart())];
			if (aimed(lane))
			{
				const float height = bar.getHeight() * juce::jlimit(0.0f, 1.0f, reading.share[static_cast<size_t>(lane)]);
				g.setColour(accent.withAlpha(reading.gate ? 1.0f : opacity.alpha02));
				g.fillRoundedRectangle(bar.withTop(bar.getBottom() - height), BAR_CORNER);
			}
			if (s == current)
			{
				g.setColour(juce::Colour(palette.warmWhite));
				g.drawRoundedRectangle(bar, BAR_CORNER, 1.0f);
			}
		}
}

void StepCurveLanes::write(int step, float share)
{
	auto &state = data.steps(track)[static_cast<size_t>(step)];
	if (drawing == 0)
		instrument::SequencerData::setVelocity(state, share);
	else
		state.curves[static_cast<size_t>(drawing - 1)].store(share);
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
		write(s, !reset ? drawn : drawing == 0 ? instrument::SEQ_DEFAULT_VELOCITY : instrument::SEQ_CURVE_DEFAULT);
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
