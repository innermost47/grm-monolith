// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/ModuleTabs.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"
#include "widgets/modules/InstrumentName.h"

class ModuleTabs::Tab final : public juce::Button
{
public:
	Tab(UiContext &context, int m, bool whole) : juce::Button(instrument::MODULE_NAMES[m]), module(m)
	{
		setMouseCursor(juce::MouseCursor::PointingHandCursor);
		if (!whole)
			return;
		name = std::make_unique<InstrumentName>(context, m);
		name->setJustificationType(juce::Justification::centred);
		name->setInterceptsMouseClicks(false, true); // the click is the tab's, but in the text it writes
		addAndMakeVisible(*name);
		buttonStateChanged();
	}
	juce::String getTooltip() override { return name ? name->getTooltip() : juce::Button::getTooltip(); }
	void mouseDoubleClick(const juce::MouseEvent &) override
	{
		if (name)
			name->edit();
	}

private:
	void buttonStateChanged() override
	{
		if (name)
			name->setInk(getToggleState() ? juce::Colour(ui::palette().obsidian) : ui::moduleInk(module));
	}
	juce::Rectangle<int> text() const { return getLocalBounds().reduced(4, 4); }
	void resized() override
	{
		if (name)
			name->setBounds(text().withTrimmedTop(text().getHeight() / 2 + 1));
	}
	void paintButton(juce::Graphics &g, bool over, bool) override
	{
		const bool on = getToggleState();
		const auto &p = ui::palette();
		g.setColour(on ? ui::moduleColour(module) : juce::Colour(p.charcoalLight).brighter(over ? 0.1f : 0.0f));
		g.fillRoundedRectangle(getLocalBounds().toFloat(), juce::jmin(14.0f, 0.35f * getHeight()));
		g.setColour(on ? juce::Colour(p.obsidian) : ui::moduleInk(module));
		g.setFont(juce::FontOptions(ui::Typography{}.subtitle, juce::Font::bold));
		if (name)
			g.drawText(getName(), text().withHeight(text().getHeight() / 2 + 1), juce::Justification::centred);
		else
			g.drawText(getName().substring(0, 1), getLocalBounds(), juce::Justification::centred);
	}
	const int module;
	std::unique_ptr<InstrumentName> name; // none: the letter of the module
};

ModuleTabs::ModuleTabs(UiContext &context, Size wanted, Of theirs) : ui(context), size(wanted), whose(theirs)
{
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		tabs.push_back(std::make_unique<Tab>(ui, m, size == Size::Names));
		tabs.back()->onClick = [this, m]
		{
			if (onPick)
				onPick();
			if (whose == Of::Views)
				return ui.view.module.store(m);
			ui.view.oneTrack.store(true); // a roll that was opened from every track may give way to steps: still one track
			ui.view.chooseTrack(m);
			frame(0.0);
		};
		addAndMakeVisible(*tabs.back());
	}
	ui.frames.add(this);
}

ModuleTabs::~ModuleTabs() { ui.frames.remove(this); }

void ModuleTabs::frame(double)
{
	if (!isShowing())
		return;
	if (size != Size::Names && std::exchange(names, ui.modules.version()) != ui.modules.version())
		for (int m = 0; m < static_cast<int>(tabs.size()); ++m)
			tabs[static_cast<std::size_t>(m)]->setTooltip(juce::String(instrument::MODULE_NAMES[m]) + ": " + ui.modules.nameOf(m));
	const int now = chosen();
	if (std::exchange(shown, now) == now)
		return;
	for (int m = 0; m < static_cast<int>(tabs.size()); ++m)
		tabs[static_cast<std::size_t>(m)]->setToggleState(m == now, juce::dontSendNotification);
	if (onChoose && now >= 0)
		onChoose(now);
}

int ModuleTabs::columns() const { return size == Size::Letters ? 2 : static_cast<int>(tabs.size()); }

int ModuleTabs::rows() const { return (static_cast<int>(tabs.size()) + columns() - 1) / columns(); }

int ModuleTabs::preferredHeight() const
{
	constexpr int LETTER = 30;
	return size == Size::Names ? HEIGHT : LETTER * rows();
}

void ModuleTabs::resized()
{
	const int across = columns(), down = rows(), gap = size == Size::Names ? 3 : 2;
	for (int m = 0; m < static_cast<int>(tabs.size()); ++m)
	{
		const int column = m % across, row = m / across;
		tabs[static_cast<std::size_t>(m)]->setBounds(juce::Rectangle<int>::leftTopRightBottom(getWidth() * column / across, getHeight() * row / down, getWidth() * (column + 1) / across, getHeight() * (row + 1) / down).reduced(gap, down > 1 ? gap : 0));
	}
}
