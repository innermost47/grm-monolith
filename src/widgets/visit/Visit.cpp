// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "Visit.h"
#include <algorithm>
#include "../../PluginProcessor.h"
#include "../../core/DemoSongs.h"
#include "../../core/ModulePower.hpp"
#include "../../core/ParameterRegistry.h"
#include "../../models/ui.hpp"
#include "VisitScenes.h"

namespace
{
	constexpr float DARK = 0.80f, CORNER = 22.0f, ROUND = 6.0f; // px left round what is lit
	constexpr double TRAVEL = 0.45, RING = 1.1;					// s
	constexpr int NEAR = 18, EDGE = 14;							// px between the card and the light, and the window
	constexpr int KEY = 50;										// a D2: every drum has a stroke there, every body a note
	constexpr float FORCE = 0.8f;

	int firstThatSounds(juce::AudioProcessorValueTreeState &state)
	{
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
		{
			const auto prefix = instrument::ParameterRegistry::modulePrefix(m);
			const auto read = [&](const char *id) { return state.getRawParameterValue(prefix + id)->load(); };
			if (instrument::power::soundingBody(read(instrument::power::ID), juce::roundToInt(read("geom"))) != instrument::GEOM_OFF)
				return m;
		}
		return -1;
	}

	// The largest of that name: a view and the button that opens it share theirs.
	juce::Component *seen(juce::Component &parent, const juce::String &name)
	{
		juce::Component *largest = nullptr;
		const auto areaOf = [](const juce::Component *c) { return c == nullptr ? 0 : c->getWidth() * c->getHeight(); };
		for (auto *child : parent.getChildren())
			if (child->isVisible())
				for (auto *one : {child->getName() == name ? child : nullptr, seen(*child, name)})
					if (areaOf(one) > areaOf(largest))
						largest = one;
		return largest;
	}
}

Visit::Visit(UiContext &context, juce::Component &holder, SongStart starts)
	: ui(context), window(holder), songs(std::move(starts)),
	  before{ui.view.view.load(), ui.view.module.load(), ui.view.topic.load(), ui.view.side.load(),
			 ui.view.sequencer.load(), ui.view.keyboard.load(), ui.view.mixer.load(), ui.view.phraseWhole.load()},
	  sounding(firstThatSounds(ui.state)), module(sounding >= 0 ? sounding : before.module)
{
	setName("Visit");
	setWantsKeyboardFocus(true);
	addAndMakeVisible(curtain);
	addAndMakeVisible(card);
	card.onLeave = [this] { onClose(); };
	card.onBack = [this] { go(stop - 1); };
	card.onNext = [this] { next(); };
	card.onHear = [this] { hear(); };
	ui.frames.add(this);
	go(0);
}

Visit::~Visit()
{
	hush();
	ui.frames.remove(this);
}

void Visit::giveBack()
{
	ui.view.sequencer.store(before.sequencer);
	ui.view.keyboard.store(before.keyboard);
	ui.view.mixer.store(before.mixer);
	ui.view.topic.store(before.topic);
	ui.view.side.store(before.side);
	ui.show(static_cast<instrument::MainView>(before.view), before.module);
	ui.view.phraseWhole.store(before.phraseWhole);
}

void Visit::go(int wanted)
{
	const auto &scenes = VisitScenes::all();
	const int last = static_cast<int>(scenes.size()) - 1;
	stop = juce::jlimit(0, last, wanted);
	const auto &scene = scenes[static_cast<std::size_t>(stop)];
	if (stop > 0)
		curtain.part();
	// The same stage for each of its lights: the four tracks below, nothing else.
	ui.view.sequencer.store(true);
	ui.view.keyboard.store(false);
	ui.view.mixer.store(false);
	ui.show(scene.view, module);
	VisitCard::Words words;
	words.title = scene.title;
	words.text = scene.text;
	words.leave = stop == 0 ? "Straight to the seat" : stop == last ? "Stay on this stage" : "Take a seat";
	words.next = stop == 0 ? juce::String("Open the curtain") : stop == last ? (ui.processor.isHostDriven() ? "Load " : "Play ") + juce::String(instrument::DemoSongs::all().front().name) : juce::String("Next");
	words.back = stop > 1;
	words.heard = scene.heard && sounding >= 0;
	words.stop = stop;
	words.stops = last + 1;
	card.say(std::move(words));
	from = shown;
	travelled = 0.0;
	findLit();
	placeCard();
}

void Visit::next()
{
	if (stop + 1 < static_cast<int>(VisitScenes::all().size()))
		go(stop + 1);
	else
		songs.play(instrument::DemoSongs::all().front());
}

void Visit::hear()
{
	hush();
	ui.processor.screenKeys().play(KEY, FORCE, module);
	ringing = RING;
}

void Visit::hush()
{
	if (std::exchange(ringing, 0.0) > 0.0)
		ui.processor.screenKeys().play(KEY, 0.0f, module);
}

