// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/ParamControl.h"

// A parameter as a knob: its name under it, its value under the name when there is room, and the light dot of the gesture
// that moves it. Where names are out of place, the knob is small and its value alone stands beside it; where they are short,
// name and value share a line.
class ParamKnob final : public ParamControl
{
public:
	enum class Value { Under, Beside, WithName, Hidden }; // hidden: the dial alone, neither name nor value
	ParamKnob(UiContext &context, const juce::String &parameterId, juce::Colour accent, Value place = Value::Under);

	~ParamKnob() override;

	juce::Slider &getSlider() { return *slider; }
	void setHelp(const juce::String &tip) { slider->setTooltip(tip); }
	void setMover(std::function<std::optional<float>()> place) { mover = std::move(place); } // what takes it elsewhere than in the hand, 0 to 1
	void setBound(std::function<double(double)> bound); // what the hand may ask
	void setText(std::function<juce::String(double)> textOf); // in place of the value with its unit
	void paint(juce::Graphics &g) override;
	void paintOverChildren(juce::Graphics &g) override; // where no name can say that it waits for its controller
	void resized() override;

	void keepValue() { valued = true; }						  // written under the name even where the dial has to be small for it

	static constexpr int MIN_HEIGHT = 58;  // name included
	static constexpr int WITH_VALUE = 84;  // from here the value is written too

private:
	void frame(double elapsedSeconds) override;
	juce::Rectangle<int> captionBounds() const override;
	bool showsValue() const { return place != Value::Hidden && (place != Value::Under || valued || getHeight() >= WITH_VALUE); }
	int textHeight() const { return place == Value::Hidden ? 0 : CAPTION_HEIGHT * (place == Value::Under && showsValue() ? 2 : 1); }
	juce::Justification captionSide() const override { return place == Value::WithName ? juce::Justification::centredRight : juce::Justification::centred; }
	juce::Rectangle<int> valueBounds() const;

	void hold(bool on);

	const Value place;
	int feelModule = -1;
	bool forceDial = false, valued = false;
	bool held = false, asks = false;
	std::function<std::optional<float>()> mover;

	std::unique_ptr<juce::Slider> slider;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> link;
};
