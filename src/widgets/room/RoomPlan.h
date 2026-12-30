// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "widgets/modules/ModulePlace.h"

// The room seen from above, around the listener: each module where its pan and its distance put it, in its light.
// Distances are drawn on a logarithmic scale, as the ear hears them: walls look bent because they are far at their corners.
// The wheel comes closer to what is under the mouse, a drag of the floor moves the sheet; both are kept with the session.
class RoomPlan final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	// `large`: rings and distances; without it, a small picture for a card.
	RoomPlan(UiContext &context, bool large);
	~RoomPlan() override;

	juce::Point<float> placeOf(int module) const;
	float inputLevel(int input) const { return sources[static_cast<std::size_t>(instrument::NUM_MODULES + input)].level; }
	void zoom(float factor); // around the listener, or the middle when they are out of sight
	void frameModules();	 // the listener, the modules and some floor around them
	void showWhole();
	bool showsWhole() const { return ui.view.room.zoom.load() <= 1.0f; }

	void paint(juce::Graphics &g) override;
	void resized() override { measure(); }
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseDoubleClick(const juce::MouseEvent &e) override;
	void mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel) override;
	void mouseMagnify(const juce::MouseEvent &e, float factor) override { zoom(factor, e.position); }
	std::function<void(int)> onSelect;

private:
	struct Source
	{
		std::atomic<float> *pan, *distance;
		bool lit = false;
		float level = 0.0f;
		juce::Point<float> last{};
	};
	void frame(double elapsedSeconds) override;
	void measure(); // the walls, for the size of the room
	void place();	// what is seen of them
	void traceWalls(const std::vector<juce::Point<float>> &corners);
	void zoom(float factor, juce::Point<float> around);
	void look(float zoomed, juce::Point<float> centre);
	void paintRings(juce::Graphics &g) const;
	juce::Point<float> middle() const { return (area.getCentre() - listener) / scale; }
	juce::Point<float> at(double distance, double azimuth) const;
	int moduleAt(juce::Point<float> position) const;

	UiContext &ui;
	unsigned labels = 0;
	const bool large;
	std::vector<Source> sources;
	std::vector<std::unique_ptr<ModulePlace>> places;
	std::atomic<float> *size;
	std::vector<juce::Point<float>> outline; // the walls around the listener, on the stretched scale
	juce::Rectangle<float> area, room;		 // px; the box of the walls
	float whole = 1.0f, scale = 1.0f;		 // px for one unit of that scale: when the room is seen whole, now
	float shownSize = -1.0f, shownZoom = 0.0f;
	juce::Point<float> listener, shownMiddle, held;
	juce::Path walls, wallLine;
	int pulled = -1;
	double waited = 0.0;
};
