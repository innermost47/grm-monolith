// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/feel/FeelModuleBlock.h"
#include "PluginProcessor.h"
#include "core/drums/DrumConstants.hpp"
#include "core/feel/AttackField.h"
#include "core/feel/FeelConstants.hpp"
#include "core/feel/FeelMirror.h"
#include "core/feel/FigureHold.h"
#include "core/mix/InputConstants.hpp"
#include "core/feel/MirrorConstants.hpp"
#include "core/feel/answer/ExchangeConstants.hpp"
#include "core/feel/answer/TimingConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"
#include "style/IconLibrary.h"

namespace
{
	constexpr ui::IconId LETTERS[] = {ui::IconId::trackAlpha, ui::IconId::trackBeta, ui::IconId::trackGamma, ui::IconId::trackDelta};
	struct Control
	{
		const char *id, *name, *help;
	};
	constexpr Control REACH[] = {
		{instrument::feel::LEAST_ID, "Min", "How light its strokes become under a soft phrase: they never go under. It shapes the shoulders of its petal."},
		{instrument::feel::MIDDLE_ID, "Middle", "Where its strokes stand when the musician plays as usual, and where they come back to. At 50 %, as written."},
		{instrument::feel::MOST_ID, "Max", "How firm its strokes become under a firm phrase: they never go over. It shapes the tip of its petal."},
		{instrument::timing::LOOSE_ID, "Loose", "How freely the hands of its musician land beside the grid, the way of the artist who leads: ahead, behind, or with a swing. At 0 %, right on the grid."},
		{instrument::mirror::ID, "Mirror", "How much of the rhythm of the one who leads comes into its own: a figure that comes back is taken up, twice as fast or half as fast, its rhythm goes along while the tempo stays, a floating pulse leaves it bare, a dead stop makes it stop. The written strokes stay in place, only their force follows. At 0 %, none of it."},
		{instrument::feel::HEED_ID, "Sensitivity", "How much the others move it when they play louder, softer or busier. Lower, it keeps its calm; at 0 %, it only hears their rhythm; at 200 %, the least nuance carries it."},
		{instrument::exchange::ID, "Answers", "How willingly it answers when the one who leads stops dead in the middle of a phrase: it takes up that rhythm alone, then leaves the floor. At 0 %, it only stops too; at 50 %, as a musician who listens; at 100 %, each time. It takes a percussion, and some Mirror."},
		{instrument::feel::INFLUENCE_ID, "Influence", "How much its playing moves those who follow: louder, softer, busier. Lower, they keep their calm; at 0 %, they only hear its rhythm; at 200 %, the least nuance carries them."}};

	juce::String share(double value) { return juce::String(juce::roundToInt(100.0 * value)) + " %"; }
}

FeelModuleBlock::FeelModuleBlock(UiContext &context, int its) : ui(context), module(its), feel(context.state, context.processor.getSequencerData()), links(context.state), watch(context.state),
	follows(context, juce::String(instrument::ParameterRegistry::modulePrefix(its)) + instrument::feel::ON, ui::moduleColour(its)), player(context, its)
{
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(module));
	setName(prefix + "feel block");
	setInterceptsMouseClicks(false, true);
	follows.setCaption({});
	follows.getButton().setTitle("Feel " + juce::String(instrument::MODULE_NAMES[module]));
	follows.getButton().setTooltip("While the song plays, its written part follows what is played on the other modules and the inputs.");
	addAndMakeVisible(follows);
	addAndMakeVisible(player);
	for (std::size_t k = 0; k < knobs.size(); ++k)
	{
		auto &knob = knobs[k];
		knob = std::make_unique<ParamKnob>(ui, prefix + REACH[k].id, ui::moduleColour(module));
		knob->setCaption(REACH[k].name);
		knob->setHelp(REACH[k].help);
		knob->setText(share);
		knob->keepValue();
		addAndMakeVisible(*knob);
	}
	for (const char *id : {"geom", "exciter", instrument::drums::PARAMETER, instrument::mirror::ID})
		watch.add(prefix + id);
	const auto value = [this](std::size_t k) { return knobs[k]->getSlider().getValue(); };
	knobs[0]->setBound([value](double wanted) { return juce::jmin(wanted, value(1)); });
	knobs[1]->setBound([value](double wanted) { return juce::jmax(value(0), juce::jmin(wanted, value(2))); });
	knobs[2]->setBound([value](double wanted) { return juce::jmax(wanted, value(1)); });
	frame(0.0);
	ui.frames.add(this);
}

