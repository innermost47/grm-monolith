// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/recording/TakeStore.h"
#include "support/stage/Studio.hpp"
#include "widgets/recording/TakePage.h"

// A take in its editor, and the hands that work on it.
namespace grmtest::studio
{
	inline constexpr int SECOND = static_cast<int>(RATE);

	// Strokes that ring, each softer than the last eight, as something that was played.
	inline juce::File played(const juce::File &folder, const juce::String &name, double seconds, const TakeNotes &notes = {})
	{
		const auto place = folder.getChildFile("Untitled");
		place.createDirectory();
		const auto file = place.getChildFile(name + ".wav");
		std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::FileOutputStream>(file);
		const auto writer = juce::WavAudioFormat().createWriterFor(out, juce::AudioFormatWriterOptions{}.withSampleRate(RATE).withNumChannels(2).withBitsPerSample(24));
		const int frames = juce::roundToInt(seconds * RATE);
		juce::AudioBuffer<float> all(2, frames);
		for (int i = 0; i < frames; ++i)
		{
			const double t = i / RATE, beat = std::fmod(t, 0.5), strong = 0.35 + 0.3 * std::sin(t * 0.7) + (static_cast<int>(t * 2.0) % 4 == 0 ? 0.25 : 0.0);
			const double one = strong * std::exp(-6.0 * beat) * std::sin(juce::MathConstants<double>::twoPi * 180.0 * t);
			all.setSample(0, i, static_cast<float>(0.8 * one));
			all.setSample(1, i, static_cast<float>(0.6 * one));
		}
		writer->writeFromAudioSampleBuffer(all, 0, frames);
		TakeStore::write(file, frames, notes);
		return file;
	}

	struct Edited : Studio
	{
		using Studio::Studio;
		TakeSession &take() { return app.processor->standalone()->editing; }
		TakePage *page() { return named<TakePage>(*window, "Take editor"); }
		TakeCanvas &canvas() { return *named<TakeCanvas>(*page(), "Take"); }
		TakeRow *rowOf(const juce::File &file)
		{
			for (int i = 0; i < rows(); ++i)
				if (auto *one = row(i); one != nullptr && one->file() == file)
					return one;
			return nullptr;
		}
		bool open(const juce::File &file)
		{
			choose("Master strip");
			waits([&] { return rowOf(file) != nullptr; });
			if (rowOf(file) == nullptr)
				return false;
			clickWindow(*rowOf(file), {120.0f, 12.0f}, 1);
			frames(*window);
			return page() != nullptr && waits([&] { return take().peaks() != nullptr && take().peaks()->isWhole(); });
		}
		bool key(const juce::KeyPress &press)
		{
			const bool did = page()->keyPressed(press);
			frames(*window);
			return did;
		}
		bool command(char letter) { return key(juce::KeyPress(letter, juce::ModifierKeys::commandModifier, 0)); }
		bool tool(const juce::String &name)
		{
			auto *found = findVisible<juce::Button>(*page(), [&](const auto &one) { return one.getName() == name || one.getTitle() == name; });
			if (found == nullptr || !found->isEnabled())
				return false;
			clickWindow(*found, found->getLocalBounds().getCentre().toFloat(), 1);
			frames(*window);
			return true;
		}
		bool offers(const juce::String &name)
		{
			auto *found = findVisible<juce::Button>(*page(), [&](const auto &one) { return one.getName() == name || one.getTitle() == name; });
			return found != nullptr && found->isEnabled();
		}
		float x(double seconds)
		{
			const auto &sight = take().sight();
			return static_cast<float>((seconds * RATE - static_cast<double>(sight.from)) / static_cast<double>(sight.span()) * canvas().getWidth());
		}
		void drag(juce::Point<float> from, juce::Point<float> to)
		{
			dragWindow(canvas(), from, window->getLocalPoint(&canvas(), to) - window->getLocalPoint(&canvas(), from));
			frames(*window);
		}
		void drag(double from, double to) { drag({x(from), 120.0f}, {x(to), 120.0f}); }
		void click(double at, int clicks = 1)
		{
			clickWindow(canvas(), {x(at), 120.0f}, clicks);
			frames(*window);
		}
		bool chosen(double from, double to)
		{
			const auto &now = take().sight().chosen;
			const double slack = 2.0 * static_cast<double>(take().sight().span()) / canvas().getWidth();
			return now && std::abs(static_cast<double>(now->first) - from * RATE) <= slack && std::abs(static_cast<double>(now->second) - to * RATE) <= slack;
		}
		double heard() { return take().seconds(take().heard()); }
	};
}
