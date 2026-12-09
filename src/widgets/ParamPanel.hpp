// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <limits>
#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <vector>
#include "../core/ParameterRegistry.h"
#include "../models/ModuleGeom.hpp"
#include "../models/ui.hpp"
#include "AnalogSwitch.h"
#include "IconChoiceSelector.h"
#include "SectionDivider.h"

// A module (or the room) as a front panel: sections titled like an analog synth, choices as rows of icons
// (the label names the selected one), switches, knobs in three columns. Controls that mean nothing for the current body are greyed, and relabelled when their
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

	// The standard sections of a module panel.
	static std::vector<SectionSpec> moduleSections(const juce::String &prefix)
	{
		auto ids = [&](const std::vector<std::string> &suffixes)
		{
			std::vector<std::pair<juce::String, juce::String>> list;
			for (const auto &s : suffixes)
				list.push_back({prefix + juce::String(s), ""});
			return list;
		};
		std::vector<SectionSpec> specs = {
			{"BODY", ids({"geom", "material", "keytrack", "pitch", "size", "thickness", "tension", "shape"})},
			{"RESONANCE", ids({"pos", "pickup", "loss", "tilt", "detune"})},
			{"EXCITATION", ids({"exciter", "force", "hardness", "release"})},
			{"SNARES", ids(instrument::ParameterRegistry::snareUnitSuffixes())}};
		return specs;
	}

	// Every sympathy pair of modules, named after both ("Alpha · Beta").
	static std::vector<SectionSpec> sympathySections()
	{
		std::vector<std::pair<juce::String, juce::String>> pairs;
		for (int a = 0; a < instrument::NUM_MODULES; ++a)
			for (int b = a + 1; b < instrument::NUM_MODULES; ++b)
				pairs.push_back({instrument::ParameterRegistry::couplingId(a, b),
								 juce::String(instrument::MODULE_NAMES[a]) + juce::String(juce::CharPointer_UTF8(ui::LABEL_SEPARATOR)) +
									 instrument::MODULE_NAMES[b]});
		return {{"BRIDGES", pairs}};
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

		ui::drawPanelFrame(g, bounds);

		auto headerArea = bounds.removeFromTop(HEADER_HEIGHT);
		g.setColour(juce::Colour(palette.charcoalDark));
		g.fillRoundedRectangle(headerArea.reduced(1.0f), 4.0f);
		g.setColour(headerColour);
		g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
		g.drawText(moduleTitle, headerArea, juce::Justification::centred);
	}

	void resized() override
	{
		layOut(true);
	}

	// The height the panel needs to show all its controls, measured by the same pass that places them.
	int contentHeight()
	{
		return layOut(false);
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
		IconChoiceSelector *selector = nullptr; // set for choice parameters, owned by `control`

		// The label's text: the name, followed by the selected choice for a choice parameter.
		juce::String displayName() const { return selector != nullptr ? selector->caption(baseName) : baseName; }
		std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAttach;
	};

	const std::vector<std::unique_ptr<ParamControl>> &getControls() const { return controls; }

private:
	// Places every section's controls from the top (when `apply`) and returns the height they take.
	int layOut(bool apply)
	{
		auto area = getLocalBounds().reduced(PADDING).withHeight(std::numeric_limits<int>::max() / 2);
		const int top = getLocalBounds().getY();
		area.removeFromTop(static_cast<int>(HEADER_HEIGHT));
		const int columnWidth = (area.getWidth() - (KNOB_COLUMNS - 1) * GAP) / KNOB_COLUMNS;
		const int pairWidth = (area.getWidth() - GAP) / 2;
		const auto place = [apply](juce::Component &component, juce::Rectangle<int> bounds)
		{
			if (apply)
				component.setBounds(bounds);
		};

		for (auto &section : sections)
		{
			place(*section.divider, area.removeFromTop(DIVIDER_HEIGHT));

			std::vector<ParamControl *> choices, switches, knobs;
			for (auto *c : section.members)
				(c->selector != nullptr ? choices : (dynamic_cast<AnalogSwitch *>(c->control.get()) != nullptr ? switches : knobs)).push_back(c);

			for (auto *choice : choices)
			{
				auto row = area.removeFromTop(LABEL_HEIGHT + CHOICE_HEIGHT);
				place(*choice->label, row.removeFromTop(LABEL_HEIGHT));
				place(*choice->control, row.withSizeKeepingCentre(juce::jmin(row.getWidth(), maxSelectorWidth(*choice->selector)), row.getHeight()));
				area.removeFromTop(ROW_GAP);
			}

			for (auto *toggle : switches)
			{
				auto row = area.removeFromTop(SWITCH_HEIGHT);
				place(*toggle->label, row.removeFromLeft(pairWidth));
				row.removeFromLeft(GAP);
				place(*toggle->control, row.withWidth(juce::jmin(row.getWidth(), SWITCH_WIDTH)));
				area.removeFromTop(ROW_GAP);
			}

			for (size_t i = 0; i < knobs.size(); i += KNOB_COLUMNS)
			{
				auto row = area.removeFromTop(LABEL_HEIGHT + KNOB_HEIGHT);
				for (size_t j = i; j < std::min(i + KNOB_COLUMNS, knobs.size()); ++j)
				{
					auto cell = row.removeFromLeft(columnWidth);
					row.removeFromLeft(GAP);
					place(*knobs[j]->label, cell.removeFromTop(LABEL_HEIGHT));
					place(*knobs[j]->control, cell);
				}
				area.removeFromTop(ROW_GAP);
			}
		}
		return area.getY() - top + PADDING;
	}

	struct Section
	{
		std::unique_ptr<SectionDivider> divider;
		std::vector<ParamControl *> members;
	};

	static constexpr int PADDING = 6;
	static constexpr float HEADER_HEIGHT = 28.0f;
	static constexpr int DIVIDER_HEIGHT = 16;
	static constexpr int LABEL_HEIGHT = 13;
	static constexpr int CHOICE_HEIGHT = 24;
	static constexpr int MAX_CHOICE_CELL = 30; // icon cells stay square-ish when few choices share a wide row
	static constexpr int SWITCH_HEIGHT = 18;
	static constexpr int SWITCH_WIDTH = 64;
	static constexpr int KNOB_HEIGHT = 34;
	static constexpr int KNOB_COLUMNS = 3;
	static constexpr int GAP = 4;
	static constexpr int ROW_GAP = 3;

	static int maxSelectorWidth(const IconChoiceSelector &selector)
	{
		const int count = selector.getNumChoices();
		return count * MAX_CHOICE_CELL + (count - 1) * GAP;
	}

	static void refreshLabel(ParamControl &c)
	{
		c.label->setText(c.displayName(), juce::dontSendNotification);
	}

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
			refreshLabel(*c);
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
		for (const auto &id : instrument::ParameterRegistry::snareUnitSuffixes())
			setState(id.c_str(), instrument::drivesSnareUnit(geom));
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
			auto selector = std::make_unique<IconChoiceSelector>(apvts, def.id, knobColour);
			ctrl->selector = selector.get();
			selector->onChange = [c = ctrl.get()]
			{ refreshLabel(*c); };
			selector->addMouseListener(this, true);
			addAndMakeVisible(*selector);
			ctrl->control = std::move(selector);
			refreshLabel(*ctrl);
		}
		else if (def.type == instrument::ParamType::Bool)
		{
			auto btn = std::make_unique<AnalogSwitch>(knobColour); // the label beside it names it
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
