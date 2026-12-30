// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <algorithm>

// One screen refresh for every animated control of the window (the editor's VBlankAttachment drives it).
class FrameClock
{
public:
	class Listener
	{
	public:
		virtual ~Listener() = default;
		virtual void frame(double elapsedSeconds) = 0;
	};

	void add(Listener *listener) { listeners.push_back(listener); }
	void remove(Listener *listener)
	{
		const auto found = std::find(listeners.begin(), listeners.end(), listener);
		if (found == listeners.end())
			return;
		// A listener may leave while the frame is being told.
		if (telling)
			*found = nullptr;
		else
			listeners.erase(found);
	}

	void tell(double elapsedSeconds)
	{
		telling = true;
		for (std::size_t i = 0; i < listeners.size(); ++i)
			if (listeners[i] != nullptr)
				listeners[i]->frame(elapsedSeconds);
		telling = false;
		listeners.erase(std::remove(listeners.begin(), listeners.end(), nullptr), listeners.end());
	}

private:
	std::vector<Listener *> listeners;
	bool telling = false;
};
