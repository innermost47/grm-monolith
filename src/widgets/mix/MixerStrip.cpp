// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mix/MixerStrip.h"
#include "PluginProcessor.h"
#include "core/mix/MixerConstants.hpp"
#include "core/modules/ParameterRegistry.h"

using Kind = instrument::MixerChannel::Kind;

namespace
{
	constexpr int NAME = 22, INSTRUMENT = 16, KEYS = 26, HEAD = 34, GAP = 5, EDGE = 4;
}

MixerStrip::MixerStrip(UiContext &context, instrument::MixerChannel carried) : ui(context), channel(carried)
{
	if (channel.kind == Kind::Module || channel.kind == Kind::Input)
		carryModule();
	else if (channel.kind == Kind::Master)
		carryMaster();
	else
		setName("Free strip " + juce::String(channel.index + 1));
	for (auto *part : std::initializer_list<juce::Component *>{level.get(), pan.get(), gain.get(), instrument.get(), mute.get(), solo.get(), output.get()})
		if (part != nullptr)
			addAndMakeVisible(part);
	if (channel.kind != Kind::Free)
		for (auto *part : std::initializer_list<juce::Component *>{level.get(), pan.get(), gain.get(), instrument.get()})
			if (part != nullptr)
				part->addMouseListener(this, true); // the whole strip chooses its module, but for its keys: muting a track must not carry away what is being written
}

void MixerStrip::carryModule()
{
	const auto &p = ui::palette();
	const int module = channel.index;
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(module));
	const auto colour = ui::moduleColour(module);
	auto &processor = ui.processor;
	setName(prefix + "strip");
	level = std::make_unique<Fader>(ui, prefix + instrument::mixer::LEVEL_ID, colour, [&processor, module] { return std::array<float, 2>{processor.getModulePeakL(module), processor.getModulePeakR(module)}; });
	pan = std::make_unique<ParamKnob>(ui, prefix + "pan", colour, ParamKnob::Value::Beside);
	if (channel.kind == Kind::Module)
	{
		instrument = std::make_unique<InstrumentName>(ui, module);
		instrument->setJustificationType(juce::Justification::centred);
	}
	mute = std::make_unique<ParamButton>(ui, prefix + instrument::mixer::MUTE_ID, juce::Colour(p.terracottaLight), "M");
	mute->getButton().setTooltip("Mute this strip. Its sympathetic connections stay active.");
	solo = std::make_unique<ParamButton>(ui, prefix + instrument::mixer::SOLO_ID, juce::Colour(p.gold), "S");
	solo->getButton().setTooltip("Hear only the strips in solo");
	if (channel.kind == Kind::Module && processor.isHostDriven())
	{
		output = std::make_unique<ParamButton>(ui, prefix + instrument::STEM_ROOM_ID, colour, "Dry", "Room");
		output->getButton().setTooltip("What this module's separate output carries when the host enables it: the module dry, or in the room");
	}
}

void MixerStrip::carryMaster()
{
	const juce::Colour gold(ui::palette().gold);
	auto &processor = ui.processor;
	setName("Master strip");
	level = std::make_unique<Fader>(ui, instrument::mixer::MASTER_ID, gold, [&processor] { return std::array<float, 2>{processor.getMasterPeakL(), processor.getMasterPeakR()}; });
	gain = std::make_unique<ParamValue>(ui, instrument::mixer::MASTER_ID, gold, juce::Justification::centred);
	gain->textOf = [](double db) { return juce::String(db, 1) + " dB"; };
	mark = std::make_unique<RecordMark>(ui);
	mark->onChange = [this] { repaint(); };
	addAndMakeVisible(*mark);
}

juce::Rectangle<int> MixerStrip::takeNames(juce::Rectangle<int> &area) const
{
	return standing() ? area.removeFromBottom(getHeight() >= NAMED_FROM ? NAME + INSTRUMENT : NAME) : area.removeFromTop(NAME);
}

