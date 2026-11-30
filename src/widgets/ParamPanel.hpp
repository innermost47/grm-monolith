// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../models/ui.hpp"

class ParamPanel : public juce::Component
{
public:
	ParamPanel(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, const juce::String& title, juce::Colour accentColour)
	{
		moduleTitle = title;
		headerColour = accentColour;

		const auto& defs = instrument::get_model_parameters();
		for (const auto& def : defs)
		{
			if (juce::String(def.id).startsWith(prefix) && !juce::String(def.id).contains("lfo_"))
			{
				auto ctrl = std::make_unique<ParamControl>();
				ctrl->paramId = def.id;
				ctrl->baseName = def.name;

				ctrl->label = std::make_unique<juce::Label>("", def.name);
				ctrl->label->setFont(juce::FontOptions(11.0f, juce::Font::bold));
				ctrl->label->setJustificationType(juce::Justification::centred);
				ctrl->label->setColour(juce::Label::textColourId, juce::Colour(210, 215, 220));
				addAndMakeVisible(*ctrl->label);

				if (def.type == grm::ParamType::Choice)
				{
					auto combo = std::make_unique<juce::ComboBox>();
					for (int i = 0; i < static_cast<int>(def.choices.size()); ++i)
						combo->addItem(def.choices[i], i + 1);
					ctrl->comboAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, def.id, *combo);
					addAndMakeVisible(*combo);
					ctrl->control = std::move(combo);
				}
				else if (def.type == grm::ParamType::Bool)
				{
					auto btn = std::make_unique<juce::ToggleButton>(def.name);
					ctrl->buttonAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, def.id, *btn);
					addAndMakeVisible(*btn);
					ctrl->control = std::move(btn);
				}
				else
				{
					auto slider = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
					slider->setColour(juce::Slider::rotarySliderFillColourId, accentColour);
					const juce::String unitCopy = def.unit;
					slider->textFromValueFunction = [unitCopy](double v) {
						return ui::formatCompactSliderValue(v, unitCopy);
						};
					slider->updateText();
					ctrl->sliderAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, def.id, *slider);
					addAndMakeVisible(*slider);
					ctrl->control = std::move(slider);
				}

				controls.push_back(std::move(ctrl));
			}
		}

		auto it = std::find_if(controls.begin(), controls.end(), [](const auto& c) {
			return c->paramId.endsWith("_geom");
			});
		if (it != controls.end())
		{
			auto geomCtrl = std::move(*it);
			controls.erase(it);
			controls.push_back(std::move(geomCtrl));
		}
	}

	void paint(juce::Graphics& g) override
	{
		auto bounds = getLocalBounds().toFloat();
		ui::Palette palette;

		g.setColour(juce::Colour(palette.charcoal));
		g.fillRoundedRectangle(bounds, 4.0f);

		g.setColour(juce::Colour(palette.darkGrey).withAlpha(0.7f));
		g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);

		auto headerArea = bounds.removeFromTop(28.0f);
		g.setColour(juce::Colour(palette.charcoalDark));
		g.fillRoundedRectangle(headerArea.reduced(1.0f), 4.0f);

		g.setColour(headerColour);
		g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
		g.drawText(moduleTitle, headerArea, juce::Justification::centred);
	}

	void resized() override
	{
		auto bounds = getLocalBounds().reduced(6, 6);
		bounds.removeFromTop(30.0f);

		int y = bounds.getY();
		int x = bounds.getX();
		int w = bounds.getWidth();

		for (size_t i = 0; i < controls.size(); ++i)
		{
			auto& ctrl = controls[i];
			bool isCombo = (dynamic_cast<juce::ComboBox*>(ctrl->control.get()) != nullptr);
			bool isSlider = (dynamic_cast<juce::Slider*>(ctrl->control.get()) != nullptr);

			if (isCombo)
			{
				if (i + 1 < controls.size() && dynamic_cast<juce::ComboBox*>(controls[i + 1]->control.get()) != nullptr)
				{
					float halfW = (w - 4.0f) * 0.5f;

					ctrl->label->setBounds(x, y, static_cast<int>(halfW), 13);
					ctrl->control->setBounds(x, y + 14, static_cast<int>(halfW), 22);

					auto& ctrlR = controls[i + 1];
					int xR = static_cast<int>(x + halfW + 4.0f);
					ctrlR->label->setBounds(xR, y, static_cast<int>(halfW), 13);
					ctrlR->control->setBounds(xR, y + 14, static_cast<int>(halfW), 22);

					y += 40;
					i++;
				}
				else
				{
					ctrl->label->setBounds(x, y, w, 13);
					y += 14;
					ctrl->control->setBounds(x, y, w, 22);
					y += 24;
				}
			}
			else if (isSlider)
			{
				if (i + 1 < controls.size() && dynamic_cast<juce::Slider*>(controls[i + 1]->control.get()) != nullptr)
				{
					float halfW = (w - 4.0f) * 0.5f;

					ctrl->label->setBounds(x, y, static_cast<int>(halfW), 13);
					ctrl->control->setBounds(x, y + 14, static_cast<int>(halfW), 36);

					auto& ctrlR = controls[i + 1];
					int xR = static_cast<int>(x + halfW + 4.0f);
					ctrlR->label->setBounds(xR, y, static_cast<int>(halfW), 13);
					ctrlR->control->setBounds(xR, y + 14, static_cast<int>(halfW), 36);

					y += 52;
					i++;
				}
				else
				{
					ctrl->label->setBounds(x, y, w, 13);
					y += 14;
					ctrl->control->setBounds(x, y, w, 36);
					y += 42;
				}
			}
			else
			{
				ctrl->label->setBounds(x, y, w, 13);
				y += 14;
				ctrl->control->setBounds(x, y, w, 24);
				y += 26;
			}
		}
	}

	int getRequiredHeight() const
	{
		int h = 32 + 10;
		for (size_t i = 0; i < controls.size(); ++i)
		{
			auto& ctrl = controls[i];
			if (dynamic_cast<juce::ComboBox*>(ctrl->control.get()) != nullptr)
			{
				if (i + 1 < controls.size() && dynamic_cast<juce::ComboBox*>(controls[i + 1]->control.get()) != nullptr)
				{
					h += 36 + 3;
					i++;
				}
				else
				{
					h += 36 + 3;
				}
			}
			else if (dynamic_cast<juce::Slider*>(ctrl->control.get()) != nullptr)
			{
				if (i + 1 < controls.size() && dynamic_cast<juce::Slider*>(controls[i + 1]->control.get()) != nullptr)
				{
					h += 50 + 3;
					i++;
				}
				else
				{
					h += 50 + 3;
				}
			}
			else
			{
				h += 38 + 3;
			}
		}
		return h;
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

	const std::vector<std::unique_ptr<ParamControl>>& getControls() const { return controls; }

private:
	std::vector<std::unique_ptr<ParamControl>> controls;
	juce::String moduleTitle;
	juce::Colour headerColour;
};