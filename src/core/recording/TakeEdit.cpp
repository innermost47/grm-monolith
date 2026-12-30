// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/TakeEdit.h"
#include <algorithm>
#include <utility>

namespace instrument
{
	TakeEdit::TakeEdit(std::int64_t frames) : recorded(frames), now{{{0, frames}}, {}, {}}, held(now) {}

	bool TakeEdit::holds(const State &state, std::int64_t frames)
	{
		std::int64_t whole = 0;
		for (const auto &clip : state.clips)
		{
			if (clip.from < 0 || clip.to > frames || clip.length() <= 0 || (!clip.pasted && clip.from != whole))
				return false;
			whole = clip.pasted ? whole : clip.to;
		}
		return whole == frames && state.fades.in >= 0 && state.fades.out >= 0;
	}

	void TakeEdit::restore(State state)
	{
		now = held = std::move(state);
		past.clear();
		future.clear();
	}

	std::int64_t TakeEdit::length() const
	{
		std::int64_t all = 0;
		for (const auto &clip : now.clips)
			all += clip.length();
		return all;
	}

	std::int64_t TakeEdit::heard() const
	{
		std::int64_t all = 0;
		for (const auto &clip : now.clips)
			all += clip.cut ? 0 : clip.length();
		return all;
	}

	void TakeEdit::join(Clips &clips)
	{
		Clips joined;
		for (const auto &clip : clips)
			if (clip.length() <= 0)
				continue;
			else if (!joined.empty() && joined.back().to == clip.from && joined.back().alike(clip))
				joined.back().to = clip.to;
			else
				joined.push_back(clip);
		clips = std::move(joined);
	}

	// The clips of a stretch, cut where it begins and where it ends; `change` gives what takes their place.
	TakeEdit::Clips TakeEdit::changed(Stretch where, const Change &change) const
	{
		Clips before, inside, after;
		std::int64_t start = 0;
		for (const auto &clip : now.clips)
		{
			const auto end = start + clip.length();
			const auto piece = [&](std::int64_t from, std::int64_t to, Clips &into)
			{
				if (to <= from)
					return;
				auto one = clip;
				one.from = clip.from + from - start;
				one.to = clip.from + to - start;
				into.push_back(one);
			};
			piece(start, std::min(end, where.from), before);
			piece(std::max(start, where.from), std::min(end, where.to), inside);
			piece(std::max(start, where.to), end, after);
			start = end;
		}
		auto made = change(std::move(before), std::move(inside), std::move(after));
		join(made);
		return made;
	}

	bool TakeEdit::keep(State next)
	{
		if (next == now)
			return false;
		past.push_back(std::exchange(now, std::move(next)));
		if (past.size() > MOST_STEPS)
			past.erase(past.begin());
		future.clear();
		return true;
	}

	namespace
	{
		TakeEdit::Clips together(TakeEdit::Clips first, const TakeEdit::Clips &second, const TakeEdit::Clips &third)
		{
			first.insert(first.end(), second.begin(), second.end());
			first.insert(first.end(), third.begin(), third.end());
			return first;
		}
	}

	bool TakeEdit::mark(Stretch where, const std::function<void(TakeClip &)> &change)
	{
		return keep({changed(where, [&](Clips before, Clips inside, Clips after)
							 {
								 for (auto &clip : inside)
									 change(clip);
								 return together(std::move(before), inside, after);
							 }),
					 now.fades, now.polish});
	}

	bool TakeEdit::cut(Stretch where) { return mark(where, [](TakeClip &clip) { clip.cut = true; }); }
	bool TakeEdit::silence(Stretch where) { return mark(where, [](TakeClip &clip) { clip.silent = true; }); }

	bool TakeEdit::keepOnly(Stretch where)
	{
		return keep({changed(where, [](Clips before, Clips inside, Clips after)
							 {
								 for (auto *side : {&before, &after})
									 for (auto &clip : *side)
										 clip.cut = true;
								 return together(std::move(before), inside, after);
							 }),
					 now.fades, now.polish});
	}

	void TakeEdit::copy(Stretch where)
	{
		Clips taken;
		changed(where, [&](Clips, Clips inside, Clips) { taken = std::move(inside); return Clips{}; });
		taken.erase(std::remove_if(taken.begin(), taken.end(), [](const TakeClip &clip) { return clip.cut; }), taken.end());
		if (taken.empty())
			return; // there is nothing to hear in it
		for (auto &clip : taken)
			clip.pasted = true;
		clipboard = std::move(taken);
	}

	std::int64_t TakeEdit::copied() const
	{
		std::int64_t all = 0;
		for (const auto &clip : clipboard)
			all += clip.length();
		return all;
	}

	bool TakeEdit::paste(Stretch where)
	{
		if (clipboard.empty())
			return false;
		return keep({changed(where, [this](Clips before, Clips inside, Clips after)
							 {
								 for (auto &clip : inside)
									 clip.cut = true;
								 before = together(std::move(before), clipboard, inside);
								 return together(std::move(before), after, {});
							 }),
					 now.fades, now.polish});
	}

	TakeEdit::Stretch TakeEdit::clipAt(std::int64_t at) const
	{
		std::int64_t start = 0;
		for (const auto &clip : now.clips)
		{
			if (at < start + clip.length())
				return {start, start + clip.length()};
			start += clip.length();
		}
		return {};
	}

	bool TakeEdit::bringBack(std::int64_t at)
	{
		return mark(clipAt(at), [](TakeClip &clip) { clip.cut = clip.silent = false; });
	}

	void TakeEdit::fade(TakeFades wanted) { now.fades = {std::max<std::int64_t>(0, wanted.in), std::max<std::int64_t>(0, wanted.out)}; }

	bool TakeEdit::release()
	{
		auto reached = std::exchange(now, held);
		return keep(std::move(reached));
	}

	bool TakeEdit::startOver() { return keep({{{0, recorded}}, {}, {}}); }

	bool TakeEdit::travel(std::vector<State> &from, std::vector<State> &to)
	{
		if (from.empty())
			return false;
		to.push_back(std::exchange(now, std::move(from.back())));
		from.pop_back();
		return true;
	}

	TakeFades TakeEdit::heardFades() const
	{
		const auto all = heard();
		return {std::min(now.fades.in, all), std::min(now.fades.out, all)};
	}

	TakeProgram TakeEdit::program(bool original) const
	{
		TakeProgram made;
		for (const auto &clip : now.clips)
		{
			if (!sounds(clip, original))
				continue;
			const bool silent = clip.silent && !original;
			if (!made.parts.empty() && made.parts.back().to == clip.from && made.parts.back().silent == silent)
				made.parts.back().to = clip.to;
			else
				made.parts.push_back({clip.from, clip.to, silent});
		}
		if (!original)
			made.fades = heardFades();
		return made;
	}

	std::int64_t TakeEdit::heardOf(std::int64_t at, bool original) const
	{
		std::int64_t start = 0, passed = 0;
		for (const auto &clip : now.clips)
		{
			if (sounds(clip, original))
				passed += std::clamp<std::int64_t>(at - start, 0, clip.length());
			start += clip.length();
		}
		return passed;
	}

	std::int64_t TakeEdit::shownOf(std::int64_t at, bool original) const
	{
		std::int64_t start = 0, passed = 0, last = 0;
		for (const auto &clip : now.clips)
		{
			if (sounds(clip, original))
			{
				if (at < passed + clip.length())
					return start + at - passed;
				passed += clip.length();
				last = start + clip.length();
			}
			start += clip.length();
		}
		return last;
	}
}
