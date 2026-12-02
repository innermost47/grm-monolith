// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <vector>
#include "../core/ParameterRegistry.h"
#include "../models/ModuleGeom.hpp"
#include "../models/ui.hpp"
#include "ChoiceList.h"
#include "SectionDivider.h"

// A module (or the room) as a front panel: sections titled like an analog synth, choices in pairs, knobs in
// three columns. Controls that mean nothing for the current body are greyed, and relabelled when their
// meaning changes with the body (shape, thickness, size).
class ParamPanel : public juce::Component, public juce::AudioProcessorValueTreeState::Listener
{
public:
	struct SectionSpec
	{
		juce::String title;
		std::vector<std::pair<juce::String, juce::String>> parameters; // id, label ("" = registry name)
	};

	ParamPanel(juce::AudioProcessorValueTreeState &apvts,
			   const juce::String &prefix,
			   const juce::String &title,
			   juce::Colour accentColour,
			   std::vector<SectionSpec> sectionSpecs,
			   std::function<void(const juce::String &, juce::Component *)> rightClickCb = {})
		: apvtsRef(apvts), modPrefix(prefix), moduleTitle(title), headerColour(accentColour), onRightClick(rightClickCb)
	{
		for (const auto &spec : sectionSpecs)
		{
			Section section;
			section.divider = std::make_unique<SectionDivider>(spec.title, accentColour);
			addAndMakeVisible(*section.divider);
			for (const auto &[id, label] : spec.parameters)
			{
				if (const auto *def = findDefinition(id))
				{
					addControl(apvts, *def, label.isEmpty() ? juce::String(def->name) : label, accentColour);
					section.members.push_back(controls.back().get());
				}
			}
			sections.push_back(std::move(section));
		}

		for (const auto *watched : {"geom", "keytrack"})
		{
			if (apvts.getParameter(prefix + watched) != nullptr)
				apvts.addParameterListener(prefix + watched, this);
		}
		updateEnabledStates();
	}

	~ParamPanel() override
	{
		for (const auto *watched : {"geom", "keytrack"})
		{
			if (apvtsRef.getParameter(modPrefix + watched) != nullptr)
				apvtsRef.removeParameterListener(modPrefix + watched, this);
		}
	}

	// The standard sections of a module panel; `couplings` are the sympathy pairs shown on this module.
	static std::vector<SectionSpec> moduleSections(const juce::String &prefix, const std::vector<std::pair<juce::String, juce::String>> &couplings)
	{
		auto ids = [&](std::initializer_list<const char *> suffixes)
		{
			std::vector<std::pair<juce::String, juce::String>> list;
			for (const auto *s : suffixes)
				list.push_back({prefix + s, ""});
			return list;
		};
		std::vector<SectionSpec> specs = {
			{"BODY", ids({"geom", "material", "keytrack", "pitch", "size", "thickness", "tension", "shape"})},
			{"RESONANCE", ids({"pos", "pickup", "loss", "tilt", "detune"})},
			{"EXCITATION", ids({"exciter", "force", "hardness", "release"})}};
		if (!couplings.empty())
			specs.push_back({"SYMPATHY", couplings});
		return specs;
	}

	void parameterChanged(const juce::String &, float) override
	{
		juce::Component::SafePointer<ParamPanel> safe(this);
		juce::MessageManager::callAsync([safe]()
										{ if (safe != nullptr) safe->updateEnabledStates(); });
	}

	void paint(juce::Graphics &g) override
	{
		auto bounds = getLocalBounds().toFloat();
		ui::Palette palette;

		g.setColour(juce::Colour(palette.charcoal));
		g.fillRoundedRectangle(bounds, 4.0f);
		g.setColour(juce::Colour(palette.darkGrey).withAlpha(0.7f));
		g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);

