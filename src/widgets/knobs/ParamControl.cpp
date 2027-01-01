// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/knobs/ParamControl.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "style/MenuPlace.h"

namespace
{
	int indexOf(const juce::String &id)
	{
		const auto &all = instrument::ParameterRegistry::definitions();
		for (std::size_t i = 0; i < all.size(); ++i)
			if (id == juce::String(all[i].id))
				return static_cast<int>(i);
		jassertfalse;
		return 0;
	}
}

ParamControl::ParamControl(UiContext &context, const juce::String &parameterId, juce::Colour colour)
	: ui(context), accent(colour), parameter(*context.state.getParameter(parameterId)), id(parameterId), index(indexOf(parameterId))
{
	caption = instrument::ParameterRegistry::definitions()[static_cast<std::size_t>(index)].name;
	ui.spots.add(*this, instrument::MappingTarget::knob(index));
	ui.frames.add(this);
}

ParamControl::~ParamControl() { ui.frames.remove(this); }

void ParamControl::adopt(juce::Component &touched)
{
	touchedPart = &touched;
	touched.addMouseListener(this, true);
	touched.setTitle(caption);
}

void ParamControl::tellWhileDragged(juce::Slider &slider)
{
	told = &slider;
	parentHierarchyChanged();
}

void ParamControl::parentHierarchyChanged()
{
	if (told != nullptr)
		told->setPopupDisplayEnabled(true, false, ui::popupParent(*this));
}

void ParamControl::setCaption(const juce::String &text)
{
	if (text == caption)
		return;
	caption = text;
	if (touchedPart != nullptr)
		touchedPart->setTitle(text);
	repaint();
}

void ParamControl::setView(const instrument::ControlView &view)
{
	setCaption(view.label);
	setEnabled(view.heard);
	auto *tip = dynamic_cast<juce::SettableTooltipClient *>(touchedPart);
	if (tip == nullptr || (!reasoned && view.why.empty()))
		return;
	if (!reasoned)
		ownTip = tip->getTooltip();
	reasoned = !view.why.empty();
	tip->setTooltip(reasoned ? juce::String(view.why) : ownTip);
}

ParamControl::Midi ParamControl::midiState() const
{
	const auto &learn = ui.processor.getMidiLearnManager();
	if (learn.isLearning(index))
		return ui.blink ? Midi::Waiting : Midi::WaitingDark;
	return learn.mapping(index) >= 0 ? Midi::Mapped : Midi::None;
}

void ParamControl::frame(double)
{
	if (!isShowing())
		return;
	const auto now = midiState();
	const auto &learn = ui.processor.getMidiLearnManager();
	const int first = learn.mapping(index), many = learn.mappingCount(index);
	const bool told = ui.view.mapping.load(); // the veil says it
	if (now == midi && first == controller && many == controllers && told == veiled)
		return;
	veiled = told;
	midi = now;
	controller = first;
	controllers = many;
	repaint(captionBounds());
}

void ParamControl::paint(juce::Graphics &g)
{
	const auto area = captionBounds();
	if (area.isEmpty())
		return;
	juce::String text = caption;
	auto colour = juce::Colour(ui::palette().warmWhite);
	if (midi == Midi::Waiting || midi == Midi::WaitingDark)
	{
		text = midi == Midi::Waiting ? "Move or play" : "";
		colour = juce::Colour(ui::palette().amber);
	}
	else if (midi == Midi::Mapped && !veiled)
	{
		text = ui.processor.getMidiLearnManager().label(controller) + (controllers > 1 ? " +" + juce::String(controllers - 1) : juce::String()) + "  " + caption;
		colour = juce::Colour(ui::palette().goldLight);
	}
	g.setColour(colour.withMultipliedAlpha(isEnabled() ? 1.0f : 0.35f));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawFittedText(text, area, captionSide(), 1, 0.7f);
}

void ParamControl::mouseDown(const juce::MouseEvent &e)
{
	if (resting != nullptr) // before a second click can come
		resting->setDoubleClickReturnValue(true, ui.processor.knobRests().of(id.toStdString()));
	if (e.mods.isPopupMenu() && ui.learn)
		ui.learn(id, touchedPart != nullptr ? touchedPart : this);
}
