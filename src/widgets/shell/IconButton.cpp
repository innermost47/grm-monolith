// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/shell/IconButton.h"
#include "PluginEditor.h"

namespace
{
	constexpr double FLASH_SECONDS = 0.18, FADE_SECONDS = 0.12;
}

IconButton::IconButton(ui::IconId iconToShow, const juce::String& tooltip, Behaviour behaviour,
	std::optional<ui::IconId> iconToShowWhenOn)
	: juce::Button(tooltip), icon(iconToShow), iconWhenOn(iconToShowWhenOn)
{
	jassert(tooltip.isNotEmpty());
	setTooltip(tooltip);
	setClickingTogglesState(behaviour == Behaviour::toggle);
}

IconButton::~IconButton()
{
	if (clock)
		clock->remove(this);
}

void IconButton::watchStrikes(FrameClock &frames, const std::atomic<unsigned> &counter)
{
	strikes = &counter;
	seen = counter.load(std::memory_order_relaxed);
	clock = &frames;
	clock->add(this);
}

void IconButton::clicked()
{
	// Toggle and pending states have their own indication, including the stop side of a latch.
	if (getClickingTogglesState() || getToggleState() || waiting || iconWhenOn)
		return;
	if (clock)
		flash(*clock);
	else if (auto *editor = findParentComponentOfClass<GrmMonolithPluginEditor>())
		flash(editor->shared().frames);
}

void IconButton::flash(FrameClock &frames)
{
	if (!clock)
	{
		clock = &frames;
		clock->add(this);
	}
	remaining = FLASH_SECONDS;
	repaint();
}

float IconButton::flashLevel() const
{
	return waiting || getToggleState() || !isEnabled() ? 0.0f : static_cast<float>(juce::jmin(1.0, remaining / FADE_SECONDS));
}

void IconButton::frame(double elapsedSeconds)
{
	if (strikes)
	{
		const auto latest = strikes->load(std::memory_order_relaxed);
		if (std::exchange(seen, latest) != latest && isShowing() && isEnabled() && !getToggleState())
			return flash(*clock);
	}
	if (remaining <= 0.0)
		return;
	remaining = isShowing() && !getToggleState() ? juce::jmax(0.0, remaining - elapsedSeconds) : 0.0;
	repaint();
	if (!strikes && remaining == 0.0)
		std::exchange(clock, nullptr)->remove(this);
}

IconId IconButton::getShownIcon() const
{
	return getToggleState() != waiting && iconWhenOn.has_value() ? *iconWhenOn : icon;
}

void IconButton::setWaiting(bool isWaiting, bool nowLit)
{
	if ((std::exchange(waiting, isWaiting) != isWaiting) | (std::exchange(lit, nowLit) != nowLit))
		repaint();
}

juce::String IconButton::getTooltip() { return juce::Button::getTooltip() + (moreTip ? moreTip() : juce::String()); }

void IconButton::mouseDown(const juce::MouseEvent &e)
{
	inMenu = onMenu != nullptr && e.mods.isPopupMenu();
	if (inMenu)
		onMenu();
	else
		juce::Button::mouseDown(e);
}

void IconButton::mouseDrag(const juce::MouseEvent &e)
{
	if (!inMenu)
		juce::Button::mouseDrag(e);
}

void IconButton::mouseUp(const juce::MouseEvent &e)
{
	if (!std::exchange(inMenu, false))
		juce::Button::mouseUp(e);
}

void IconButton::paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
	if (auto* methods = dynamic_cast<LookAndFeelMethods*>(&getLookAndFeel()))
		methods->drawIconButton(g, *this, shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
}
