// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "Fader.h"

namespace
{
	constexpr float GAP = 3.0f, MARK = 3.0f;
	constexpr float GROOVE = 5.0f, CAP_HEIGHT = 13.0f;
	constexpr float CAP_SHARE = 0.36f, BAR_SHARE = 0.115f, WIDEST = 105.0f; // of the width; the marks have what is left
	constexpr float DASHES_FROM = 90.0f; // px
	constexpr float LABEL_HEIGHT = 15.0f;
	constexpr double WARM_DB = -6.0; // from here the meter warms up
}

Fader::Fader(UiContext &context, const juce::String &parameterId, juce::Colour colour, Peaks peaks)
	: ParamControl(context, parameterId, colour), read(std::move(peaks)), decibels(parameter.getLabel() == "dB"),
	  scale{decibels ? static_cast<double>(parameter.getNormalisableRange().end) : 0.0}, link(context.state, parameterId, slider)
{
	slider.setName(parameterId);
	slider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
	slider.setAlpha(0.0f);
	slider.setSliderSnapsToMousePosition(false); // a click never makes the level jump
	slider.setPopupDisplayEnabled(true, false, nullptr);
	// The parameter keeps its own law for the host; the hand moves along the decibels.
	const auto range = parameter.getNormalisableRange();
	slider.setNormalisableRange({range.start, range.end,
		[this](double low, double high, double share) { return juce::jlimit(low, high, decibels ? scale.dbAt(share) : scale.gainAt(share)); },
		[this](double, double, double value) { return decibels ? scale.shareOfDb(value) : scale.shareOfGain(value); }});
	slider.textFromValueFunction = [this](double value)
	{
		const double db = decibels ? value : juce::Decibels::gainToDecibels(value, instrument::FaderScale::SILENCE_DB);
		return db <= instrument::FaderScale::SILENCE_DB ? juce::String("Silent") : juce::String(db, 1) + " dB";
	};
	slider.updateText();
	slider.setDoubleClickReturnValue(true, parameter.convertFrom0to1(parameter.getDefaultValue()));
	slider.onValueChange = [this] { repaint(); };
	addAndMakeVisible(slider);
	adopt(slider);
}

void Fader::resized()
{
	slider.setSliderStyle(standing() ? juce::Slider::LinearVertical : juce::Slider::LinearHorizontal);
	slider.setBounds(getLocalBounds());
	const auto along = travel();
	slider.setMouseDragSensitivity(juce::jmax(1, juce::roundToInt(standing() ? along.getHeight() : along.getWidth()))); // the cap stays under the hand
}

float Fader::share() const { return static_cast<float>(decibels ? scale.shareOfDb(slider.getValue()) : scale.shareOfGain(slider.getValue())); }

juce::Rectangle<float> Fader::travel() const
{
	auto area = getLocalBounds().toFloat();
	return standing() ? area.withSizeKeepingCentre(juce::jmin(WIDEST, area.getWidth()), area.getHeight()).reduced(0.0f, CAP_HEIGHT / 2.0f + 1.0f) : area.reduced(MARK / 2.0f, 0.0f);
}

void Fader::frame(double elapsed)
{
	ParamControl::frame(elapsed);
	if (!isShowing())
		return;
	const auto peaks = read();
	const auto along = travel();
	const float step = 0.4f / juce::jmax(1.0f, standing() ? along.getHeight() : along.getWidth());
	bool moved = false;
	for (std::size_t side = 0; side < sides.size(); ++side)
		moved |= sides[side].advance(static_cast<float>(scale.shareOfGain(peaks[side])), elapsed, step);
	const bool hot = juce::jmax(peaks[0], peaks[1]) >= ui::CLIP_FROM;
	if (moved || std::exchange(clips, hot) != hot)
		repaint();
}

juce::Colour Fader::capColour() const
{
	const auto &p = ui::palette();
	return isBeingLearned() ? juce::Colour(p.amber) : juce::Colour(p.warmWhite).withMultipliedAlpha(isEnabled() ? 1.0f : 0.4f);
}

void Fader::paint(juce::Graphics &g) { standing() ? paintStanding(g) : paintLying(g); }

