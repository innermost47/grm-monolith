// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/shell/Desk.h"
#include "PluginProcessor.h"
#include "models/window/ui.hpp"
#include "widgets/modules/FocusPage.h"
#include "widgets/gestures/GesturesPage.h"
#include "widgets/feel/FeelPage.h"
#include "widgets/projects/LookPage.h"
#include "widgets/modules/OverviewPage.h"
#include "widgets/recording/TakePage.h"
#include "widgets/room/RoomPage.h"

namespace
{
	constexpr int MARGIN = 12, GAP = 10, TOP = 64;
	constexpr int LEAST_PAGE = 250; // px: a view can be read down to this height
	constexpr int GRIP = 16;		// px
	constexpr const char *ENTER_TIP = "Enter full screen (F11)", *LEAVE_TIP = "Return to window (F11)";
}

Desk::Desk(UiContext &context, ProjectFlow *flow, std::function<void()> fullScreen)
	: ui(context), host(context.processor.isHostDriven()), transport(context), project(context, flow),
	  presetBar(context),
	  fullScreenButton(ui::IconId::enterFullscreen, ENTER_TIP, IconButton::Behaviour::momentary, ui::IconId::leaveFullscreen),
	  rail(context), tuning(context), sequencer(context), mixer(context), keyboard(context)
{
	setName("Desk");
	for (auto *part : std::initializer_list<juce::Component *>{&transport, &project, &presetBar, &rail, &tuning})
		addAndMakeVisible(part);
	for (auto *panel : panels)
		addChildComponent(panel);
	for (auto *panel : panels) // over them
	{
		auto &edge = panel->getEdge();
		edge.onTake = [this, panel] { take(*panel); };
		edge.onPull = [this, panel](int up) { pull(*panel, up); };
		edge.onDoubleClick = [this, panel]
		{
			if (panel == &sequencer)
				ui.view.phraseWhole.store(false);
			panel->chosenHeight().store(0);
			resized();
		};
		addChildComponent(edge);
	}
	fullScreenButton.setName("Full screen");
	fullScreenButton.onClick = std::move(fullScreen);
	if (!host)
		addAndMakeVisible(fullScreenButton);
	transport.onUndone = [this] { undone(); };
	rail.onDocks = [this] { followMapping(); };
	sequencer.onHeightChange = [this] { resized(); };
	refreshPlaces();
}

void Desk::makePage()
{
	using instrument::MainView;
	page.reset();
	taking = editsTake();
	if (taking)
	{
		auto &editing = ui.processor.standalone()->editing;
		auto editor = std::make_unique<TakePage>(ui, editing);
		editor->onClose = [&editing] { editing.close(); }; // the view comes back with the next picture
		page = std::move(editor);
	}
	else switch (ui.view.shown())
	{
	case MainView::Focus: page = std::make_unique<FocusPage>(ui); break;
	case MainView::Gestures: page = std::make_unique<GesturesPage>(ui); break;
	case MainView::Feel: page = std::make_unique<FeelPage>(ui); break;
	case MainView::Room: page = std::make_unique<RoomPage>(ui); break;
	case MainView::Look: page = std::make_unique<LookPage>(ui); break;
	default: page = std::make_unique<OverviewPage>(ui); break;
	}
	addAndMakeVisible(*page);
	page->toBack();
}

bool Desk::editsTake() const
{
	const auto *alone = ui.processor.standalone();
	return alone != nullptr && alone->editing.isOpen();
}

void Desk::show(instrument::MainView view, int module)
{
	if (editsTake())
		ui.processor.standalone()->editing.close();
	if (module >= 0)
		ui.view.module.store(module);
	ui.view.view.store(static_cast<int>(view));
	ui.view.phraseWhole.store(false); // it stands where the view would show
	refreshPlaces();
}

void Desk::refreshPlaces()
{
	rail.refresh();
	const auto revision = ui.view.restored.load();
	const auto view = ui.view.view.load();
	const bool changed = std::exchange(restored, revision) != revision;
	if (std::exchange(shownView, view) != view || changed || taking != editsTake())
		makePage();
	resized();
}

void Desk::followTake()
{
	auto *alone = ui.processor.standalone();
	if (alone == nullptr)
		return;
	auto &editing = alone->editing;
	editing.settle();
	const auto folder = alone->recorder.folder();
	if (ui.view.takeReturns.exchange(false))
	{
		const auto name = juce::String::fromUTF8(ui.view.openTake().c_str());
		const auto take = name.isEmpty() ? juce::File() : folder.getChildFile(name);
		if (!take.isAChildOf(folder) || !take.existsAsFile() || !editing.open(take)) // a project from elsewhere opens nothing else
			editing.close();
	}
	// Without the way to the folder, which says who the artist is and where: a project can be given away.
	const auto &take = editing.file();
	ui.view.openTake(editing.isOpen() && take.isAChildOf(folder) ? take.getRelativePathFrom(folder).replaceCharacter('\\', '/').toStdString() : std::string());
}

