// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The window is filmed from the master, as the artist does it: a click on the camera, music, another click. The pictures go with the
// sound, whatever happens to the disk, to the sound card or to the application.
#include <mutex>
#include "core/recording/TakeWriter.h"
#include "core/video/VideoConstants.hpp"
#include "support/stage/Studio.hpp"
#include "widgets/recording/FilmButton.h"

using namespace grmtest;
using namespace grmtest::studio;

namespace
{
	using State = FilmRecorder::State;

	// What a film is given, in place of the system.
	struct Seen
	{
		std::mutex lock;
		std::vector<double> pictures;
		std::int64_t sound = 0;
		int loudest = 0, rate = 0, films = 0, finished = 0;
		bool refuses = false, breaks = false;
	} seen;

	class Camera final : public WindowFilm
	{
	public:
		bool picture(double at, double) override
		{
			const std::scoped_lock guard(seen.lock);
			seen.pictures.push_back(at);
			return !seen.breaks;
		}
		bool sound(const std::int16_t *frames, int count) override
		{
			const std::scoped_lock guard(seen.lock);
			for (int i = 0; i < 2 * count; ++i)
				seen.loudest = juce::jmax(seen.loudest, std::abs(static_cast<int>(frames[i])));
			seen.sound += count;
			return true;
		}
		bool finish() override
		{
			const std::scoped_lock guard(seen.lock);
			++seen.finished;
			return true;
		}
	};

	std::unique_ptr<WindowFilm> pretend(void *, const std::filesystem::path &, int rate, std::string &why)
	{
		const std::scoped_lock guard(seen.lock);
		why = "No camera here.";
		if (seen.refuses)
			return nullptr;
		seen.pictures.clear();
		seen.sound = 0;
		seen.rate = rate;
		++seen.films;
		return std::make_unique<Camera>();
	}

	struct Filmed : Studio
	{
		explicit Filmed(const juce::File &root, int height = 0, bool really = false) : Studio(root, height)
		{
			seen.refuses = seen.breaks = false;
			seen.films = seen.finished = seen.loudest = 0;
			FilmWriter::maker = really ? FilmWriter::Maker(&WindowFilm::open) : FilmWriter::Maker(&pretend);
			choose("Master strip");
		}
		FilmRecorder &film() { return app.processor->standalone()->film; }
		bool camera()
		{
			auto *found = named<FilmButton>(*window, "Film the window");
			if (found == nullptr || !found->isEnabled())
				return false;
			clickWindow(*found, found->getLocalBounds().getCentre().toFloat(), 1);
			frames(*window);
			return true;
		}
		// As long as it lasts: what is filmed is timed by the clock on the wall.
		void live(double seconds, bool sounds = true, double rate = RATE)
		{
			const double from = juce::Time::getMillisecondCounterHiRes();
			juce::AudioBuffer<float> buffer(app.processor->getTotalNumOutputChannels(), BLOCK);
			for (int b = 0; b * BLOCK < seconds * rate; ++b)
			{
				if (sounds)
				{
					juce::MidiBuffer midi;
					if (b % 50 == 0)
						midi.addEvent(juce::MidiMessage::noteOn(1, 62, 0.8f), 0);
					buffer.clear();
					app.processor->processBlock(buffer, midi);
				}
				if (b % 4 == 0)
				{
					frames(*window, 1);
					if (auto *peer = window->getPeer())
						peer->performAnyPendingRepaintsNow();
				}
				juce::Thread::sleep(juce::jmax(0, static_cast<int>(from + 1000.0 * (b + 1) * BLOCK / rate - juce::Time::getMillisecondCounterHiRes())));
			}
		}
		bool ends() { return waits([&] { return film().state() == State::Idle; }); }
		bool begins() { return waits([&] { return film().seconds() > 0.0; }); }
	};

	// What was shown, and when: one picture every thirtieth of a second, none before the one before it.
	bool even(double seconds, double most)
	{
		const std::scoped_lock guard(seen.lock);
		bool ok = !seen.pictures.empty() && seen.pictures.front() == 0.0;
		for (std::size_t i = 1; i < seen.pictures.size(); ++i)
			ok &= seen.pictures[i] - seen.pictures[i - 1] > 0.5 / video::PICTURES && seen.pictures[i] - seen.pictures[i - 1] < most;
		std::printf("       %d pictures, the last one at %.2f s, %.2f s of sound\n", static_cast<int>(seen.pictures.size()), seen.pictures.empty() ? -1.0 : seen.pictures.back(), seconds);
		return ok && std::abs(seen.pictures.back() - seconds) < 2.0 / video::PICTURES;
	}