juce::Rectangle<int> MixerStrip::nameBounds() const
{
	auto area = getLocalBounds().reduced(EDGE, 5);
	return takeNames(area).withHeight(NAME);
}

void MixerStrip::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	if (channel.kind == Kind::Free)
		return paintFree(g);
	const bool master = channel.kind == Kind::Master;
	const auto frame = getLocalBounds().toFloat();
	g.setColour(juce::Colour(p.charcoalLight).withAlpha(0.7f));
	g.fillRoundedRectangle(frame, 12.0f);
	if (instrument::input::external(channel.index))
	{
		g.setColour(ui::moduleColour(channel.index));
		g.fillRoundedRectangle(frame.reduced(9.0f, 2.0f).withHeight(3.0f), 1.5f);
	}
	if (master ? ui.view.showsMaster() : !ui.view.showsMaster() && ui.view.mixPlace() == channel.index)
	{
		const auto colour = master ? juce::Colour(p.gold) : ui::moduleColour(channel.index);
		g.setColour(colour.withAlpha(0.14f));
		g.fillRoundedRectangle(frame, 12.0f);
		g.setColour(colour);
		g.drawRoundedRectangle(frame.reduced(1.0f), 11.0f, 2.0f);
	}
	if (master && mark->shows() && mark->getBounds() == nameBounds())
		return; // there is room for one of them
	g.setColour(master ? juce::Colour(p.gold) : ui::moduleInk(channel.index));
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	g.drawFittedText(master ? juce::String("Master") : ui.processor.inputNames().label(channel.index), nameBounds(), juce::Justification::centred, 1, 0.8f);
}

void MixerStrip::paintFree(juce::Graphics &g) const
{
	const auto &p = ui::palette();
	g.setColour(juce::Colour(p.charcoalLight).withAlpha(0.45f));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 12.0f);
	g.setColour(juce::Colour(p.mediumGrey).withAlpha(0.5f));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawText(juce::String(channel.index + 1), nameBounds(), juce::Justification::centred);
}

void MixerStrip::resized()
{
	if (level == nullptr)
		return;
	auto area = getLocalBounds().reduced(EDGE, 5);
	const bool stands = standing();
	const auto names = takeNames(area);
	if (instrument)
	{
		instrument->setVisible(names.getHeight() > NAME);
		instrument->setBounds(names.withTrimmedTop(NAME));
	}
	if (mark)
		mark->setBounds(names.getHeight() > NAME ? names.withTrimmedTop(NAME) : names);
	if (pan)
		pan->setVisible(stands);
	if (stands)
	{
		const auto head = area.removeFromTop(HEAD);
		if (gain)
			gain->setBounds(head.withSizeKeepingCentre(head.getWidth(), 24));
		if (pan)
			pan->setBounds(head);
		area.removeFromTop(GAP);
	}

	auto keys = area.removeFromBottom(KEYS);
	if (gain && !stands)
		gain->setBounds(keys);
	if (mute && solo)
	{
		mute->setBounds(keys.removeFromLeft(keys.getWidth() / 2).withTrimmedRight(2));
		solo->setBounds(keys.withTrimmedLeft(2));
	}
	if (output)
	{
		output->setVisible(getHeight() >= OUTPUT_FROM);
		if (output->isVisible())
			output->setBounds(area.removeFromBottom(KEYS + 4).withTrimmedBottom(4));
	}
	else if (gain && getHeight() >= OUTPUT_FROM && ui.processor.isHostDriven())
		area.removeFromBottom(KEYS + 4); // every fader has the same travel
	area.removeFromBottom(GAP);
	level->setBounds(stands ? area : area.withSizeKeepingCentre(area.getWidth(), juce::jmin(24, area.getHeight())));
}

void MixerStrip::mouseDown(const juce::MouseEvent &)
{
	if (channel.kind == Kind::Module || channel.kind == Kind::Input)
		ui.view.choosePlace(channel.index); // every view and every panel follows
	else if (channel.kind == Kind::Master)
		ui.view.chooseMaster(); // the mixer alone
}
