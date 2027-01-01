// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/ModuleCard.h"
#include "widgets/mapping/MappingNames.h"
#include "PluginProcessor.h"
#include "core/feel/FeelConstants.hpp"
#include "core/modules/ModuleInstrument.h"
#include "core/mix/MixerConstants.hpp"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/MouthConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/bridge/StringBridgeConstants.hpp"
#include "core/winds/VocalConstants.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "widgets/pages/ModulePages.h"
#include "widgets/pages/SourcePage.h"

namespace
{
	constexpr int HEAD = 42, NAMES = 128, PILL = 38, GAP = 6, PAD = 9, LEAST_COLUMNS = 3, COLUMN = 104, ROWS = 3, FOLD = 24, SMALL_GAP = 6, KNOB_ROW = ParamKnob::WITH_VALUE, GESTURES = 118;
	constexpr int ROUTE = 22, ROUTES_GAP = 4, ROUTES_FOOT = 5; // px
	constexpr int LISTS = 2 * (PILL + GAP) + GAP;
	constexpr int BODY_MIN = 84, BODY_FULL = 150, BODY_MAX = 240; // px; further rows of knobs leave the body its full height
	constexpr int MODES_TOP = HEAD - 2, MODES_GAP = 4, FOOT = 24; // px, from under the switch to the note written at the foot
	// Its level and its place, then those that are heard on this body, as many as there is room for, the first ones first; Focus has them all.
	constexpr const char *KNOBS[] = {instrument::mixer::GAIN_ID, "pan", "distance", "size", "thickness", "tension", "shape", instrument::vocal::HARMONIC_ID, "pos", "force", "hardness", instrument::flutes::PLAY[0].id, instrument::flutes::VIBRATO_ID, "pitch",
									 "loss", "release", "tilt", "pickup", "detune", "key_spread"};
	std::vector<std::string> knobSuffixes()
	{
		std::vector<std::string> all(std::begin(KNOBS), std::end(KNOBS));
		for (const char *suffix : {instrument::bridge::CURVE_ID, "lip_call", "lip_interval", "lip_toot", "lip_nose", instrument::LIPS_SHUT_ID})
			all.push_back(suffix);
		for (const auto &organ : instrument::mouth::ORGANS)
			all.push_back(organ.id);
		for (const auto &suffix : instrument::ParameterRegistry::snareUnitSuffixes())
			if (suffix != "snare_strands") // a list, in Focus
				all.push_back(suffix);
		return all;
	}
}

ModuleCard::ModuleCard(UiContext &context, int m)
	: ui(context), module(m), prefix(instrument::ParameterRegistry::modulePrefix(m)), watcher(context.state, prefix, [this] { refresh(); }),
	  power(context.state, prefix, ui::moduleColour(m)), settings(ui::IconId::settings, "Return to the settings of this module in Focus"),
	  fold(ui::IconId::foldCard, "Fold this module into a column. The others take its room."), sounds(context, m), dice(context, m),
	  focus(instrument::MODULE_NAMES[m]), name(context, m), tarab(context, m), body(context, m),
	  keys(context, prefix + "keyboard", ui::moduleColour(m), ui::IconId::roll, "The keys of the keyboard play it"),
	  steps(context, prefix + instrument::SEQ_ROUTE_ID, ui::moduleColour(m), ui::IconId::routeSteps, "Its track of the sequencer plays it"),
	  pitch(context, prefix + "keytrack", ui::moduleColour(m), ui::IconId::routePitch, "Follows the notes: its body is tuned to each key; off, every key plays the body as it is"),
	  feel(context, prefix + instrument::feel::ON, ui::moduleColour(m), ui::IconId::feel, "Feel: while the song plays, its written part follows what is played on the other modules and the inputs. Never what is played on this one."),
	  player(context, m), voicing(context, watcher, m), breath(context, watcher, m), meaning(context, watcher, m),
	  geom(context, prefix + "geom", ui::moduleColour(m), instrument::GEOM_OFF + 1),
	  material(context, m), exciter(context, prefix + "exciter", ui::moduleColour(m)),
	  gestures(context, m, GestureSlot::Layout::Card)
{
	setName(prefix + "card");
	settings.setName(prefix + "settings");
	settings.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
	sounds.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
	fold.setName(prefix + "fold_card");
	for (auto *small : std::initializer_list<IconButton *>{&fold, &dice})
	{
		small->setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
		small->setFaint(true);
	}
	fold.onClick = [this] { if (onFold) onFold(); };
	focus.setTooltip("Open this module in Focus");
	focus.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
	focus.setColour(juce::TextButton::textColourOffId, ui::moduleInk(module));
	focus.onClick = [this] { ui.show(instrument::MainView::Focus, module); };
	settings.onClick = [this]
	{
		if (ui.view.focusOf(module).topic.load() == instrument::FocusPlace::UNOPENED)
			ModulePages::open(ui, module, ModulePages::instrumentOf(watcher));
		else
			focus.onClick();
	};
	name.setJustificationType(juce::Justification::centred);
	source.setName(prefix + "source");
	source.onClick = [this] { ModulePages::open(ui, module, instrument::FocusTopic::Source); };
	power.addMouseListener(this, true);
	ui.spots.add(power, MappingNames::knob(power.getName()));
	body.setGround(HEAD, ui::PANEL_CORNER, false); // round like the card at the top
	geom.onPick = [this] { power.switchOn(); };
	for (auto *part : std::initializer_list<juce::Component *>{&body, &power, &settings, &fold, &sounds, &dice, &focus, &name, &geom, &material, &exciter, &gestures, &keys, &steps, &pitch, &feel, &player})
		addAndMakeVisible(part);
	addChildComponent(source);
	addChildComponent(tarab);
	addChildComponent(voicing);
	addChildComponent(breath);
	addChildComponent(meaning);
	suffixes = knobSuffixes();
	for (const auto &suffix : suffixes)
	{
		knobs.push_back(makeCell(ui, prefix + juce::String(suffix), ui::moduleColour(module)));
		addChildComponent(*knobs.back());
	}
	refresh();
}

