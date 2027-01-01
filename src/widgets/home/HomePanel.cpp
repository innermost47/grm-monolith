// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/home/HomePanel.h"
#include "PluginProcessor.h"
#include "core/projects/Identity.hpp"
#include "services/UpdateChecker.h"
#include "style/Textures.h"
#include "widgets/home/HomeAudio.h"
#include "widgets/home/HomeDemos.h"
#include "widgets/home/HomeDisplay.h"
#include "widgets/home/HomeFolders.h"
#include "widgets/home/HomeMidi.h"
#include "widgets/home/HomeProjects.h"
#include "widgets/home/HomeSync.h"

namespace
{
	constexpr int TAB = 44, GAP = 6, HEAD = 56, FOOT = 30, SIGNATURE = 16, ORIGIN = 92, VISIT = 36;
}

HomePanel::HomePanel(UiContext &context, ProjectFlow *projects, WindowSize window, bool welcome)
	: ui(context), songs(context, projects, [safe = juce::Component::SafePointer<HomePanel>(this)] { if (safe != nullptr) safe->onSession(); }),
	  unsaved(welcome && projects != nullptr && projects->getProject().isModified() ? projects : nullptr), atStart(juce::Colour(ui::palette().gold))
{
	setName("Home");
	setWantsKeyboardFocus(true);
	addAndMakeVisible(logo);
	auto *alone = ui.processor.standalone();
	if (alone != nullptr && projects != nullptr)
		add("Projects", [projects] { return std::make_unique<HomeProjects>(*projects); });
	add(DEMOS, [this] { return std::make_unique<HomeDemos>([this](const instrument::DemoSong &song) { songs.play(song); }); });
	if (alone != nullptr && projects != nullptr)
		add("Audio", [alone] { return std::make_unique<HomeAudio>(alone->devices); });
	add("MIDI", [this]
	{
		return std::make_unique<HomeMidi>(ui, [this]
		{
			ui.view.mapping.store(true);
			close();
		});
	});
	if (alone != nullptr)
		add("Sync", [this, alone] { return std::make_unique<HomeSync>(*alone, ui.frames); });
	add("Folders", [alone] { return std::make_unique<HomeFolders>(alone); });
	add("Display", [this, window]
	{
		return std::make_unique<HomeDisplay>(window, ui.processor.preferences(), ui.tips, [this]
		{
			ui.show(instrument::MainView::Look, -1);
			onClose();
		});
	});
	closeButton.onClick = [this] { close(); };
	addAndMakeVisible(closeButton);
	visitButton.setTooltip("The visit of the first day: what stands where, in a minute. The project stays as it is.");
	visitButton.onClick = [this] { onVisit(); };
	addAndMakeVisible(visitButton);
	if (unsaved != nullptr)
	{
		resumeButton.setColour(juce::TextButton::buttonColourId, juce::Colour(ui::palette().gold));
		resumeButton.setColour(juce::TextButton::textColourOffId, juce::Colour(ui::palette().obsidian));
		resumeButton.onClick = [this] { onClose(); };
		addAndMakeVisible(resumeButton);
	}
	atStart.setName("Show at start");
	if (alone != nullptr)
	{
		atStart.setClickingTogglesState(true);
		atStart.setToggleState(alone->showsHome(), juce::dontSendNotification);
		atStart.onClick = [this, alone] { alone->showHome(atStart.getToggleState()); };
		addAndMakeVisible(atStart);
	}
	const int saved = ui.view.homeTab.load();
	const auto found = std::find_if(topics.begin(), topics.end(), [saved](const auto &topic) { return ui::tabKey(topic.tab->getName()) == saved; });
	show((welcome || found == topics.end() ? topics.front() : *found).tab->getName());
}

void HomePanel::add(const juce::String &name, std::function<std::unique_ptr<juce::Component>()> make)
{
	topics.push_back({std::make_unique<HomeTab>(name), std::move(make)});
	auto &tab = *topics.back().tab;
	tab.onClick = [this, name] { ui.view.homeTab.store(ui::tabKey(name)); show(name); };
	addAndMakeVisible(tab);
}

