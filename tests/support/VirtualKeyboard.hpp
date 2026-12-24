// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include <vector>
#include "PluginProcessor.h"

namespace grmtest
{
	// Hands on a MIDI keyboard: real messages, each at its own time, by the entrance the host and the controllers have. It hears
	// all that sounds meanwhile.
	class VirtualKeyboard
	{
	public:
		static constexpr double RATE = 48000.0;
		static constexpr int BLOCK = 256;

		explicit VirtualKeyboard(GrmMonolithAudioProcessor &player, int itsChannel = 1) : processor(player), channel(itsChannel), audio(juce::jmax(2, player.getTotalNumOutputChannels()), BLOCK)
		{
			processor.setNonRealtime(true); // a busy machine must not change what is heard
			processor.setRateAndBufferSizeDetails(RATE, BLOCK);
			processor.prepareToPlay(RATE, BLOCK);
		}

		void down(int key, float force = 0.7f) { send(juce::MidiMessage::noteOn(channel, key, force)); }
		void up(int key) { send(juce::MidiMessage::noteOff(channel, key)); }
		void pedal(bool pressed) { control(64, pressed ? 127 : 0); }
		void control(int number, int value) { send(juce::MidiMessage::controllerEvent(channel, number, value)); }
		void wheel(double travel) { send(juce::MidiMessage::pitchWheel(channel, juce::roundToInt(8192.0 + 8191.0 * travel))); } // -1 to 1
		void send(const juce::MidiMessage &message) { coming.addEvent(message, ahead); }

		// Time goes by; what the hands do next comes after it.
		void wait(double seconds)
		{
			for (int left = juce::roundToInt(seconds * RATE); left > 0;)
			{
				const int now = juce::jmin(left, BLOCK - ahead);
				ahead += now;
				left -= now;
				if (ahead == BLOCK)
					block();
			}
		}
		// A key for a while, then a silence.
		void tap(int key, float force = 0.7f, double held = 0.1, double after = 0.02)
		{
			down(key, force);
			wait(held);
			up(key);
			wait(after);
		}
		// The same at the pace of a clock: the solver answers as it does under the hands of the composer.
		void live(double seconds)
		{
			const auto begun = juce::Time::getMillisecondCounterHiRes();
			for (double played = 0.0; played < seconds; played += BLOCK / RATE)
			{
				block();
				while (juce::Time::getMillisecondCounterHiRes() - begun < 1000.0 * played)
					juce::Thread::sleep(1);
			}
		}
		// Until the solver has answered: it works on a thread of its own, and a busy machine makes it late.
		void settle(int milliseconds = 700)
		{
			constexpr double LATEST = 20000.0;
			const auto turn = processor.solverTurns() + 2; // the one under way may have read before
			const auto begun = juce::Time::getMillisecondCounterHiRes();
			for (double spent = 0.0; spent < milliseconds || (static_cast<std::int32_t>(processor.solverTurns() - turn) < 0 && spent < LATEST); spent = juce::Time::getMillisecondCounterHiRes() - begun)
			{
				block();
				juce::Thread::sleep(5);
			}
		}

		// What is heard from here on.
		void listen() { sound.clear(); }
		const std::vector<float> &heard() const { return sound; }
		double heardFor() const { return static_cast<double>(sound.size()) / RATE; }
		// How loud a pure tone of that pitch is in it, dB, over a fifth of a second.
		double tone(double hz, double at) const
		{
			constexpr double WINDOW = 0.2;
			const auto from = static_cast<std::size_t>(at * RATE), count = static_cast<std::size_t>(WINDOW * RATE);
			if (from + count > sound.size())
				return -200.0;
			double re = 0.0, im = 0.0, weight = 0.0;
			for (std::size_t i = 0; i < count; ++i)
			{
				const double w = 0.5 - 0.5 * std::cos(juce::MathConstants<double>::twoPi * static_cast<double>(i) / static_cast<double>(count)), turn = juce::MathConstants<double>::twoPi * hz * static_cast<double>(i) / RATE;
				re += w * sound[from + i] * std::cos(turn);
				im -= w * sound[from + i] * std::sin(turn);
				weight += w;
			}
			return 20.0 * std::log10(2.0 * std::hypot(re, im) / weight + 1e-10);
		}
		double level(double from, double to) const // dB, of all that is heard
		{
			double energy = 0.0;
			const auto first = static_cast<std::size_t>(from * RATE), last = juce::jmin(sound.size(), static_cast<std::size_t>(to * RATE));
			for (std::size_t i = first; i < last; ++i)
				energy += static_cast<double>(sound[i]) * sound[i];
			return last > first ? 10.0 * std::log10(energy / static_cast<double>(last - first) + 1e-20) : -200.0;
		}
		// The largest step from one sample to the next: a click.
		double jump(double from, double to) const
		{
			double most = 0.0;
			for (auto i = static_cast<std::size_t>(from * RATE) + 1; i < juce::jmin(sound.size(), static_cast<std::size_t>(to * RATE)); ++i)
				most = juce::jmax(most, static_cast<double>(std::abs(sound[i] - sound[i - 1])));
			return most;
		}

	private:
		void block()
		{
			processor.processBlock(audio, coming);
			coming.clear();
			ahead = 0;
			for (int i = 0; i < BLOCK; ++i)
				sound.push_back(audio.getSample(0, i) + audio.getSample(1, i));
		}

		GrmMonolithAudioProcessor &processor;
		const int channel;
		juce::AudioBuffer<float> audio;
		juce::MidiBuffer coming;
		int ahead = 0; // samples of the block that have gone by
		std::vector<float> sound;
	};
}