void Fader::paintStanding(juce::Graphics &g) const
{
	const auto &p = ui::palette();
	auto area = travel();
	const auto heightOf = [&area](double share) { return area.getBottom() - static_cast<float>(share) * area.getHeight(); };
	const float capWidth = area.getWidth() * CAP_SHARE, barWidth = std::round(area.getWidth() * BAR_SHARE), gap = barWidth > 9.0f ? GAP : 2.0f;
	const auto groove = area.withWidth(capWidth).withSizeKeepingCentre(GROOVE, area.getHeight());
	g.setColour(juce::Colour(p.obsidian));
	g.fillRoundedRectangle(groove, GROOVE / 2.0f);

	const float left = area.getX() + capWidth, right = area.getRight() - 2.0f * barWidth - gap;
	const bool dashes = area.getWidth() >= DASHES_FROM;
	g.setFont(juce::FontOptions(ui::Typography{}.small));
	float free = area.getY() - LABEL_HEIGHT;
	for (const int db : instrument::FaderScale::MARKS)
	{
		if (db > scale.topDb)
			continue;
		const float y = heightOf(scale.shareOfDb(db));
		if (y - free < LABEL_HEIGHT)
			continue;
		free = y;
		if (dashes)
		{
			g.setColour(juce::Colour(p.mediumGrey).withAlpha(0.5f));
			g.fillRect(left + 4.0f, y - 0.5f, 5.0f, 1.0f);
			g.fillRect(right - 9.0f, y - 0.5f, 5.0f, 1.0f);
		}
		g.setColour(juce::Colour(p.mediumGrey));
		g.drawText(juce::String(std::abs(db)), juce::Rectangle<float>(left, y - 8.0f, right - left, 16.0f), juce::Justification::centred);
	}

	const float warm = heightOf(scale.shareOfDb(WARM_DB));
	for (std::size_t side = 0; side < sides.size(); ++side)
	{
		const juce::Rectangle<float> bar(right + static_cast<float>(side) * (barWidth + gap), area.getY(), barWidth, area.getHeight());
		g.setColour(juce::Colour(p.obsidian));
		g.fillRoundedRectangle(bar, 3.0f);
		const float top = heightOf(sides[side].level);
		if (sides[side].level > 0.0f)
		{
			g.setColour(accent);
			g.fillRoundedRectangle(bar.withTop(juce::jmax(top, juce::jmin(warm, bar.getBottom()))), 3.0f);
			if (top < warm)
			{
				g.setColour(juce::Colour(clips ? p.terracottaLight : p.amber));
				g.fillRect(bar.withTop(top).withBottom(warm));
			}
		}
		if (sides[side].held > 0.01f)
		{
			g.setColour(juce::Colour(p.warmWhite).withAlpha(0.85f));
			g.fillRect(bar.withTop(heightOf(sides[side].held)).withHeight(2.0f));
		}
	}

	const auto cap = juce::Rectangle<float>(capWidth, CAP_HEIGHT).withCentre({groove.getCentreX(), heightOf(share())});
	g.setColour(capColour());
	g.fillRoundedRectangle(cap, 4.0f);
	g.setColour(juce::Colour(p.obsidian));
	g.fillRect(cap.withSizeKeepingCentre(cap.getWidth() * 0.65f, 1.5f));
}

void Fader::paintLying(juce::Graphics &g) const
{
	const auto &p = ui::palette();
	const auto area = getLocalBounds().toFloat();
	const float height = (area.getHeight() - GAP) / 2.0f;
	for (std::size_t side = 0; side < sides.size(); ++side)
	{
		const juce::Rectangle<float> bar(area.getX(), area.getY() + static_cast<float>(side) * (height + GAP), area.getWidth(), height);
		g.setColour(juce::Colour(p.obsidian));
		g.fillRoundedRectangle(bar, 3.0f);
		if (sides[side].level > 0.0f)
		{
			g.setColour(clips ? juce::Colour(p.terracottaLight) : accent);
			g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * sides[side].level), 3.0f);
		}
	}
	const auto along = travel();
	const float x = along.getX() + along.getWidth() * share();
	g.setColour(capColour());
	g.fillRoundedRectangle(x - MARK / 2.0f, area.getY() - 1.0f, MARK, area.getHeight() + 2.0f, 1.5f);
}