	void films(const juce::File &root)
	{
		Filmed s(root);
		check(s.waits([&] { return s.said().contains("The camera films this window"); }), "before the first take, the panel tells what the camera does");
		shot(*s.window, "film-ready");
		check(s.camera() && s.film().state() == State::Filming && s.begins(), "a click on the camera: it films");
		s.live(1.5);
		check(s.said().contains("Filming this window") && s.mark(*s.strip("Master strip"))->shows(), "it says so, and its time goes by under Master");
		shot(*s.window, "film-running");
		check(s.turn() && s.recorder().isRecording(), "a take is recorded meanwhile");
		s.live(0.4);
		s.choose("m2_strip");
		s.live(0.3);
		check(s.film().state() == State::Filming && s.recorder().isRecording(), "another strip: both go on");
		s.choose("Master strip");
		check(s.turn() && !s.recorder().isRecording() && s.film().state() == State::Filming, "the take ends, the film goes on");
		const auto file = s.film().file();
		check(s.camera() && s.ends(), "a second click: it ends");
		const double seconds = static_cast<double>(seen.sound) / seen.rate;
		check(seconds > 2.2 && seen.loudest > 30 && even(seconds, 0.2), "the pictures follow the sound, from its first moment to its last");
		check(seen.finished == 1 && s.film().last() == file && file.isAChildOf(s.folder) && file.hasFileExtension("mp4"), "the film is with the takes");
		frames(*s.window);
		check(s.said().contains("Filmed: ") && named<IconButton>(*s.window, "Show the film in its folder") != nullptr, "the panel says where, and shows it");
		shot(*s.window, "film-made");
		check(s.waits([&] { return s.rows() == 1; }), "the list holds the take, not the film");
	}

	void goesOn(const juce::File &root)
	{
		Filmed s(root, 130);
		check(s.camera() && s.begins(), "with the mixer folded, the camera is there too");
		s.live(0.6);
		shot(*s.window, "film-low");
		const double before = s.film().seconds();
		s.live(0.6, false);
		s.live(0.6);
		s.camera();
		check(s.ends() && std::abs(static_cast<double>(seen.sound) / seen.rate - before - 0.6) < 0.05 && even(static_cast<double>(seen.sound) / seen.rate, 0.2), "the sound card stops for a while: the film waits for it, and both go on together");

		s.camera();
		s.begins();
		s.live(0.4);
		const auto first = s.film().file();
		s.app.processor->prepareToPlay(96000.0, BLOCK);
		check(s.waits([&] { return s.film().state() == State::Filming && s.film().file() != first; }) && s.begins(), "another rate: that film ends, the next one goes on");
		s.live(0.5, true, 96000.0);
		s.camera();
		check(s.ends() && seen.films == 3 && seen.finished == 3 && seen.rate == 48000 && even(static_cast<double>(seen.sound) / seen.rate, 0.2), "at a rate that a film can hold");
	}

	void stops(const juce::File &root)
	{
		Filmed s(root);
		seen.refuses = true;
		check(s.camera() && s.ends() && s.said().contains("No camera here"), "when the system refuses, the panel says why");
		check(s.folder.findChildFiles(juce::File::findFiles, true).isEmpty(), "and no empty file is left");
		seen.refuses = false;
		TakeWriter::keptFree.store(std::numeric_limits<std::int64_t>::max());
		check(s.camera() && s.film().state() == State::Idle && s.said().contains("full"), "a full disk: nothing starts, and it says why");
		TakeWriter::keptFree.store(recording::KEPT_FREE);
		s.camera();
		s.begins();
		s.live(0.3);
		TakeWriter::keptFree.store(std::numeric_limits<std::int64_t>::max());
		s.live(1.2);
		check(s.ends() && s.said().contains("saved") && s.film().last().existsAsFile(), "it fills up meanwhile: the film stops there and is saved");
		TakeWriter::keptFree.store(recording::KEPT_FREE);
		seen.breaks = true;
		s.camera();
		s.begins();
		s.live(0.2);
		check(s.ends() && s.said().contains("stopped by itself"), "the system gives up: it is said");
		seen.breaks = false;
		s.camera();
		s.camera();
		check(s.ends() && seen.finished == seen.films, "two clicks at once: a film that is hardly begun ends well");
		s.camera();
		s.begins();
		s.live(0.3);
		const int before = seen.finished;
		s.window.reset();
		s.app.processor.reset();
		check(seen.finished == before + 1, "the application closes while it films: the film is whole");
	}

	// By the system itself, as far as this computer can.
	void really(const juce::File &root)
	{
		Filmed s(root, 0, true);
		if (!FilmRecorder::possible())
			return void(std::printf("[SKIP] this computer films no window\n"));
		if (juce::SystemStats::getEnvironmentVariable("GRM_ON_SCREEN", {}).isNotEmpty()) // what nobody can see is not drawn again by the system
			s.window->setTopLeftPosition(60, 60);
		s.camera();
		if (!s.waits([&] { return s.film().seconds() > 0.0 || s.film().state() == State::Idle; }) || s.film().state() == State::Idle)
			return void(std::printf("[SKIP] no window is filmed here: %s\n", s.film().problem().toRawUTF8()));
		s.live(2.0);
		s.camera();
		check(s.ends() && s.film().problem().isEmpty() && s.film().last().getSize() > 20000, "the system films the window");
		if (shots.isNotEmpty())
			s.film().last().copyFileTo(juce::File::getCurrentWorkingDirectory().getChildFile(shots + "/film.mp4"));
	}
}

int main(int argc, char *argv[]) { return studio::play(argc, argv, {films, goesOn, stops, really}); }
