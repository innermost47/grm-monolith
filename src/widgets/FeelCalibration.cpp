// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "FeelCalibration.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../models/FeelInput.hpp"
#include "../models/ui.hpp"

namespace
{
	constexpr int GAP = 10, EDGE = 16, TAB_HEIGHT = 32, DIAL_HEIGHT = 96;
	constexpr float STEP_DB = 12.0f, LOW_PLOT = 90.0f; // below, only the two ends are named
}

FeelCalibration::FeelCalibration(UiContext &context) : ui(context)
{
	setName("Feel inputs");
	const auto &p = ui::palette();
	for (int i = 0; i < instrument::input::COUNT; ++i)
	{
		auto &tab = tabs[i];
		tab.setName(instrument::input::NAMES[i]);
		tab.setColour(juce::TextButton::buttonOnColourId, juce::Colour(p.cyan));
		tab.setColour(juce::TextButton::textColourOnId, juce::Colour(p.obsidian));
		tab.onClick = [this, i] { select(i); };
		addAndMakeVisible(tab);
	}
	nameTabs();
	select(ui.view.feelInput.load());
	ui.frames.add(this);
}

FeelCalibration::~FeelCalibration() { ui.frames.remove(this); }

void FeelCalibration::select(int strip)
{
	using namespace instrument;
	ui.view.feelInput.store(strip);
	for (int i = 0; i < input::COUNT; ++i)
		tabs[i].setToggleState(i == strip, juce::dontSendNotification);
	const auto prefix = ParameterRegistry::modulePrefix(place::FIRST_INPUT + strip);
	source = ui.state.getParameter(juce::String(prefix + input::SOURCE));
	const char *ids[] = {feel::SENSITIVITY, feel::THRESHOLD, feel::CURVE, feel::TONE};
	const char *help[] = {"Changes the effort heard by Feel. The direct sound stays the same.",
		"Peaks below this level are silent to Feel.", "Above 1, light touches are softer. Below 1, they carry more weight.",
		"How much a darker or brighter sound changes the effort. At 0, only the level counts."};
	for (size_t i = 0; i < knobs.size(); ++i)
	{
		knobs[i] = std::make_unique<ParamKnob>(ui, juce::String(prefix + ids[i]), juce::Colour(ui::palette().gold));
		knobs[i]->setHelp(help[i]);
		addAndMakeVisible(*knobs[i]);
	}
	frame(0.0);
	resized();
	repaint();
}

void FeelCalibration::frame(double)
{
	auto &data = ui.processor.getSequencerData();
	const int strip = ui.view.feelInput.load();
	const auto level = data.feel.meter(strip), shade = data.feel.colour(strip);
	if (ui.processor.inputNames().changed(names))
		nameTabs();
	const auto route = source->getValue() == 0.0f ? juce::String("Select a source in Mixer") : source->getCurrentValueAsText();
	auto current = values;
	for (size_t i = 0; i < knobs.size(); ++i)
		current[i] = static_cast<float>(knobs[i]->getSlider().getValue());
	if (current != values || route != channel || peak != level || tint != shade)
	{
		values = current;
		channel = route;
		peak = level;
		tint = shade;
		repaint(graph);
	}
}

// The names given in the mixer.
void FeelCalibration::nameTabs()
{
	for (int i = 0; i < instrument::input::COUNT; ++i)
		tabs[i].setButtonText(ui.processor.inputNames().label(instrument::place::FIRST_INPUT + i));
	repaint(graph);
}

void FeelCalibration::resized()
{
	auto body = getLocalBounds().reduced(EDGE, GAP);
	auto row = body.removeFromTop(TAB_HEIGHT);
	for (auto &tab : tabs)
		tab.setBounds(row.removeFromLeft(body.getWidth() / static_cast<int>(tabs.size())).reduced(3, 0));
	auto dials = body.removeFromBottom(juce::jmin(DIAL_HEIGHT, body.getHeight() / 2));
	for (auto &knob : knobs)
		knob->setBounds(dials.removeFromLeft(body.getWidth() / static_cast<int>(knobs.size())));
	graph = body.withTrimmedTop(GAP).withTrimmedBottom(GAP);
}

