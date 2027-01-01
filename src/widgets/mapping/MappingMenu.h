// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/midi/MappingLink.hpp"
#include "models/midi/MappingProfile.hpp"
#include "widgets/projects/LibraryPill.h"

// The mapping by its name: to keep it, to take one back in any project, to begin every new project with one.
class MappingMenu final : public LibraryPill<instrument::MappingProfile>
{
public:
	explicit MappingMenu(UiContext &context);

private:
	void addMore(juce::PopupMenu &menu) override;
	bool changed() override;
	juce::String unnamed() const override { return seen.empty() ? "No mapping" : "Not saved"; }
	UiContext &ui;
	std::vector<instrument::MappingLink> seen;
};
