// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/projects/ProjectBar.h"
#include "style/MenuPlace.h"

namespace
{
	constexpr double LOOK_EVERY = 1.0; // s: to compare a project with its file reads all of it
	constexpr int ROW = 25, SAVE = 28, GAP = 4;
}

ProjectBar::ProjectBar(UiContext &context, ProjectFlow *projects) : ui(context), flow(projects)
{
	addAndMakeVisible(logo);
	if (flow == nullptr)
		return;
	name.setTooltip("The project: the sounds, the sequences and the look, in one file. A new one, open, save");
	name.onClick = [this] { showMenu(); };
	save.setName("Save project");
	save.onClick = [this] { flow->save(); };
	addAndMakeVisible(name);
	addAndMakeVisible(save);
	refresh();
	ui.frames.add(this);
}

ProjectBar::~ProjectBar()
{
	if (flow != nullptr)
		ui.frames.remove(this);
}

void ProjectBar::refresh()
{
	const auto &project = flow->getProject();
	const bool modified = project.isModified();
	settled = project.settled();
	name.setChoice(project.name());
	name.setStar(modified);
	save.setToggleState(modified, juce::dontSendNotification);
	save.setTooltip(modified || !project.hasFile() ? "Save the project (Ctrl+S)" : "Saved");
}

void ProjectBar::frame(double elapsed)
{
	sinceLook += elapsed;
	const bool due = sinceLook >= LOOK_EVERY && !juce::ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown();
	if (!due && settled == flow->getProject().settled())
		return;
	sinceLook = 0.0;
	refresh();
}

void ProjectBar::showMenu()
{
	juce::PopupMenu menu, fresh, recent;
	const auto again = [safe = juce::Component::SafePointer<ProjectBar>(this)]
	{
		if (safe != nullptr)
			safe->refresh();
	};
	for (const auto &start : instrument::ProjectStarts::all())
		fresh.addItem(start.name, [this, &start] { flow->start(start); });
	const auto &current = flow->getProject();
	for (const auto &project : current.recent())
		recent.addItem(project.file.getFileNameWithoutExtension(), true, project.file == current.file(), [this, file = project.file] { flow->open(file); });
	menu.addSubMenu("New", fresh);
	menu.addItem("Open...", [this] { flow->open(); });
	menu.addSubMenu("Open recent", recent, recent.getNumItems() > 0);
	menu.addSeparator();
	menu.addItem("Save", [this, again] { flow->save(again); });
	menu.addItem("Save as...", [this, again] { flow->saveAs(again); });
	menu.addSeparator();
	menu.addItem("Home", ui.home);
	menu.showMenuAsync(ui::choiceOptions(name, menu));
}

void ProjectBar::resized()
{
	auto area = getLocalBounds();
	if (flow == nullptr)
	{
		logo.setBounds(area);
		return;
	}
	auto row = area.removeFromBottom(ROW + 3).withTrimmedBottom(3);
	save.setBounds(row.removeFromRight(SAVE));
	row.removeFromRight(GAP);
	name.setBounds(row.withTrimmedLeft(2));
	logo.setBounds(area);
}