		auto headerArea = bounds.removeFromTop(HEADER_HEIGHT);
		g.setColour(juce::Colour(palette.charcoalDark));
		g.fillRoundedRectangle(headerArea.reduced(1.0f), 4.0f);
		g.setColour(headerColour);
		g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
		g.drawText(moduleTitle, headerArea, juce::Justification::centred);
	}

	void resized() override
	{
		auto area = getLocalBounds().reduced(PADDING);
		area.removeFromTop(HEADER_HEIGHT);
		const int columnWidth = (area.getWidth() - (KNOB_COLUMNS - 1) * GAP) / KNOB_COLUMNS;
		const int pairWidth = (area.getWidth() - GAP) / 2;

		for (auto &section : sections)
		{
			section.divider->setBounds(area.removeFromTop(DIVIDER_HEIGHT));

			std::vector<ParamControl *> choices, knobs;
			for (auto *c : section.members)
				(dynamic_cast<juce::Slider *>(c->control.get()) != nullptr ? knobs : choices).push_back(c);

			for (size_t i = 0; i < choices.size(); i += 2)
			{
				auto row = area.removeFromTop(LABEL_HEIGHT + CHOICE_HEIGHT);
				for (size_t j = i; j < std::min(i + 2, choices.size()); ++j)
				{
					auto cell = row.removeFromLeft(pairWidth);
					row.removeFromLeft(GAP);
					choices[j]->label->setBounds(cell.removeFromTop(LABEL_HEIGHT));
					choices[j]->control->setBounds(cell);
				}
				area.removeFromTop(ROW_GAP);
			}

			for (size_t i = 0; i < knobs.size(); i += KNOB_COLUMNS)
			{
				auto row = area.removeFromTop(LABEL_HEIGHT + KNOB_HEIGHT);
				for (size_t j = i; j < std::min(i + KNOB_COLUMNS, knobs.size()); ++j)
				{
					auto cell = row.removeFromLeft(columnWidth);
					row.removeFromLeft(GAP);
					knobs[j]->label->setBounds(cell.removeFromTop(LABEL_HEIGHT));
					knobs[j]->control->setBounds(cell);
				}
				area.removeFromTop(ROW_GAP);
			}
		}
	}

	void mouseDown(const juce::MouseEvent &e) override
	{
		if (!e.mods.isPopupMenu())
			return;
		for (auto &ctrl : controls)
		{
			if (e.eventComponent == ctrl->label.get() || e.eventComponent == ctrl->control.get() ||
				ctrl->control->isParentOf(e.eventComponent) || ctrl->label->isParentOf(e.eventComponent))
			{
				if (onRightClick)
					onRightClick(ctrl->paramId, ctrl->control.get());
				return;
			}
		}
	}

	struct ParamControl
	{
		juce::String paramId;
		juce::String baseName;
		std::unique_ptr<juce::Label> label;
		std::unique_ptr<juce::Component> control;
		std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttach;
		std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAttach;
		std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAttach;
	};

	const std::vector<std::unique_ptr<ParamControl>> &getControls() const { return controls; }

