// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <memory>
#include <vector>
#include "widgets/shell/UiContext.h"

// The modules by name, with the instrument each one is, to choose the one a view shows. A double-click gives the instrument
// another name. Where room is short, their letters.
class ModuleTabs final : public juce::Component, private FrameClock::Listener
{
public:
	enum class Size { Names, Letters, Row }; // the letters in a square, or side by side
	enum class Of { Views, Sequencer }; // whose choice it is
	explicit ModuleTabs(UiContext &context, Size size = Size::Names, Of whose = Of::Views);
	~ModuleTabs() override;

	std::function<void()> onPick; // one is clicked, even the one that is there
	void setLit(bool on) { lit = on; } // unlit: the choice is elsewhere, and none of them shows it
	std::function<void(int)> onChoose; // the view already remembers it
	void resized() override;
	int preferredHeight() const;
	static constexpr int HEIGHT = 46;

private:
	class Tab;
	void frame(double elapsedSeconds) override;
	int columns() const;
	int rows() const;
	UiContext &ui;
	int chosen() const { return !lit ? -1 : (whose == Of::Sequencer ? ui.view.track : ui.view.module).load(); }
	const Size size;
	const Of whose;
	bool lit = true;
	std::vector<std::unique_ptr<Tab>> tabs;
	int shown = -1, names = -1; // the module, and the version of what they are called
};