void ModuleCard::refresh()
{
	const bool off = watcher.bodyOff();
	settings.setVisible(!off);
	source.setVisible(!off && SourcePage::has(watcher));
	source.setButtonText(SourcePage::nameOf(watcher.exciter()));
	for (auto *route : std::initializer_list<juce::Component *>{&keys, &steps, &pitch, &feel, &player})
		route->setVisible(!off);
	steps.setEnabled(!watcher.playsItself());
	feel.setEnabled(!watcher.isTanpura());
	tarab.setVisible(!off && watcher.hasTarab());
	voicing.refresh();
	breath.refresh();
	meaning.refresh();
	material.refresh(watcher);
	geom.setAlpha(off ? 0.5f : 1.0f);
	exciter.setEnabled(!off);
	gestures.setEnabled(!off && watcher.hasDirectInput());
	gestures.setAlpha(gestures.isEnabled() ? 1.0f : 0.45f);
	const auto wanted = off ? std::string() : instrument::ModuleInstrument::suffix(geom.getChoice(), watcher.exciter(), ui.state.getRawParameterValue(prefix + "keytrack")->load() >= 0.5f);
	if (wanted != instrumentId || (instrument == nullptr) != wanted.empty())
	{
		instrumentId = wanted;
		instrument.reset();
		if (!wanted.empty())
		{
			instrument = std::make_unique<InstrumentMenu>(ui, module, wanted);
			addAndMakeVisible(*instrument);
		}
	}
	if (instrument != nullptr)
		instrument->refresh();
	for (std::size_t i = 0; i < knobs.size(); ++i)
		knobs[i]->setView(watcher.view(suffixes[i]));
	resized();
	repaint();
}

void ModuleCard::paint(juce::Graphics &g)
{
	ui::drawModuleFrame(g, getLocalBounds().toFloat(), module);
}

