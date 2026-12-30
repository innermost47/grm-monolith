// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/bodies/ResponseView.h"
#include <cmath>
#include "core/tuning/Tuning.h"
#include "light/ScreenColour.h"
#include "models/window/ui.hpp"

using instrument::BodyResponse;

namespace
{
	constexpr double FROM_HZ = 60.0, TO_HZ = 12000.0;
	constexpr float TOP_DB = 12.0f, BOTTOM_DB = -48.0f; // for 1 Pa
	constexpr double MARKS[] = {100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0};
	constexpr int MARK_HEIGHT = 16;
	constexpr double REACH = 1.0 / 8.0; // octaves, to the peak the mouse finds
	constexpr float DIMMEST = 0.02f;
}

ResponseView::ResponseView(UiContext &context, int m) : ui(context), module(m), figure(context, m)
{
	setName("Body response");
	setTooltip("What the body sends for the same push, pitch by pitch. A partial on a peak rings out, one in a hollow stays in the string.");
	ui.frames.add(this);
}

ResponseView::~ResponseView() { ui.frames.remove(this); }

float ResponseView::xOf(double hz) const { return field.getX() + field.getWidth() * static_cast<float>(std::log(hz / FROM_HZ) / std::log(TO_HZ / FROM_HZ)); }

double ResponseView::hzAt(float x) const { return FROM_HZ * std::pow(TO_HZ / FROM_HZ, static_cast<double>((x - field.getX()) / field.getWidth())); }

float ResponseView::yOf(double pressure) const
{
	const float db = juce::jlimit(BOTTOM_DB, TOP_DB, static_cast<float>(juce::Decibels::gainToDecibels(pressure, static_cast<double>(BOTTOM_DB))));
	return field.getBottom() - field.getHeight() * (db - BOTTOM_DB) / (TOP_DB - BOTTOM_DB);
}

void ResponseView::frame(double)
{
	if (!isShowing())
		return;
	const bool drawn = figure.refresh();
	if (drawn)
		draw();
	const bool shines = ui.light[module].loudness > 0.0f;
	if (drawn || shines || lit)
		repaint();
	lit = shines;
}

void ResponseView::resized()
{
	field = getLocalBounds().toFloat().reduced(12.0f, 8.0f).withTrimmedBottom(static_cast<float>(MARK_HEIGHT));
	draw();
}

void ResponseView::draw()
{
	curve.clear();
	under.clear();
	if (figure.get() == nullptr || field.isEmpty())
		return;
	const auto &response = figure.get()->response;
	const auto at = [&](double point) { return juce::Point<float>(xOf(BodyResponse::hzOf(point)), yOf(response.at(BodyResponse::hzOf(point)))); };
	const double last = BodyResponse::pointOf(TO_HZ);
	double point = BodyResponse::pointOf(FROM_HZ);
	curve.startNewSubPath(at(point));
	for (point = std::ceil(point); point < last; point += 1.0)
		curve.lineTo(at(point));
	curve.lineTo(at(last));
	under = curve;
	under.lineTo(field.getBottomRight());
	under.lineTo(field.getBottomLeft());
	under.closeSubPath();
}

void ResponseView::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto ink = ui::moduleColour(module);
	g.setColour(ui::moduleWell(module));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 14.0f);
	g.setFont(juce::FontOptions(ui::Typography{}.small));
	for (const double hz : MARKS)
	{
		const float x = xOf(hz);
		g.setColour(juce::Colour(p.warmWhite).withAlpha(0.08f));
		g.fillRect(juce::Rectangle<float>(1.0f, field.getHeight()).withPosition(x, field.getY()));
		g.setColour(juce::Colour(p.warmWhite).withAlpha(0.6f));
		g.drawText(hz < 1000.0 ? juce::String(juce::roundToInt(hz)) : juce::String(juce::roundToInt(hz / 1000.0)) + "k",
				   juce::Rectangle<float>(48.0f, static_cast<float>(MARK_HEIGHT)).withCentre({x, field.getBottom() + 0.5f * static_cast<float>(MARK_HEIGHT) + 2.0f}), juce::Justification::centred);
	}
	if (figure.get() == nullptr)
		return;
	g.setGradientFill(juce::ColourGradient::vertical(ink.withAlpha(0.34f), field.getY(), ink.withAlpha(0.02f), field.getBottom()));
	g.fillPath(under);
	const auto &response = figure.get()->response;
	const auto &light = ui.light[module];
	for (std::size_t i = 0; i < light.level.size(); ++i)
	{
		const float level = light.level[i];
		const double hz = light.hz[i];
		if (level < DIMMEST || hz < FROM_HZ || hz > TO_HZ)
			continue;
		const juce::Point<float> at(xOf(hz), yOf(response.at(hz)));
		const auto colour = instrument::light::screenColour(instrument::light::PitchColour::of(hz));
		g.setColour(colour.withAlpha(0.75f * level));
		g.fillRect(juce::Rectangle<float>(at.x - 0.75f, at.y, 1.5f, field.getBottom() - at.y));
		g.setColour(colour.withAlpha(juce::jmin(1.0f, 0.35f + level)));
		const float size = 3.0f + 7.0f * level;
		g.fillEllipse(juce::Rectangle<float>(size, size).withCentre(at));
	}
	g.setColour(ink);
	g.strokePath(curve, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved));
	if (pointed <= 0.0)
		return;
	const juce::Point<float> at(xOf(pointed), yOf(response.at(pointed)));
	g.setColour(juce::Colour(p.warmWhite));
	g.drawEllipse(juce::Rectangle<float>(9.0f, 9.0f).withCentre(at), 1.6f);
	const auto text = juce::String(instrument::Tuning::noteName(juce::roundToInt(instrument::Tuning::noteOf(pointed)))) + ", " + juce::String(juce::roundToInt(pointed)) + " Hz";
	auto label = juce::Rectangle<float>(110.0f, 18.0f).withCentre(at.translated(at.x < getWidth() - 130.0f ? 68.0f : -68.0f, 0.0f));
	label = label.constrainedWithin(getLocalBounds().toFloat().reduced(4.0f));
	g.drawText(text, label, at.x < getWidth() - 130.0f ? juce::Justification::centredLeft : juce::Justification::centredRight);
}

void ResponseView::mouseMove(const juce::MouseEvent &e)
{
	double found = 0.0;
	if (figure.get() != nullptr && field.contains(e.position))
	{
		const auto &pressure = figure.get()->response.pressure;
		const double middle = BodyResponse::pointOf(hzAt(e.position.x)), reach = REACH * BodyResponse::PER_OCTAVE;
		int best = -1;
		for (int p = juce::jmax(1, juce::roundToInt(middle - reach)); p <= juce::jmin(BodyResponse::POINTS - 2, juce::roundToInt(middle + reach)); ++p)
			if (pressure[p] >= pressure[p - 1] && pressure[p] >= pressure[p + 1] && (best < 0 || pressure[p] > pressure[best]))
				best = p;
		found = best < 0 ? 0.0 : BodyResponse::hzOf(best);
	}
	if (std::exchange(pointed, found) != found)
		repaint();
}

void ResponseView::mouseExit(const juce::MouseEvent &)
{
	if (std::exchange(pointed, 0.0) != 0.0)
		repaint();
}