void Desk::followMapping()
{
	const bool wanted = ui.view.mapping.load();
	if (wanted != (mapping != nullptr))
	{
		if (wanted)
		{
			mapping = std::make_unique<MappingPanel>(ui);
			veil = std::make_unique<MappingVeil>(ui, *this);
			mapping->onClose = [this] { ui.view.mapping.store(false); }; // it goes with the next picture
			mapping->onPoint = [this](const auto &target) { veil->point(target); };
			veil->onPick = [this](const auto &target) { mapping->reveal(target); };
			addAndMakeVisible(*mapping);
			addAndMakeVisible(*veil);
		}
		else
		{
			veil.reset();
			mapping->setVisible(false);
			retiredMapping = std::move(mapping); // a menu of its own may still speak to it
		}
		rail.refresh();
	}
	resized();
}

void Desk::follow(double elapsed)
{
	retiredMapping.reset();
	if (ui.view.mapping.load() != (mapping != nullptr))
		followMapping();
	if (mapping == nullptr)
		return;
	mapping->follow(elapsed);
	veil->follow();
}

void Desk::followSession()
{
	followTake();
	if (shownView != ui.view.view.load() || restored != ui.view.restored.load() || taking != editsTake())
		refreshPlaces();
}

void Desk::touched(const juce::String &parameterId) { sequencer.touched(parameterId); }

void Desk::undone() { sequencer.sceneChanged(); }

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
}

std::vector<int> Desk::heightsOf(const std::vector<DockedPanel *> &docked, int shared) const
{
	std::vector<int> heights;
	int left = shared, spare = 0;
	for (const auto *panel : docked)
	{
		const int chosen = panel->chosenHeight().load(), least = panel->leastHeight();
		heights.push_back(chosen > 0 ? juce::jmax(least, chosen) : panel->usualHeight(left, static_cast<int>(docked.size())));
		left -= heights.back() + GAP;
		spare += heights.back() - least;
	}
	if (phraseTakesAll()) // the last one
		heights.back() += left + GAP;
	else if (const int missing = LEAST_PAGE - left; missing > 0 && spare > 0) // each gives a share of what it could do without
		for (std::size_t i = 0; i < docked.size(); ++i)
			heights[i] -= juce::jmin(spare, missing) * (heights[i] - docked[i]->leastHeight()) / spare;
	return heights;
}

void Desk::take(DockedPanel &panel)
{
	taken = panel.getHeight();
	chosenBefore = panel.chosenHeight().load();
	// The view gives way, or the phrase that has its place.
	const int gives = !phraseTakesAll() ? page->getHeight() - LEAST_PAGE : &panel == &sequencer ? -GAP - LEAST_PAGE : sequencer.getHeight() - sequencer.leastHeight();
	most = juce::jmax(panel.leastHeight(), taken + gives);
}

void Desk::pull(DockedPanel &panel, int up)
{
	const int wanted = taken + up;
	bool all = false;
	if (&panel == &sequencer)
		ui.view.phraseWhole.store(all = sequencer.holdsPhrase() && wanted > most + LEAST_PAGE / 2); // half of what is left of the view: a phrase takes it
	panel.chosenHeight().store(all ? chosenBefore : juce::jlimit(panel.leastHeight(), most, wanted));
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
	const int presetWidth = juce::jlimit(200, 360, top.getWidth() - transport.preferredWidth());
	presetBar.setBounds(top.removeFromRight(presetWidth).withSizeKeepingCentre(presetWidth, 46));
	top.removeFromLeft(GAP);
	transport.setBounds(top);
	rail.setBounds(area.removeFromLeft(NavRail::WIDTH));
	area.removeFromLeft(GAP);
	tuning.setBounds(area.removeFromRight(TuningColumn::WIDTH));
	area.removeFromRight(GAP);
	if (mapping != nullptr)
	{
		mapping->setBounds(area.removeFromRight(MappingPanel::WIDTH));
		area.removeFromRight(GAP);
		veil->setBounds(getLocalBounds());
		veil->toFront(false);
	}

	std::vector<DockedPanel *> docked;
	for (auto *panel : panels)
	{
		panel->setVisible(panel->isDocked());
		panel->getEdge().setVisible(panel->isDocked());
		if (panel->isDocked())
			docked.push_back(panel);
	}
	const auto heights = heightsOf(docked, area.getHeight());
	for (std::size_t i = 0; i < docked.size(); ++i)
	{
		docked[i]->setBounds(area.removeFromBottom(heights[i]));
		docked[i]->getEdge().setBounds(docked[i]->getBounds().withHeight(GRIP).translated(0, -(GRIP + GAP) / 2));
		area.removeFromBottom(GAP);
	}
	if (page)
	{
		page->setVisible(!phraseTakesAll());
		page->setBounds(area);
	}
}