void ModuleCard::resized()
{
	auto area = getLocalBounds();
	const int columns = juce::jmax(LEAST_COLUMNS, (area.getWidth() - 2 * PAD) / COLUMN); // a wide card has more of them side by side
	const bool moves = area.getHeight() - HEAD - LISTS - GESTURES >= BODY_MIN + ParamKnob::MIN_HEIGHT; // else the gestures are in their view
	gestures.setVisible(moves);
	const int fixed = HEAD + LISTS + (moves ? GESTURES : 0);
	std::vector<ParamControl *> heard;
	SwitchRow::Switches switches;
	for (std::size_t i = 0; i < knobs.size(); ++i)
	{
		knobs[i]->setVisible(false);
		if (!knobs[i]->isEnabled() || !watcher.owns(suffixes[i]))
			continue;
		if (auto *one = dynamic_cast<ParamSwitch *>(knobs[i].get()))
			switches.push_back(one);
		else
			heard.push_back(knobs[i].get());
	}
	const int needed = (static_cast<int>(heard.size()) + columns - 1) / columns;
	const auto rowsIn = [needed](int room)
	{
		return juce::jlimit(0, needed, juce::jmax(juce::jmin(ROWS, (room - BODY_MIN) / ParamKnob::MIN_HEIGHT), (room - BODY_FULL) / ParamKnob::MIN_HEIGHT));
	};
	int space = area.getHeight() - fixed, line = SwitchRow::height(switches, area.getWidth() - 2 * PAD);
	if (rowsIn(space - line) < needed) // the knobs come first
	{
		switches.clear();
		line = 0;
	}
	space -= line;
	const int rows = rowsIn(space);
	const int spare = space - rows * ParamKnob::MIN_HEIGHT, most = juce::jmax(BODY_MAX, area.getWidth() * 2 / 5); // a wide card draws it larger
	const int bodyHeight = rows == 0 ? space : rows > ROWS ? juce::jlimit(BODY_FULL, most, space + HEAD - rows * KNOB_ROW) : juce::jlimit(BODY_MIN, most - 70, spare * 3 / 5 + 20);
	auto head = area.removeFromTop(HEAD);
	body.setBounds(area.removeFromTop(juce::jmin(bodyHeight, juce::jmax(0, area.getHeight() - (fixed - HEAD)))).withTop(0));
	layRoutes();
	layModes();
	fold.setBounds(body.getRight() - PAD - FOLD - 3, HEAD, FOLD, FOLD); // under the settings
	dice.setBounds(fold.getBounds().translated(-FOLD - SMALL_GAP, 0));
	head.reduce(PAD, 0);
	power.setBounds(head.removeFromLeft(44).withSizeKeepingCentre(44, 24));
	settings.setBounds(head.removeFromRight(30).withSizeKeepingCentre(30, 30));
	sounds.setBounds(head.removeFromRight(30).withSizeKeepingCentre(30, 30));
	if (source.isVisible())
		source.setBounds(head.removeFromRight(62).withSizeKeepingCentre(58, 28));
	head.removeFromLeft(GAP);
	auto names = head.removeFromLeft(juce::jmin(NAMES, head.getWidth())).reduced(0, 3);
	focus.setBounds(names.removeFromTop(names.getHeight() / 2));
	name.setBounds(names);

	area.reduce(PAD, 0);
	area.removeFromTop(GAP);
	const auto pair = [](juce::Rectangle<int> row, juce::Component &left, juce::Component *right)
	{
		if (right == nullptr)
			return left.setBounds(row);
		left.setBounds(row.removeFromLeft((row.getWidth() - GAP) / 2));
		row.removeFromLeft(GAP);
		right->setBounds(row);
	};
	pair(area.removeFromTop(PILL), geom, &material);
	gestures.setBounds(area.removeFromBottom((moves ? GESTURES : 0) + GAP).withTrimmedBottom(GAP));
	area.removeFromBottom(GAP);
	pair(area.removeFromBottom(PILL), exciter, instrument.get());
	const int height = rows > 0 ? juce::jmin(KNOB_ROW, (area.getHeight() - line) / rows) : 0;
	area = area.withSizeKeepingCentre(area.getWidth(), height * rows + line);
	for (auto *one : switches)
		one->setVisible(true);
	SwitchRow::lay(switches, area.removeFromBottom(line));
	for (int shown = 0; shown < juce::jmin(static_cast<int>(heard.size()), rows * columns); ++shown)
	{
		auto &knob = *heard[static_cast<std::size_t>(shown)];
		knob.setVisible(true);
		knob.setBounds(area.getX() + area.getWidth() * (shown % columns) / columns, area.getY() + shown / columns * height, area.getWidth() / columns, height);
	}
}

// At the foot of the drawing, across from the note it sounds.
void ModuleCard::layRoutes()
{
	auto row = body.getBounds().reduced(PAD, 0).withTrimmedBottom(ROUTES_FOOT).removeFromBottom(ROUTE);
	for (auto *route : std::initializer_list<juce::Component *>{&pitch, &steps, &keys, &feel, &player})
	{
		route->setBounds(row.removeFromRight(ROUTE));
		row.removeFromRight(ROUTES_GAP);
	}
	body.keepFoot(body.getRight() - row.getRight() - PAD);
}

// Down its left, under its switch; what its sympathetic strings are tuned to beside them.
void ModuleCard::layModes()
{
	const auto area = body.getBounds().withTrimmedTop(MODES_TOP).withTrimmedBottom(FOOT);
	int x = PAD;
	const std::pair<juce::Component *, const IconWell *> columns[] = {{&voicing, &voicing.icons()}, {&breath, &breath.icons()}, {&meaning, &meaning.icons()}};
	for (const auto &[column, icons] : columns)
	{
		const int width = icons->widthIn(area.getHeight());
		column->setVisible(width > 0);
		column->setBounds(x, area.getY(), width, icons->heightIn(area.getHeight()));
		x += width > 0 ? width + MODES_GAP : 0;
	}
	body.keepLeft(x > PAD ? x : 0);
	tarab.setBounds(body.getBounds().withTrimmedTop(HEAD).removeFromTop(TarabBadge::HEIGHT).withTrimmedLeft(x + 2).withTrimmedRight(PAD + 3 + 2 * (FOLD + SMALL_GAP)));
}

void ModuleCard::mouseDown(const juce::MouseEvent &e)
{
	if (e.mods.isPopupMenu() && e.eventComponent == &power && ui.learn)
		ui.learn(power.getName(), &power);
}
