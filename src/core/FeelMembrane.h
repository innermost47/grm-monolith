// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include "models/FeelCurve.hpp"

namespace instrument
{
	// One shared rail coupled to the pinned curves of all the instruments.
	// Integration and peak detection run on the audio clock. Only the shape
	// crosses to the display. No control depends on the drawing frame rate.
	class FeelMembrane
	{
	public:
		void reset()
		{
			curves.fill({});
			for (auto &row : picture)
				for (auto &x : row)
					x.store(0.0f, std::memory_order_relaxed);
			moving = false;
			touch = played = phrase = weight = moment = 0.0;
		}

		void excite(double force, int key, bool lift)
		{
			// Project pitch continuously, including between neighbouring nodes.
			const double at = node(key);
			const int i = static_cast<int>(at);
			auto &push = curves[common].push;
			push[i] = std::max(push[i], force * (1.0 - (at - i)));
			push[i + 1] = std::max(push[i + 1], force * (at - i));
			touch = std::max(touch, force);
			if (!lift)
				played = std::max(played, force);
			moving = true;
		}

		void accent(int track, double force)
		{
			// Written energy can propagate but cannot retrigger the hand.
			auto &push = curves[track].push[end - 1];
			push = std::max(push, force);
			moving = true;
		}

		void step(double memory, double compliance, double recovery)
		{
			const double dt = 1.0 / (feel::WAVE_RATE * memory);
			if (weight > feel::REST_ENERGY)
			{
				const double retention = std::exp(-dt / feel::HABIT);
				moment *= retention;
				weight *= retention;
			}
			else
				moment = weight = 0.0;
			phrase = phrase > feel::REST_ENERGY ? phrase * std::exp(-dt / recovery) : 0.0;
			if (!moving)
				return;
			const double h = std::min(0.5, end * dt / compliance);
			const double loss = std::exp(-h / (end * recovery));
			const double impulse = sensitivity(touch);
			auto &rail = curves[common];
			if (touch > 0.0)
			{
				phrase = std::hypot(phrase, impulse);
				if (played > 0.0)
				{
					moment += played * played;
					weight += 1.0;
				}
				// A chord has one centre of pressure. Each register hears the
				// same chord with a different inertia, even on the first attack.
				double mass = 0.0, sum = 0.0;
				for (int i = 1; i < end; ++i)
				{
					mass += rail.push[i];
					sum += i * rail.push[i];
				}
				const double centre = sum / mass;
				for (int t = 0; t <= common; ++t)
				{
					auto &c = curves[t];
					const double distance = t == common ? 0.0 : std::abs(node(SEQ_DEFAULT_NOTES[t]) - centre) / end;
					c.inertia = compliance * recovery * (1.0 + distance + c.movement / (1.0 + c.movement)) / (1.0 + impulse);
					c.slope += impulse * std::exp(1.0);
				}
			}
			// Symmetric links. All forces read the old positions before any
			// position advances, so the order of the tracks cannot create a lead.
			for (int i = 1; i < end; ++i)
			{
				double reaction = 0.0;
				for (int t = 0; t < common; ++t)
				{
					auto &c = curves[t];
					const double link = compliance * (rail.position[i] - c.position[i]);
					reaction -= link;
					c.speed[i] = loss * (c.speed[i] + h * (bend(c, i) + link) + compliance * c.push[i]);
					c.push[i] = 0.0;
				}
				rail.speed[i] = loss * (rail.speed[i] + h * (bend(rail, i) + reaction) + rail.push[i]);
				rail.push[i] = 0.0;
			}
			double total = 0.0;
			for (int t = 0; t <= common; ++t)
			{
				auto &c = curves[t];
				double kinetic = 0.0, curvature = 0.0, potential = 0.0;
				for (int i = 1; i < end; ++i)
				{
					c.position[i] += h * c.speed[i];
					kinetic += square(c.speed[i]);
					potential += square(c.position[i]);
				}
				for (int i = 1; i < end; ++i)
					curvature += square(bend(c, i));
				c.curvature = std::sqrt(curvature);
				c.movement = std::sqrt(kinetic + potential);
				// The slow normal mode carries effort. A crest releases a reply.
				const double before = c.slope;
				const double step = std::min(0.5, dt / c.inertia);
				c.slope -= step * (c.pressure + 2.0 * c.slope);
				c.pressure += step * c.slope;
				if (before > 0.0 && c.slope <= 0.0)
					++c.crest;
				total += kinetic + potential + square(c.pressure) + square(c.slope);
			}
			touch = played = 0.0;
			moving = total > feel::REST_ENERGY;
			for (int t = 0; t <= common; ++t)
			{
				auto &c = curves[t];
				if (!moving)
				{
					const auto count = c.crest;
					c = {};
					c.crest = count;
				}
				for (int i = 1; i < end; ++i)
					picture[t][i].store(static_cast<float>(feel::EXCURSION * std::tanh(c.position[i])), std::memory_order_relaxed);
			}
		}

		double motion(int track, double fraction) const
		{
			if (!(fraction > 0.0 && fraction < 1.0))
				return 0.0;
			const double at = fraction * end;
			const auto i = std::min(end - 1, static_cast<int>(at));
			const auto &row = picture[track];
			const double a = row[i].load(std::memory_order_relaxed);
			return a + (at - i) * (row[i + 1].load(std::memory_order_relaxed) - a);
		}

		const FeelCurve &curve(int track) const { return curves[track]; }

		double intensity(int track, double sustained) const
		{
			const auto &c = curves[track];
			const double transient = std::max(sensitivity(touch), c.pressure);
			const double flow = sustained > 0.0 ? std::sqrt(sensitivity(sustained) * std::max(sensitivity(sustained), phrase)) : phrase;
			return std::tanh(std::hypot(flow, transient) * (1.0 + c.movement / (1.0 + c.movement)));
		}

	private:
		static constexpr int end = feel::SEGMENTS, common = SEQ_TRACKS;
		static double node(int key)
		{
			const double x = key < 0 ? 0.0 : (key - feel::MIDDLE) / static_cast<double>(OCTAVE_SEMITONES);
			const double middle = end * 0.5;
			return middle + (middle - 1.0) * std::tanh(x);
		}
		static double square(double v) { return v * v; }
		static double bend(const FeelCurve &c, int i) { return c.position[i - 1] + c.position[i + 1] - 2.0 * c.position[i]; }
		double sensitivity(double force) const
		{
			// One unit of prior mass keeps the very first touch meaningful.
			const double usual = std::sqrt((1.0 + moment) / (1.0 + weight));
			return force / std::sqrt(usual + force * force);
		}
		std::array<FeelCurve, common + 1> curves{};
		std::array<std::array<std::atomic<float>, end + 1>, common + 1> picture{};
		bool moving = false;
		double touch = 0.0, played = 0.0, phrase = 0.0, weight = 0.0, moment = 0.0;
	};
}
