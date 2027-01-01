// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/video/FilmRecorder.h"

namespace instrument
{
	FilmRecorder::~FilmRecorder()
	{
		writer.reset();
		cancelPendingUpdate();
	}

	bool FilmRecorder::possible()
	{
		static const bool can = WindowFilm::possible();
		return can;
	}

	void FilmRecorder::prepare(double sampleRate)
	{
		rate = sampleRate;
		if (state() != State::Filming || running == rate)
			return;
		stop();
		again = true;
	}

	bool FilmRecorder::start(const juce::String &project, void *window)
	{
		if (state() != State::Idle)
			return state() == State::Filming;
		trouble = {};
		made = juce::File();
		++version;
		const auto file = takes.fresh(project, ".mp4", trouble);
		if (file == juce::File())
			return false;
		played = project;
		seen = window;
		running = rate;
		writer = std::make_unique<FilmWriter>(feed, clock, window, file, rate, [this] { triggerAsyncUpdate(); });
		return true;
	}

	void FilmRecorder::stop()
	{
		again = false;
		if (state() != State::Filming)
			return;
		writer->end();
		ending = true;
		++version;
	}

	void FilmRecorder::pass(const float *left, const float *right, int frames)
	{
		if (!feed.isOpen())
			return;
		const auto before = feed.lost();
		feed.push(left, right, frames);
		if (feed.lost() == before)
			clock.pass(frames);
	}

	void FilmRecorder::handleAsyncUpdate()
	{
		++version;
		if (writer != nullptr && writer->isDone())
			close();
	}

	void FilmRecorder::close()
	{
		const auto why = writer->why();
		const double missing = static_cast<double>(feed.lost()) / running;
		if (why != FilmEnd::NotBegun)
			made = writer->file();
		switch (why)
		{
		case FilmEnd::NotBegun: trouble = writer->said(); break;
		case FilmEnd::DiskFull: trouble = "The disk is full: the film stopped there. What was filmed before is saved."; break;
		case FilmEnd::DiskGone: trouble = "The disk of the recordings is gone: the film stopped there."; break;
		case FilmEnd::Broken: trouble = "The film stopped by itself. What was filmed before is saved."; break;
		case FilmEnd::None:
			if (missing > 0.0)
				trouble = "The computer was too slow: " + juce::String(missing, 1) + " s of this film are missing.";
		}
		writer.reset();
		ending = false;
		if (std::exchange(again, false) && why == FilmEnd::None)
		{
			const auto said = trouble;
			start(played, seen);
			trouble = trouble.isEmpty() ? said : trouble;
		}
	}
}
