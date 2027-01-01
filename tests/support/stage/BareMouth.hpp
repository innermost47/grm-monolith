// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>
#include "core/player/speech/OrganNetwork.h"
#include "core/player/speech/SpokenSounds.h"
#include "core/player/speech/Speaker.h"

namespace grmtest
{
	using namespace instrument;

	// A mouth alone, without an engine around it: what it is told, and what it lets out.
	class BareMouth
	{
	public:
		static constexpr double RATE = 48000.0, EACH = 0.01; // Hz; s, of a level
		static constexpr int ORDER = 32;					 // samples between two orders
		explicit BareMouth(int who) : network(std::make_unique<OrganNetwork>()), speaker(std::make_unique<Speaker>(7u))
		{
			speaker->start(who, RATE, *network);
			hold.hz = who == 0 ? 110.0 : 220.0;
			hold.gap = 1.0;
		}
		Diction &says() { return speaker->says(); }
		Speaker &person() { return *speaker; }
		double now() const { return static_cast<double>(heard.size()) / RATE; }
		// `push`: Pa, of the breath, that comes in 50 ms.
		void speak(double seconds, double push)
		{
			for (int i = static_cast<int>(seconds * RATE); i > 0; --i)
			{
				if (heard.size() % ORDER == 0)
				{
					speaker->speaks(manner);
					speaker->madeOf(flesh);
					speaker->says().hold(gesture);
					speaker->sing(hold, 1.0);
				}
				heard.push_back(speaker->next(1.0, push * std::min(1.0, now() / 0.05), false));
			}
		}
		double level(double from, double to) const // dB
		{
			double sum = 1e-20;
			const auto a = static_cast<std::size_t>(from * RATE), b = std::min(heard.size(), static_cast<std::size_t>(to * RATE));
			for (std::size_t i = a; i < b; ++i)
				sum += heard[i] * heard[i] / static_cast<double>(b - a);
			return 10.0 * std::log10(sum);
		}
		double crest() const
		{
			double most = 0.0;
			for (double x : heard)
				most = std::max(most, std::isfinite(x) ? std::abs(x) : 1e9);
			return most;
		}
		double step(double from, double to) const // the largest between two samples
		{
			double most = 0.0;
			for (auto i = static_cast<std::size_t>(from * RATE) + 1; i < std::min(heard.size(), static_cast<std::size_t>(to * RATE)); ++i)
				most = std::max(most, std::abs(heard[i] - heard[i - 1]));
			return most;
		}
		// The first moment from `from` on, where it is as loud as that.
		double since(double from, double loud) const
		{
			double at = from;
			while (at < now() - EACH && level(at, at + EACH) < loud)
				at += EACH;
			return at;
		}
		SpeechManner manner;
		VoiceFlesh flesh;
		MouthGesture gesture;
		ThroatHold hold;

	private:
		std::unique_ptr<OrganNetwork> network;
		std::unique_ptr<Speaker> speaker;
		std::vector<double> heard;
	};
}
