// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/TakeStore.h"
#include "core/recording/TakeEdit.h"
#include "core/recording/TakeNames.h"

namespace instrument
{
	namespace
	{
		enum Flag { Cut = 1, Silent = 2, Pasted = 4 };
		std::int64_t whole(const juce::var &value) { return static_cast<juce::int64>(value); }
	}

	juce::File TakeStore::beside(const juce::File &take) { return take.getSiblingFile("Edits").getChildFile(take.getFileName() + ".json"); }

	TakeNotes TakeStore::read(const juce::File &take, std::int64_t frames)
	{
		TakeNotes notes;
		const auto file = beside(take);
		if (!file.existsAsFile())
			return notes;
		const auto said = juce::JSON::parse(file);
		if (whole(said["frames"]) != frames)
			return notes;
		if (const double bpm = said["bpm"], quarters = said["barQuarters"]; bpm > 0.0 && quarters > 0.0)
			notes.tempo = {bpm, quarters, whole(said["origin"]), static_cast<bool>(said["steady"])};
		const auto loudness = static_cast<int>(said["loudness"]);
		TakeShape shape;
		shape.polish = {juce::jlimit(0.0, 1.0, static_cast<double>(said["compress"])), static_cast<TakeLoudness>(loudness >= 0 && loudness < static_cast<int>(TakeLoudness::Count) ? loudness : 0)};
		shape.fades = {whole(said["fadeIn"]), whole(said["fadeOut"])};
		if (const auto *clips = said["clips"].getArray())
			for (const auto &one : *clips)
			{
				const int flags = one[2];
				shape.clips.push_back({whole(one[0]), whole(one[1]), (flags & Cut) != 0, (flags & Silent) != 0, (flags & Pasted) != 0});
			}
		if (TakeEdit::holds(shape, frames))
		{
			notes.shape = std::move(shape);
			if (said.hasProperty("before"))
				notes.levels = {true, said["before"], said["after"], said["peak"], said["gain"]};
		}
		return notes;
	}

	bool TakeStore::write(const juce::File &take, std::int64_t frames, const TakeNotes &notes)
	{
		const auto file = beside(take);
		if (!notes.tempo.known() && notes.shape.clips.empty())
			return !file.exists() || file.deleteFile();
		auto said = std::make_unique<juce::DynamicObject>();
		const auto put = [&](const char *name, std::int64_t value) { said->setProperty(name, static_cast<juce::int64>(value)); };
		put("frames", frames);
		if (notes.tempo.known())
		{
			said->setProperty("bpm", notes.tempo.bpm);
			said->setProperty("barQuarters", notes.tempo.barQuarters);
			put("origin", notes.tempo.origin);
			said->setProperty("steady", notes.tempo.steady);
		}
		if (!notes.shape.clips.empty())
		{
			put("fadeIn", notes.shape.fades.in);
			put("fadeOut", notes.shape.fades.out);
			juce::Array<juce::var> clips;
			for (const auto &clip : notes.shape.clips)
				clips.add(juce::Array<juce::var>{static_cast<juce::int64>(clip.from), static_cast<juce::int64>(clip.to), (clip.cut ? Cut : 0) | (clip.silent ? Silent : 0) | (clip.pasted ? Pasted : 0)});
			said->setProperty("clips", clips);
			said->setProperty("compress", notes.shape.polish.compress);
			said->setProperty("loudness", static_cast<int>(notes.shape.polish.loudness));
			if (const auto &levels = notes.levels; levels.known)
				for (const auto &[name, value] : {std::pair{"before", levels.before}, {"after", levels.after}, {"peak", levels.peak}, {"gain", levels.gain}})
					said->setProperty(name, value);
		}
		return file.getParentDirectory().createDirectory().wasOk() && file.replaceWithText(juce::JSON::toString(juce::var(said.release())));
	}

	void TakeStore::level(const juce::File &take, const TakeShape &shape, const TakeLevels &levels)
	{
		const auto file = beside(take);
		if (!file.existsAsFile())
			return;
		const auto frames = whole(juce::JSON::parse(file)["frames"]);
		auto notes = read(take, frames);
		if (notes.shape.clips.empty() || !(notes.shape == shape))
			return;
		notes.levels = levels;
		write(take, frames, notes);
	}

	juce::String TakeStore::rename(const juce::File &take, const juce::String &wanted, juce::File &renamed)
	{
		const auto notes = beside(take);
		const auto problem = TakeNames::rename(take, wanted, renamed);
		if (problem.isEmpty() && renamed.getFileName() != take.getFileName() && notes.existsAsFile())
			notes.moveFileTo(beside(renamed)); // one that stayed there was about a take that is gone
		return problem;
	}

	juce::String TakeStore::remove(const juce::File &take)
	{
		if (take.exists() && !take.moveToTrash())
			return "\"" + take.getFileNameWithoutExtension() + "\" could not be deleted.";
		if (const auto notes = beside(take); notes.existsAsFile())
			notes.moveToTrash();
		return {};
	}
}