// A button of what is lit may open another view: the visit goes on from there.
void Visit::followHand()
{
	const auto &scenes = VisitScenes::all();
	const auto shownView = ui.view.shown();
	if (shownView == scenes[static_cast<std::size_t>(stop)].view)
		return;
	const auto there = std::find_if(scenes.begin(), scenes.end(), [&](const auto &scene) { return scene.view == shownView; });
	go(there != scenes.end() ? static_cast<int>(there - scenes.begin()) : stop);
}

void Visit::findLit()
{
	const auto *name = VisitScenes::all()[static_cast<std::size_t>(stop)].lit;
	if (name == nullptr)
		lit = nullptr;
	else if (lit == nullptr || !lit->isVisible() || lit->getName() != juce::String(name).replace("*", juce::String(module + 1)))
		lit = seen(window, juce::String(name).replace("*", juce::String(module + 1)));
	const auto place = lit != nullptr ? getLocalArea(lit, lit->getLocalBounds()).toFloat().expanded(ROUND).getIntersection(getLocalBounds().toFloat()) : juce::Rectangle<float>();
	if (place == to)
		return;
	to = place;
	if (from.isEmpty())
		from = to.withSizeKeepingCentre(0.0f, 0.0f);
	placeCard();
}

juce::Rectangle<float> Visit::litNow() const
{
	const auto t = static_cast<float>(travelled * travelled * (3.0 - 2.0 * travelled));
	const auto goal = to.isEmpty() ? from.withSizeKeepingCentre(0.0f, 0.0f) : to;
	const auto mix = [t](float a, float b) { return a + (b - a) * t; };
	return {mix(from.getX(), goal.getX()), mix(from.getY(), goal.getY()), mix(from.getWidth(), goal.getWidth()), mix(from.getHeight(), goal.getHeight())};
}

void Visit::placeCard()
{
	const auto room = getLocalBounds().reduced(EDGE);
	const juce::Rectangle<int> size(VisitCard::WIDTH, card.heightNeeded());
	const auto light = to.getSmallestIntegerContainer();
	auto place = size.withCentre(room.getCentre());
	if (!light.isEmpty())
	{
		const int along = juce::jlimit(room.getY(), juce::jmax(room.getY(), room.getBottom() - size.getHeight()), light.getCentreY() - size.getHeight() / 2);
		const int across = juce::jlimit(room.getX(), juce::jmax(room.getX(), room.getRight() - size.getWidth()), light.getCentreX() - size.getWidth() / 2);
		const auto beside = {size.withPosition(light.getRight() + NEAR, along), size.withPosition(light.getX() - NEAR - size.getWidth(), along),
							 size.withPosition(across, light.getBottom() + NEAR), size.withPosition(across, light.getY() - NEAR - size.getHeight())};
		place = size.withPosition(room.getRight() - size.getWidth(), room.getBottom() - size.getHeight()); // over it, when it leaves no room
		for (const auto &one : beside)
			if (room.contains(one))
			{
				place = one;
				break;
			}
	}
	card.setBounds(place);
}

void Visit::frame(double elapsedSeconds)
{
	curtain.advance(elapsedSeconds);
	if (ringing > 0.0 && ringing <= elapsedSeconds)
		hush();
	else if (ringing > 0.0)
		ringing -= elapsedSeconds;
	followHand();
	findLit(); // the desk may have been built again, the window resized
	travelled = juce::jmin(1.0, travelled + elapsedSeconds / TRAVEL);
	if (const auto now = litNow(); now != shown)
	{
		shown = now;
		repaint();
	}
}

bool Visit::hitTest(int x, int y)
{
	const auto &scene = VisitScenes::all()[static_cast<std::size_t>(stop)];
	return !(scene.touch && lit != nullptr && travelled >= 1.0 && to.reduced(ROUND).contains(juce::Point<int>(x, y).toFloat())) || card.getBounds().contains(x, y);
}

void Visit::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	juce::Path night;
	night.addRectangle(getLocalBounds().toFloat());
	if (!shown.isEmpty())
	{
		night.setUsingNonZeroWinding(false);
		night.addRoundedRectangle(shown, CORNER);
	}
	g.setColour(juce::Colour(p.obsidian).withAlpha(DARK));
	g.fillPath(night);
	g.setColour(juce::Colour(p.gold));
	g.drawRoundedRectangle(shown, CORNER, 1.5f);
}

void Visit::resized()
{
	curtain.setBounds(getLocalBounds());
	findLit();
	placeCard();
}

bool Visit::keyPressed(const juce::KeyPress &key)
{
	if (key == juce::KeyPress::escapeKey)
		onClose();
	else if ((key == juce::KeyPress::rightKey || key == juce::KeyPress::returnKey) && stop + 1 < static_cast<int>(VisitScenes::all().size()))
		go(stop + 1); // a song is asked for by its button
	else if (key == juce::KeyPress::leftKey && stop > 1)
		go(stop - 1);
	else
		return key == juce::KeyPress::spaceKey || key == juce::KeyPress::rightKey || key == juce::KeyPress::leftKey || key == juce::KeyPress::returnKey;
	return true;
}
