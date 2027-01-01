// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/video/FilmWriter.h"
#include <cmath>
#include "core/recording/RecordingConstants.hpp"
#include "core/recording/TakeWriter.h"
#include "core/video/VideoConstants.hpp"

namespace instrument
{
	FilmWriter::FilmWriter(MasterFeed &from, FilmClock &time, void *seen, const juce::File &file, double sampleRate, std::function<void()> whenChanged)
		: juce::Thread("Film writer"), feed(from), clock(time), window(seen), target(file), rate(sampleRate), changed(std::move(whenChanged)), block(recording::CHANNELS, recording::BLOCK)
	{
		if (const int taken = WindowFilm::soundRate(rate); taken != rate)
			other = std::make_unique<TakeResampler>(rate, taken);
		turned.setSize(recording::CHANNELS, recording::BLOCK);
		startThread(juce::Thread::Priority::normal);
	}

	FilmWriter::~FilmWriter()
	{
		end();
		stopThread(-1); // a film is never cut short to gain time
	}

	void FilmWriter::end()
	{
		signalThreadShouldExit();
		notify();
	}

	void FilmWriter::run()
	{
		std::string why;
		made = maker(window, std::filesystem::path(target.getFullPathName().toWideCharPointer()), WindowFilm::soundRate(rate), why);
		if (made != nullptr)
			film();
		else
		{
			words = juce::String::fromUTF8(why.c_str());
			reason.store(FilmEnd::NotBegun);
			target.deleteFile(); // nothing is in it
		}
		made.reset();
		done.store(true);
		changed();
	}

	void FilmWriter::film()
	{
		clock.begin(rate);
		feed.open(rate);
		changed();
		while (!threadShouldExit() && why() == FilmEnd::None)
		{
			while (hear())
				;
			show(clock.now());
			watchDisk();
			wait(video::EVERY_MS);
		}
		feed.close();
		if (other != nullptr)
			other->finish();
		while (hear())
			;
		show(seconds());
		if (!made->finish())
			give(FilmEnd::Broken);
	}

	bool FilmWriter::hear()
	{
		const int some = feed.pull(block);
		int ready = some;
		if (some > 0)
			heard.fetch_add(some);
		if (other != nullptr)
		{
			if (some > 0)
				other->feed(block, some);
			ready = other->make(turned, 0, turned.getNumSamples());
		}
		if (ready == 0)
			return some > 0;
		const auto &from = other != nullptr ? turned : block;
		pcm.resize(static_cast<std::size_t>(ready * recording::CHANNELS));
		for (int c = 0; c < recording::CHANNELS; ++c)
			for (int i = 0; i < ready; ++i)
				pcm[static_cast<std::size_t>(i * recording::CHANNELS + c)] = static_cast<std::int16_t>(std::lround(32767.0f * juce::jlimit(-1.0f, 1.0f, from.getSample(c, i))));
		if (!made->sound(pcm.data(), ready))
			give(FilmEnd::Broken);
		return true;
	}

	void FilmWriter::show(double until)
	{
		constexpr double EACH = 1.0 / video::PICTURES;
		if (until - shown * EACH > video::LATE)
			shown = static_cast<std::int64_t>(until / EACH);
		for (; shown * EACH <= until && why() == FilmEnd::None; ++shown)
			if (!made->picture(shown * EACH, EACH))
				give(FilmEnd::Broken);
	}

	void FilmWriter::watchDisk()
	{
		if (heard.load() - looked < recording::SAVED_EVERY * rate)
			return;
		looked = heard.load();
		if (!target.existsAsFile())
			give(FilmEnd::DiskGone);
		else if (target.getBytesFreeOnVolume() < TakeWriter::keptFree.load())
			give(FilmEnd::DiskFull);
	}

	void FilmWriter::give(FilmEnd what)
	{
		if (why() == FilmEnd::None)
			reason.store(what);
	}
}