private:
	struct Section
	{
		std::unique_ptr<SectionDivider> divider;
		std::vector<ParamControl *> members;
	};

	static constexpr int PADDING = 6;
	static constexpr float HEADER_HEIGHT = 28.0f;
	static constexpr int DIVIDER_HEIGHT = 16;
	static constexpr int LABEL_HEIGHT = 13;
	static constexpr int CHOICE_HEIGHT = 22;
	static constexpr int KNOB_HEIGHT = 34;
	static constexpr int KNOB_COLUMNS = 3;
	static constexpr int GAP = 4;
	static constexpr int ROW_GAP = 3;

	static const instrument::ParamDef *findDefinition(const juce::String &id)
	{
		for (const auto &def : instrument::ParameterRegistry::definitions())
		{
			if (id == juce::String(def.id))
				return &def;
		}
		return nullptr;
	}

	int readChoice(const char *suffix) const
	{
		auto *param = apvtsRef.getRawParameterValue(modPrefix + suffix);
		return param ? static_cast<int>(std::lround(param->load())) : 0;
	}

	ParamControl *control(const char *suffix) const
	{
		for (auto &c : controls)
		{
			if (c->paramId == modPrefix + suffix)
				return c.get();
		}
		return nullptr;
	}

	void setState(const char *suffix, bool enabled, const juce::String &label = {})
	{
		if (auto *c = control(suffix))
		{
			c->control->setEnabled(enabled);
			c->label->setEnabled(enabled);
			if (label.isNotEmpty())
				c->baseName = label;
			c->label->setText(c->baseName, juce::dontSendNotification);
		}
	}

	// What each knob means for the current body.
	void updateEnabledStates()
	{
		using namespace instrument;
		const int geom = readChoice("geom");
		const bool off = geom == GEOM_OFF;
		const bool keytrack = readChoice("keytrack") != 0;
		const bool air = geom == GEOM_OPEN_TUBE || geom == GEOM_CLOSED_TUBE || geom == GEOM_CONE;
		const bool vocal = geom == GEOM_VOCAL_TRACT;

		for (auto &c : controls)
		{
			const bool always = c->paramId.endsWith("_geom") || c->paramId.startsWith("coup_");
			c->control->setEnabled(always || !off);
			c->label->setEnabled(always || !off);
		}
		if (off)
			return;

		static const char *SHAPE_LABELS[GEOM_COUNT] = {"Shape", "Shape", "Undercut", "Dense / Kettle", "Flat / Bell", "Aspect",
													   "Shape", "Shape", "Taper", "Vowel a-e-i-o-u"};
		const bool hasShape = geom != GEOM_STRING && geom != GEOM_OPEN_TUBE && geom != GEOM_CLOSED_TUBE;
		setState("shape", hasShape, SHAPE_LABELS[juce::jlimit(0, GEOM_COUNT - 1, geom)]);
		setState("material", !air && !vocal);
		setState("tension", geom == GEOM_STRING || geom == GEOM_MEMBRANE, geom == GEOM_MEMBRANE ? "Tension N/m" : "Tension N");
		setState("thickness", !vocal, geom == GEOM_STRING ? "Diameter" : (air ? "Bore Radius" : "Thickness"));
		setState("size", vocal || !keytrack, vocal ? "Tract Length" : "Size");
		setState("keytrack", !vocal);
		repaint();
	}

	void addControl(juce::AudioProcessorValueTreeState &apvts, const instrument::ParamDef &def, const juce::String &displayName, juce::Colour knobColour)
	{
		auto ctrl = std::make_unique<ParamControl>();
		ctrl->paramId = def.id;
		ctrl->baseName = displayName;

		ctrl->label = std::make_unique<juce::Label>("", displayName);
		ctrl->label->setFont(juce::FontOptions(10.5f, juce::Font::bold));
		ctrl->label->setJustificationType(juce::Justification::centred);
		ctrl->label->setColour(juce::Label::textColourId, juce::Colour(210, 215, 220));
		ctrl->label->addMouseListener(this, true);
		addAndMakeVisible(*ctrl->label);

		if (def.type == instrument::ParamType::Choice)
		{
			auto combo = std::make_unique<juce::ComboBox>();
			ChoiceList::fill(*combo, def.id);
			ctrl->comboAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, def.id, *combo);
			combo->addMouseListener(this, true);
			addAndMakeVisible(*combo);
			ctrl->control = std::move(combo);
		}
		else if (def.type == instrument::ParamType::Bool)
		{
			auto btn = std::make_unique<juce::ToggleButton>(); // the label above names it
			ctrl->buttonAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, def.id, *btn);
			btn->addMouseListener(this, true);
			addAndMakeVisible(*btn);
			ctrl->control = std::move(btn);
		}
		else
		{
			auto slider = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
			slider->setColour(juce::Slider::rotarySliderFillColourId, knobColour);
			const juce::String unitCopy = def.unit;
			slider->textFromValueFunction = [unitCopy](double v)
			{ return ui::formatCompactSliderValue(v, unitCopy); };
			slider->updateText();
			ctrl->sliderAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, def.id, *slider);
			slider->addMouseListener(this, true);
			addAndMakeVisible(*slider);
			ctrl->control = std::move(slider);
		}

		controls.push_back(std::move(ctrl));
	}

	juce::AudioProcessorValueTreeState &apvtsRef;
	juce::String modPrefix;
	juce::String moduleTitle;
	juce::Colour headerColour;
	std::function<void(const juce::String &, juce::Component *)> onRightClick;
	std::vector<std::unique_ptr<ParamControl>> controls;
	std::vector<Section> sections;
};
