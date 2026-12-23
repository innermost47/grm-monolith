// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "Desk.h"
#include "../PluginProcessor.h"
#include "../models/ui.hpp"
#include "../style/Textures.h"
#include "FocusPage.h"
#include "GesturesPage.h"
#include "LookPage.h"
#include "OverviewPage.h"
#include "RoomPage.h"

namespace
{
	constexpr int MARGIN = 12, GAP = 10, TOP = 64;
	constexpr int ROOMY_PAGE = 470; // px: under this height, what is docked makes itself small
	constexpr int LEAST_PAGE = 250; // px: a view can be read down to this height
	constexpr int GRIP = 16;		// px
	constexpr const char *ENTER_TIP = "Enter full screen (F11)", *LEAVE_TIP = "Return to window (Esc or F11)";
}

Desk::Desk(UiContext &context, ProjectFlow *flow, std::function<void()> fullScreen)
	: ui(context), host(context.processor.isHostDriven()), transport(context), project(context, flow),
	  presetBar(context.processor.getPresetManager(), context.processor.edits(), !host, [&context](std::unique_ptr<Modal> shown) { context.present(std::move(shown)); }),
	  fullScreenButton(ui::IconId::enterFullscreen, ENTER_TIP, IconButton::Behaviour::momentary, ui::IconId::leaveFullscreen),
	  rail(context), tuning(context), sequencer(context), mixer(context), keyboard(context)
{
	setName("Desk");
	for (auto *part : std::initializer_list<juce::Component *>{&transport, &project, &presetBar, &rail, &tuning})
		addAndMakeVisible(part);
	for (auto *dock : std::initializer_list<juce::Component *>{&sequencer, &mixer, &keyboard})
		addChildComponent(dock);
	fullScreenButton.setName("Full screen");
	fullScreenButton.onClick = std::move(fullScreen);
	if (!host)
		addAndMakeVisible(fullScreenButton);
	transport.onUndone = [this] { undone(); };
	rail.onDocks = [this] { resized(); };
	sequencer.onHeightChange = [this] { resized(); };
	edge.onTake = [this]
	{
		taken = sequencer.getHeight();
		chosenBefore = sequencer.chosenHeight().load();
	};
	edge.onPull = [this](int up) { pullSequencer(up); };
	edge.onDoubleClick = [this]
	{
		ui.view.phraseWhole.store(false);
		sequencer.chosenHeight().store(0);
		resized();
	};
	addChildComponent(edge);
	refreshPlaces();
}

void Desk::makePage()
{
	using instrument::MainView;
	page.reset();
	switch (ui.view.shown())
	{
	case MainView::Focus: page = std::make_unique<FocusPage>(ui); break;
	case MainView::Gestures: page = std::make_unique<GesturesPage>(ui); break;
	case MainView::Room: page = std::make_unique<RoomPage>(ui); break;
	case MainView::Look: page = std::make_unique<LookPage>(ui); break;
	default: page = std::make_unique<OverviewPage>(ui); break;
	}
	addAndMakeVisible(*page);
	page->toBack();
}

void Desk::show(instrument::MainView view, int module)
{
	if (module >= 0)
		ui.view.module.store(module);
	ui.view.view.store(static_cast<int>(view));
	ui.view.phraseWhole.store(false); // it stands where the view would show
	refreshPlaces();
}

void Desk::refreshPlaces()
{
	rail.refresh();
	if (std::exchange(shownView, ui.view.view.load()) != ui.view.view.load())
		makePage();
	resized();
}

void Desk::followSession()
{
	if (shownView != ui.view.view.load())
		refreshPlaces();
}

void Desk::touched(const juce::String &parameterId) { sequencer.touched(parameterId); }

void Desk::undone() { sequencer.patternChanged(); }

bool Desk::setFullScreen(bool on)
{
	if (fullScreenButton.getToggleState() == on)
		return false;
	fullScreenButton.setToggleState(on, juce::dontSendNotification);
	fullScreenButton.setTooltip(on ? LEAVE_TIP : ENTER_TIP);
	fullScreenButton.setTitle(on ? LEAVE_TIP : ENTER_TIP);
	return true;
}

void Desk::paint(juce::Graphics &g)
{
	g.fillAll(juce::Colour(ui::palette().obsidian));
	Textures::lay(g, Textures::getInstance().wood());
}

int Desk::sequencerHeight() const
{
	if (sequencer.takesAll())
		return shared;
	if (const int chosen = sequencer.chosenHeight().load(); chosen > 0)
		return juce::jlimit(sequencer.leastHeight(), juce::jmax(sequencer.leastHeight(), shared - GAP - LEAST_PAGE), chosen);
	return sequencer.preferredHeight(shared - GAP - sequencer.preferredHeight(false) < ROOMY_PAGE);
}

void Desk::pullSequencer(int up)
{
	const int wanted = taken + up, most = shared - GAP - LEAST_PAGE;
	const bool all = sequencer.holdsPhrase() && wanted > most + LEAST_PAGE / 2; // half of what is left of the view: a phrase takes it
	ui.view.phraseWhole.store(all);
	sequencer.chosenHeight().store(all ? chosenBefore : juce::jlimit(sequencer.leastHeight(), juce::jmax(sequencer.leastHeight(), most), wanted));
	resized();
}

void Desk::resized()
{
	auto area = getLocalBounds().reduced(MARGIN, 0).withTrimmedBottom(MARGIN);
	auto top = area.removeFromTop(TOP);
	project.setBounds(top.removeFromLeft(172));
	if (fullScreenButton.isVisible())
	{
		fullScreenButton.setBounds(top.removeFromRight(38).withSizeKeepingCentre(38, 38));
		top.removeFromRight(8);
	}
	presetBar.setBounds(top.removeFromRight(360).withSizeKeepingCentre(360, 46));
	top.removeFromLeft(GAP);
	transport.setBounds(top);
	rail.setBounds(area.removeFromLeft(NavRail::WIDTH));
	area.removeFromLeft(GAP);
	tuning.setBounds(area.removeFromRight(TuningColumn::WIDTH));
	area.removeFromRight(GAP);

	const bool steps = ui.view.sequencer.load(), levels = ui.view.mixer.load(), keys = ui.view.keyboard.load();
	const int mixerHeight = MixerDock::preferredHeight(static_cast<int>(steps) + static_cast<int>(levels) + static_cast<int>(keys));
	const auto dock = [&area](juce::Component &part, bool shown, int height)
	{
		part.setVisible(shown);
		if (!shown)
			return;
		part.setBounds(area.removeFromBottom(height));
		area.removeFromBottom(GAP);
	};
	dock(keyboard, keys, KeyboardDock::preferredHeight());
	dock(mixer, levels, mixerHeight);
	shared = area.getHeight();
	const int height = sequencerHeight();
	dock(sequencer, steps, height);
	edge.setVisible(steps);
	edge.setBounds(sequencer.getBounds().withHeight(GRIP).translated(0, -(GRIP + GAP) / 2));
	if (page)
	{
		page->setVisible(!steps || height < shared);
		page->setBounds(area);
	}
}
