// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "models/gestures/GestureRoute.hpp"
#include "widgets/modules/ModuleDisc.h"
#include "widgets/shell/Popover.h"

// Who moves whom. The modules stand around each other; a gesture that reaches another module runs to it as the wave it is, at
// its pace and by its reach. Behind, thin threads: how much the modules shake one another.
class GestureCircle final : public juce::Component, private FrameClock::Listener
{
public:
	explicit GestureCircle(UiContext &context);
	~GestureCircle() override;
	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;

	int getFlowCount() const { return static_cast<int>(flows.size()); }

private:
	struct Thread
	{
		int from, to;
		juce::RangedAudioParameter *parameter;
		float shown = -1.0f;
	};
	struct Flow
	{
		int module, slot;
		instrument::GestureRoute route;
		juce::String title, knob;
		std::vector<juce::Point<float>> course, beside; // where it goes at rest, and how far its wave swings there
		float length = 0.0f;			   // px
		juce::Rectangle<float> tag, reach; // its name, and all that it can touch
	};
	struct Caption
	{
		juce::String name, text;
		juce::Rectangle<int> place;
	};
	void frame(double elapsedSeconds) override;
	bool gatherFlows(); // true when they are not the same any more
	void lay(); // the names, the waves between the discs, and their tags
	void layFlow(Flow &flow, int lane, int lanes) const;
	void layTag(Flow &flow, float place, std::vector<juce::Rectangle<float>> &taken) const;
	void paintFlow(juce::Graphics &g, const Flow &flow) const;
	const Flow *flowAt(juce::Point<float> position) const;
	juce::Point<float> centreOf(int module) const, middle() const;
	bool isLow() const; // too low for names under the discs
	bool crosses(const Flow &flow) const;
	float discSide() const;

	UiContext &ui;
	std::vector<std::unique_ptr<ModuleDisc>> discs;
	std::vector<Thread> threads;
	std::vector<Flow> flows;
	std::vector<Caption> captions;
	juce::Component anchor; // where the picker of a flow opens
	std::unique_ptr<Popover> picker;
	int selected = -1, names = -1;
};