FeelModuleBlock::~FeelModuleBlock() { ui.frames.remove(this); }

void FeelModuleBlock::sit(const FeelSeat &where)
{
	const auto area = where.area(); // no larger: what moves beside it must not ask for it again
	setBounds(area);
	seat = where.from(area.getPosition());
	follows.setBounds(seat.lever);
	player.setBounds(seat.player);
	for (std::size_t k = 0; k < knobs.size(); ++k)
		knobs[k]->setBounds(seat.knobs[k == INFLUENCE ? HEED : k]);
	repaint();
}

juce::StringArray FeelModuleBlock::state() const
{
	if (ui.modules.of(module).isTanpura())
		return {"keeps its turn"};
	if (!follows.isOn())
		return {ui.light[module].loudness > 0.0f ? "plays" : "leads"};
	const auto energy = feel.effort(module), stored = feel.stored(module);
	if (!energy)
		return {"waits for Play"};
	const auto &ears = ui.processor.getSequencerData().feel;
	if (const auto floor = ears.floor(module); floor != instrument::FeelMirror::Floor::Shared)
		return {"energy " + share(*energy), (floor == instrument::FeelMirror::Floor::Answers ? "answers " : "waits for ") + nameOf(ears.asker())};
	const int gait = ears.gait(module);
	if (const int source = ears.mirrors(module); source != instrument::FigureHold::NOBODY)
		return {"energy " + share(*energy), "mirrors " + nameOf(source) + (gait > 0 ? " x2" : gait < 0 ? " x1/2" : "")};
	if (gait != 0)
		return {"energy " + share(*energy), gait > 0 ? "double time" : "half time"};
	return {"energy " + share(*energy), "stored " + share(stored.value_or(0.0))};
}

bool FeelModuleBlock::canAnswer() const
{
	const auto *open = ui.state.getRawParameterValue(juce::String(instrument::ParameterRegistry::modulePrefix(module)) + instrument::mirror::ID);
	return links.parts()[static_cast<std::size_t>(module)].percussion && open != nullptr && open->load() > 0.0f;
}

juce::String FeelModuleBlock::nameOf(int source) const
{
	using namespace instrument;
	const int input = source - SEQ_TRACKS, track = source < SEQ_TRACKS ? source : source - FeelMirror::HANDS;
	if (input >= 0 && input < input::COUNT)
		return input::NAMES[input];
	return place::isModule(track) ? ui.modules.nameOf(track) : juce::String("the room");
}

void FeelModuleBlock::frame(double)
{
	const bool free = !ui.modules.of(module).isTanpura(), on = free && follows.isOn();
	if (watch.moved())
		answering = canAnswer();
	if (follows.isEnabled() != free)
		follows.setEnabled(free);
	for (std::size_t k = 0; k < knobs.size(); ++k)
	{
		if (const bool serves = k == INFLUENCE ? free : k == ANSWERS ? on && answering : on; knobs[k]->isEnabled() != serves)
			knobs[k]->setEnabled(serves);
		if (k == HEED || k == INFLUENCE)
			knobs[k]->setVisible((k == HEED) == follows.isOn());
	}
	const auto its = ui.modules.nameOf(module);
	const auto now = state();
	if (its == name && now == words)
		return;
	name = its;
	words = now;
	repaint(seat.name.getUnion(seat.status));
}

void FeelModuleBlock::paint(juce::Graphics &g)
{
	if (!g.clipRegionIntersects(seat.written())) // the flower moves beside it at each refresh
		return;
	const ui::Typography type;
	const auto colour = ui::moduleColour(module);
	IconLibrary::getInstance().draw(g, LETTERS[module], seat.mark.toFloat(), colour);
	g.setColour(colour);
	g.setFont(juce::FontOptions(type.regular, juce::Font::bold));
	g.drawFittedText(name, seat.name, seat.aside, 1, 0.75f);
	g.setColour(juce::Colour(ui::palette().mediumGrey));
	g.setFont(juce::FontOptions(type.small));
	const bool aside = seat.aside != juce::Justification::centred, low = !aside && static_cast<float>(seat.status.getHeight()) < 2.0f * g.getCurrentFont().getHeight();
	// On a low page there is one line: its petal shows its energy already.
	g.drawFittedText(low ? words[words.size() - 1] : words.joinIntoString(aside ? "   " : "\n"), seat.status, aside ? juce::Justification::centredRight : juce::Justification::centredTop, aside ? 1 : 2, 0.8f);
}