void FeelCalibration::paint(juce::Graphics &g)
{
	using namespace instrument;
	const auto &p = ui::palette();
	const juce::Colour ink(p.warmWhite), cyan(p.cyan), gold(p.gold);
	const auto quiet = ink.withAlpha(0.7f);
	const auto line = [&](float alpha) { return ink.withAlpha(alpha); };
	const ui::Typography type;
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	const auto text = [&](juce::Rectangle<int> r, const juce::String &s, juce::Colour colour, float size, int align)
	{
		g.setColour(colour);
		g.setFont(juce::FontOptions(size, size >= type.subtitle ? juce::Font::bold : juce::Font::plain));
		g.drawText(s, r, align);
	};
	const auto mid = juce::Justification::centred;
	const FeelInput ear{FeelInput::amplitude(values[0]), FeelInput::amplitude(values[1]), values[2], values[3]};
	const float db = juce::Decibels::gainToDecibels(peak, feel::MIN_DB);
	auto body = graph;
	text(body.removeFromTop(22), channel, quiet, type.regular, mid);
	auto reading = body.removeFromBottom(28);
	const auto readingText = db <= feel::MIN_DB ? juce::String("--") : juce::String(db, 1);
	text(reading, "Peak   " + readingText + " dB", cyan, type.regular, juce::Justification::centredLeft);
	text(reading, "Effort   " + juce::String(ear.effort(peak, tint) * 100.0f, 1) + " %", gold, type.regular, juce::Justification::centredRight);
	// How bright this source is, among all it has been since the last start.
	auto scale = reading.withSizeKeepingCentre(juce::jmin(200, reading.getWidth() / 3), reading.getHeight());
	const int word = 42;
	text(scale.removeFromLeft(word), "Dark", quiet, type.small, juce::Justification::centredLeft);
	text(scale.removeFromRight(word), "Bright", quiet, type.small, juce::Justification::centredRight);
	const auto rail = scale.toFloat().reduced(4.0f, 0.0f);
	g.setColour(line(0.3f));
	g.drawLine(rail.getX(), rail.getCentreY(), rail.getRight(), rail.getCentreY(), 1.5f);
	g.setColour(cyan);
	g.fillEllipse(juce::Rectangle<float>(9.0f, 9.0f).withCentre({juce::jmap(tint, -1.0f, 1.0f, rail.getX(), rail.getRight()), rail.getCentreY()}));

	const auto plot = body.withTrimmedLeft(44).withTrimmedRight(14).withTrimmedTop(14).withTrimmedBottom(30).toFloat();
	if (plot.isEmpty())
		return;
	const auto x = [&](float level) { return plot.getRight() - plot.getWidth() * level / feel::MIN_DB; };
	const auto y = [&](float effort) { return plot.getBottom() - plot.getHeight() * effort; };
	for (float tick = feel::MIN_DB; tick <= 0.0f; tick += STEP_DB)
	{
		g.setColour(line(0.12f));
		g.drawLine(x(tick), plot.getY(), x(tick), plot.getBottom());
		text({juce::roundToInt(x(tick)) - 18, juce::roundToInt(plot.getBottom()) + 4, 36, 18}, juce::String(tick, 0), quiet, type.small, mid);
	}
	for (int tick = 0; tick <= 100; tick += plot.getHeight() < LOW_PLOT ? 100 : 25)
	{
		const float height = y(tick / 100.0f);
		g.setColour(line(0.12f));
		g.drawLine(plot.getX(), height, plot.getRight(), height);
		text({body.getX(), juce::roundToInt(height) - 9, 38, 18}, juce::String(tick) + "%", quiet, type.small, juce::Justification::centredRight);
	}
	g.setColour(cyan.withAlpha(0.55f));
	const float threshold = x(values[1]);
	g.drawLine(threshold, plot.getY(), threshold, plot.getBottom(), 1.5f);
	juce::Path trace;
	trace.startNewSubPath(plot.getX(), plot.getBottom());
	const int steps = juce::roundToInt(plot.getWidth());
	for (int i = 1; i <= steps; ++i)
	{
		const float level = feel::MIN_DB * (1.0f - static_cast<float>(i) / steps);
		trace.lineTo(x(level), y(ear.effort(FeelInput::amplitude(level), tint)));
	}
	g.setColour(gold);
	g.strokePath(trace, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved));
	trace.lineTo(plot.getRight(), plot.getBottom());
	trace.closeSubPath();
	g.setGradientFill(juce::ColourGradient(gold.withAlpha(0.24f), plot.getTopRight(), gold.withAlpha(0.02f), plot.getBottomRight(), false));
	g.fillPath(trace);
	if (db > feel::MIN_DB)
	{
		const auto px = x(std::min(db, 0.0f)), py = y(ear.effort(peak, tint));
		g.setColour(cyan);
		g.drawLine(px, plot.getBottom(), px, py, 1.5f);
		g.fillEllipse(px - 5.0f, py - 5.0f, 10.0f, 10.0f);
	}
}
