// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/ModuleFold.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"
#include "style/BodySketch.h"
#include "style/TextWidth.h"
#include "style/Theme.hpp"
#include "widgets/mix/MeterBar.h"

namespace
{
	constexpr int PAD = 9, SWITCH_WIDTH = 44, SWITCH = 24, DISC = 30, METER = 74, LEAST_DRAWING = 72, MOST_DRAWING = 220; // px
	constexpr float BAR = 5.0f, BETWEEN = 3.0f;
	constexpr float ASLEEP = 0.45f; // opacity of what is switched off

	juce::Font letters(bool strong) { return juce::FontOptions(ui::Typography{}.regular, strong ? juce::Font::bold : juce::Font::plain); }
}

ModuleFold::ModuleFold(UiContext &context, int m)
	: ui(context), module(m), power(context.state, instrument::ParameterRegistry::modulePrefix(m), ui::moduleColour(m)), motion(context, m, BodyMotion::Asleep::Shown)
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "fold");
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
	addAndMakeVisible(power);
	ui.frames.add(this);
	refresh();
}

ModuleFold::~ModuleFold() { ui.frames.remove(this); }

bool ModuleFold::isOn() const { return !ui.modules.of(module).bodyOff(); }

void ModuleFold::refresh()
{
	shown = ui.modules.version();
	instrument = ui.modules.saidOf(module);
	setTooltip("Open " + juce::String(instrument::MODULE_NAMES[module]) + ": " + instrument);
	resized();
	repaint();
}

void ModuleFold::frame(double elapsed)
{
	if (!isShowing())
		return;
	if (shown != ui.modules.version())
		refresh();
	const instrument::FaderScale scale;
	const std::array<float, 2> peaks{ui.processor.getModulePeakL(module), ui.processor.getModulePeakR(module)};
	bool moved = false;
	for (std::size_t side = 0; side < sides.size(); ++side)
		moved |= sides[side].advance(static_cast<float>(scale.shareOfGain(peaks[side])), elapsed, 0.4f / METER);
	const bool hot = juce::jmax(peaks[0], peaks[1]) >= ui::CLIP_FROM;
	if ((moved || std::exchange(clips, hot) != hot) && !meter.isEmpty())
		repaint(meter.getSmallestIntegerContainer());
	if (motion.advance(elapsed) && !drawing.isEmpty())
		repaint(drawing.getSmallestIntegerContainer());
}

void ModuleFold::resized()
{
	auto area = getLocalBounds().reduced(0, PAD);
	power.setBounds(area.removeFromTop(SWITCH).withSizeKeepingCentre(SWITCH_WIDTH, SWITCH));
	area.removeFromTop(PAD);
	disc = area.removeFromTop(DISC).withSizeKeepingCentre(DISC, DISC).toFloat();
	area.removeFromTop(PAD);
	meter = {};
	if (isOn())
	{
		meter = area.removeFromBottom(METER).toFloat().withSizeKeepingCentre(2.0f * BAR + BETWEEN, METER);
		area.removeFromBottom(PAD);
	}
	// The name first, then as much of the drawing as there is room for.
	const int text = juce::jmin(area.getHeight(), ui::textWidth(letters(true), instrument::MODULE_NAMES[module]) + ui::textWidth(letters(false), " " + instrument) + PAD);
	const int left = area.getHeight() - text - PAD;
	drawing = left < LEAST_DRAWING ? juce::Rectangle<float>() : area.removeFromTop(juce::jmin(left, MOST_DRAWING)).reduced(5, 0).toFloat();
	if (!drawing.isEmpty())
		area.removeFromTop(PAD);
	name = area.removeFromTop(text).toFloat();
}

void ModuleFold::paint(juce::Graphics &g)
{
	const bool on = isOn();
	ui::drawModuleFrame(g, getLocalBounds().toFloat(), module);
	const auto colour = ui::moduleColour(module).withMultipliedAlpha(on ? 1.0f : ASLEEP);
	g.setColour(colour);
	g.fillEllipse(disc);
	g.setColour(juce::Colour(ui::palette().obsidian));
	g.setFont(letters(true));
	g.drawText(juce::String(instrument::MODULE_NAMES[module]).substring(0, 1), disc, juce::Justification::centred);
	if (!drawing.isEmpty())
	{
		if (!on)
			g.beginTransparencyLayer(ASLEEP);
		BodySketch(motion.pose(), drawing).paint(g);
		if (!on)
			g.endTransparencyLayer();
	}
	for (std::size_t side = 0; side < sides.size() && !meter.isEmpty(); ++side)
		MeterBar::paint(g, meter.withWidth(BAR).translated(static_cast<float>(side) * (BAR + BETWEEN), 0.0f), sides[side], {}, ui::moduleColour(module), clips);

	// Read from the foot up, as on the back of a book.
	const juce::Graphics::ScopedSaveState kept(g);
	g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi).translated(name.getX(), name.getBottom()));
	const juce::Rectangle<float> line(0.0f, 0.0f, name.getHeight(), name.getWidth());
	const auto first = static_cast<float>(ui::textWidth(letters(true), instrument::MODULE_NAMES[module]));
	g.setColour(ui::moduleInk(module));
	g.setFont(letters(true));
	g.drawText(instrument::MODULE_NAMES[module], line, juce::Justification::centredLeft);
	g.setColour(juce::Colour(on ? ui::palette().warmWhite : ui::palette().mediumGrey));
	g.setFont(letters(false));
	g.drawText(instrument, line.withTrimmedLeft(first + 5.0f), juce::Justification::centredLeft);
}

void ModuleFold::mouseUp(const juce::MouseEvent &e)
{
	if (onOpen && !e.mods.isPopupMenu() && getLocalBounds().contains(e.getPosition()))
		onOpen();
}
