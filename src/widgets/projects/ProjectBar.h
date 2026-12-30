// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/IconButton.h"
#include "widgets/shell/LogoPanel.hpp"
#include "widgets/shell/MenuPill.h"
#include "widgets/projects/ProjectFlow.h"
#include "widgets/shell/UiContext.h"

// The name of the plugin and, without a DAW, that of the project under it, with a star once something is not in its file.
class ProjectBar final : public juce::Component, private FrameClock::Listener
{
public:
	ProjectBar(UiContext &context, ProjectFlow *flow); // null inside a DAW, which keeps the project itself
	~ProjectBar() override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void refresh();
	void showMenu();

	UiContext &ui;
	ProjectFlow *flow;
	LogoPanel logo;
	MenuPill name{"Project"};
	IconButton save{ui::IconId::floppyDisk, "Save the project (Ctrl+S)", IconButton::Behaviour::momentary};
	double sinceLook = 0.0;
	int settled = -1; // ProjectManager
};
