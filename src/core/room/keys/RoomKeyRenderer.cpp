// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/keys/RoomKeyRenderer.h"
#include <algorithm>
#include <cmath>
#include "core/room/EarlyReflectionDesign.h"
#include "core/room/keys/RoomKeyDesign.h"

namespace instrument
{
	void RoomKeyRenderer::prepare(double sampleRate)
	{
		queue.resize(static_cast<size_t>(EarlyReflectionDesign::capacity(sampleRate) + ROOM_LINE_MARGIN));
		sources.resize((RENDER_VOICES) * NUM_MODULES);
		activeMap = std::make_unique<RoomKeyMap>();
		fadeSamples = std::max(1, static_cast<int>(sampleRate * ROOM_KEY_FADE_SECONDS));
		reset();
	}

	void RoomKeyRenderer::reset()
	{
		std::fill(queue.begin(), queue.end(), RoomArrivals{});
		std::fill(sources.begin(), sources.end(), RoomKeySource{});
		cursor = pending = 0;
		started = false;
		mix = enabled ? 1.0 : 0.0;
	}

	void RoomKeyRenderer::configure(const RoomKeyMap &map, bool heard)
	{
		enabled = map.enabled && heard;
		moving = heard ? map.moving : 0;
		std::fill_n(shift, NUM_MODULES, 0.0);
		if (!started)
			mix = enabled ? 1.0 : 0.0;
		// Keep the last active paths for new attacks during the fade back to manual distance.
		if ((enabled || moving) && activeMap)
		{
			*activeMap = map;
			for (auto &source : sources)
				source.refresh = true;
		}
	}

	// The solver has already traced the images along this radius. Reuse those paths for the
	// moving source and shift any per-key distances by the same ratio on the logarithmic grid.
	void RoomKeyRenderer::move(int module, double metres, double length, ImageTap (&images)[ROOM_IMAGE_SOURCES])
	{
		if (!(moving & (1u << module)) || !activeMap)
			return;
		const auto &map = *activeMap;
		const auto &paths = map.paths[module];
		const double first = paths[0].length, last = paths[ROOM_KEY_INTERVALS].length;
		if (last <= first || first <= 0.0)
			return;
		const double span = std::log(last / first);
		RoomKeyPath path;
		RoomKeyDesign::interpolate(map, module, std::log(length / first) / span, path);
		std::copy_n(path.images, ROOM_IMAGE_SOURCES, images);
		if (!enabled || map.reference[module] <= 0.0)
			return;
		const double next = std::log(metres / map.reference[module]) / span;
		if (shift[module] == next)
			return;
		shift[module] = next;
		for (int voice = 0; voice < RENDER_VOICES; ++voice)
			sources[static_cast<size_t>(voice * NUM_MODULES + module)].refresh = true;
	}

	void RoomKeyRenderer::attack(int voice, int module)
	{
		if (!sources.empty())
			sources[static_cast<size_t>(voice * NUM_MODULES + module)] = {};
	}

	double RoomKeyRenderer::beginSample()
	{
		started = true;
		const double target = enabled ? 1.0 : 0.0;
		if (mix != target)
			mix = std::clamp(mix + (enabled ? 1.0 : -1.0) / fadeSamples, 0.0, 1.0);
		return mix;
	}

	// Fractional forward delay, dual to DelayBuffer::read. The direct sound and late feed arrive together.
	void RoomKeyRenderer::schedule(double delay, double left, double right, double feed, int reflection, int module)
	{
		const int size = static_cast<int>(queue.size());
		delay = std::clamp(delay, 1.0, static_cast<double>(size - 2));
		const int whole = static_cast<int>(delay);
		const double fraction = delay - whole;
		int first = cursor + whole;
		if (first >= size)
			first -= size;
		auto &a = queue[static_cast<size_t>(first)];
		auto &b = queue[static_cast<size_t>(first + 1 == size ? 0 : first + 1)];
		const auto add = [fraction](double &x, double &y, double value)
		{
			x += (1.0 - fraction) * value;
			y += fraction * value;
		};
		if (module >= 0)
		{
			add(a.keyLeft[module], b.keyLeft[module], left);
			add(a.keyRight[module], b.keyRight[module], right);
			add(a.directLeft, b.directLeft, left);
			add(a.directRight, b.directRight, right);
			add(a.feed, b.feed, feed);
		}
		else
		{
			add(a.left[reflection], b.left[reflection], left);
			add(a.right[reflection], b.right[reflection], right);
		}
	}

	void RoomKeyRenderer::emit(int voice, int module, double note, double mono, double left, double right)
	{
		const auto &map = *activeMap;
		pending = static_cast<int>(queue.size());
		auto &source = sources[static_cast<size_t>(voice * NUM_MODULES + module)];
		if (source.refresh || source.note != note)
		{
			const double position = RoomKeyDesign::position(module, note, map.depth, map.shapes[module]);
			RoomKeyDesign::interpolate(map, module, position + shift[module], source.target);
			source.remaining = source.note < 0.0 ? 1 : fadeSamples;
			source.refresh = false;
			source.note = note;
		}
		auto &path = source.current;
		if (source.remaining > 0)
		{
			if (source.remaining == 1)
				path = source.target;
			else
				RoomKeyDesign::blend(path, source.target, 1.0 / source.remaining, path);
			--source.remaining;
		}
		schedule(path.length, path.gain * source.left.process(left, path.pole),
				 path.gain * source.right.process(right, path.pole), mono, REFLECTION_CLASS_COUNT, module);
		for (int i = 0; i < ROOM_IMAGE_SOURCES; ++i)
		{
			const auto &tap = path.images[i];
			const double signal = source.air[i].process(mono, tap.airPole);
			schedule(tap.length, tap.gainLeft * signal, tap.gainRight * signal, 0.0, tap.reflection);
		}
	}

	RoomArrivals RoomKeyRenderer::take()
	{
		if (pending == 0)
			return {};
		--pending;
		auto &slot = queue[static_cast<size_t>(cursor)];
		const auto result = slot;
		slot = {};
		if (++cursor == static_cast<int>(queue.size()))
			cursor = 0;
		return result;
	}
}
