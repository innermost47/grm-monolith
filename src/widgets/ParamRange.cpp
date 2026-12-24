// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ParamRange.h"
#include <utility>
#include "../models/ui.hpp"

namespace
{
	constexpr float WIDEST = 24.0f, ROUND = 6.0f, EDGE = 4.0f, HANDLE = 3.0f, NOW = 2.0f; // px
}

ParamRange::ParamRange(UiContext &context, const juce::String &lowId, const juce::String &highId, juce::Colour colour)
	: ui(context), accent(colour), low(context, lowId, colour), high(context, highId, colour)
{
	setName(highId + "_range");
	low.bound = [this](double wanted) { return juce::jmin(wanted, high.value()); };
	low.isNearest = [this](int y) { return static_cast<float>(y) > 0.5f * (heightOf(state().low) + heightOf(high.value())); };
	addAndMakeVisible(high);
	addAndMakeVisible(low); // over it, and lets it have what is nearer to it
	ui.frames.add(this);
}

ParamRange::~ParamRange() { ui.frames.remove(this); }

void ParamRange::useLow(bool used)
{
	if (low.isVisible() == used)
		return;
	low.setVisible(used);
	repaint();
}

RangeView ParamRange::state() const
{
	const auto now = mover && isEnabled() ? mover() : std::nullopt;
	return {low.isVisible() ? juce::jmin(low.value(), high.value()) : 0.0, high.value(), now ? static_cast<double>(*now) : -1.0, low.asks(), high.asks()};
}

void ParamRange::frame(double)
{
	if (isShowing())
		if (const auto now = state(); std::exchange(drawn, now) != now)
			repaint();
}

juce::Rectangle<float> ParamRange::column() const
{
	const auto area = getLocalBounds().toFloat();
	return area.withSizeKeepingCentre(juce::jmin(WIDEST, area.getWidth()), area.getHeight());
}

float ParamRange::heightOf(double value) const
{
	const auto along = column().reduced(0.0f, EDGE);
	return along.getBottom() - static_cast<float>(value) * along.getHeight();
}

void ParamRange::resized()
{
	low.setBounds(getLocalBounds());
	high.setBounds(getLocalBounds());
}

void ParamRange::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto shown = state();
	const float faint = isEnabled() ? 1.0f : 0.35f;
	const auto area = column();
	juce::Path pill;
	pill.addRoundedRectangle(area, ROUND);
	g.setColour(juce::Colour(p.darkGrey).withMultipliedAlpha(0.6f * faint));
	g.fillPath(pill);
	{
		const juce::Graphics::ScopedSaveState whole(g);
		g.reduceClipRegion(pill);
		const float top = heightOf(shown.high), foot = low.isVisible() ? heightOf(shown.low) : area.getBottom();
		g.setColour(accent.withMultipliedAlpha(0.6f * faint));
		g.fillRect(area.withTop(top).withBottom(foot));
		const auto end = [&](float y, bool asks)
		{
			g.setColour(juce::Colour(asks ? p.amber : p.warmWhite).withMultipliedAlpha(faint));
			g.fillRect(area.withY(y - HANDLE / 2.0f).withHeight(HANDLE));
		};
		if (low.isVisible())
			end(foot, shown.lowAsks);
		end(top, shown.highAsks);
	}
	if (shown.now >= 0.0)
	{
		g.setColour(juce::Colour(p.gold));
		g.fillRoundedRectangle(getLocalBounds().toFloat().withY(heightOf(shown.now) - NOW / 2.0f).withHeight(NOW), NOW / 2.0f);
	}
}