void HomePanel::show(const juce::String &name)
{
	for (const auto &topic : topics)
	{
		const bool on = topic.tab->getName() == name;
		topic.tab->setToggleState(on, juce::dontSendNotification);
		if (on && std::exchange(shown, name) != name)
		{
			page = topic.make();
			addAndMakeVisible(*page);
		}
	}
	resized();
	repaint();
}

void HomePanel::close()
{
	if (unsaved != nullptr)
		unsaved->resume([safe = juce::Component::SafePointer<HomePanel>(this)]
		{
			if (safe != nullptr)
				safe->onClose();
		});
	else if (onClose)
		onClose();
}

void HomePanel::mouseDown(const juce::MouseEvent &e)
{
	if (!panel().contains(e.getPosition()))
		close();
}

bool HomePanel::keyPressed(const juce::KeyPress &key)
{
	if (key == juce::KeyPress::escapeKey)
		close();
	return key == juce::KeyPress::escapeKey || key == juce::KeyPress::spaceKey; // the window behind does not play
}

void HomePanel::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.fillAll(juce::Colour(p.obsidian).withAlpha(0.84f));
	const auto &textures = Textures::getInstance();
	Textures::fillPanel(g, panel().toFloat(), juce::Colour(p.charcoalLight).interpolatedWith(juce::Colour(p.charcoal), 0.4f), textures.wood(), 32.0f);
	Textures::fillPanel(g, sheet().toFloat(), juce::Colour(p.charcoal), textures.cloth(), 24.0f);
	g.setColour(juce::Colour(p.warmWhite));
	g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
	g.drawText(shown, sheet().reduced(26, 16).removeFromTop(HEAD - 16), juce::Justification::centredLeft);
	g.setFont(juce::FontOptions(14.0f));
	if (atStart.isVisible())
		g.drawText("Show at start", atStartText, juce::Justification::centredLeft);
	g.setColour(juce::Colour(p.mediumGrey));
	g.drawText("Version " + juce::String(UpdateChecker::currentVersion()), version, juce::Justification::centredLeft);
	g.setColour(juce::Colour(p.mediumGrey).withAlpha(0.6f));
	g.setFont(juce::FontOptions(12.0f));
	g.drawText(instrument::identity::SIGNATURE, signature, juce::Justification::topLeft);
	g.setColour(juce::Colour(p.mediumGrey));
	g.setFont(juce::FontOptions(13.0f, juce::Font::italic));
	g.drawFittedText(instrument::identity::ORIGIN, origin, juce::Justification::bottomLeft, 5, 1.0f);
}

void HomePanel::resized()
{
	auto side = panel().reduced(22).removeFromLeft(210);
	logo.setBounds(side.removeFromTop(48));
	side.removeFromTop(GAP);
	for (auto &topic : topics)
	{
		topic.tab->setBounds(side.removeFromTop(TAB));
		side.removeFromTop(GAP);
	}
	signature = side.removeFromBottom(SIGNATURE).withTrimmedLeft(8);
	version = side.removeFromBottom(FOOT).withTrimmedLeft(8);
	auto foot = side.removeFromBottom(FOOT).withTrimmedLeft(8);
	atStart.setBounds(foot.removeFromLeft(46).withSizeKeepingCentre(46, 24));
	atStartText = foot.withTrimmedLeft(10);
	visitButton.setBounds(side.removeFromBottom(VISIT).withTrimmedLeft(8));
	origin = side.removeFromBottom(ORIGIN).withTrimmedLeft(8).withTrimmedBottom(GAP);
	auto body = sheet().reduced(26, 18);
	auto head = body.removeFromTop(HEAD - 18);
	closeButton.setBounds(head.removeFromRight(90));
	resumeButton.setBounds(head.withTrimmedRight(GAP).removeFromRight(210));
	if (page != nullptr)
		page->setBounds(body.withTrimmedTop(12));
}
