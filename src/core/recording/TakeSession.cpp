// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/TakeSession.h"
#include <algorithm>
#include <cmath>
#include "core/recording/TakeLibrary.h"
#include "core/recording/TakeStore.h"

namespace instrument
{
	TakeSession::TakeSession(TakePlayer &its, TakeExporter &itsExporter, juce::PropertySet &kept) : player(its), exporter(itsExporter), settings(kept) { player.hearAlone(is(TakeAct::Alone)); }

	bool TakeSession::open(const juce::File &which)
	{
		if (which == take && isOpen())
			return true;
		auto reader = TakeLibrary::reader(which);
		if (reader == nullptr || reader->sampleRate <= 0.0 || reader->lengthInSamples <= 0)
			return false;
		close();
		take = which;
		there = true;
		framesPerSecond = reader->sampleRate;
		made = TakeEdit(reader->lengthInSamples);
		auto notes = TakeStore::read(take, made.frames());
		bars = notes.tempo;
		if (!notes.shape.clips.empty())
			made.restore(std::move(notes.shape));
		known.clear();
		if ((measured = notes.levels).known)
			known.push_back({made.state(), measured});
		inHand = false;
		measure();
		shape = std::make_unique<TakePeaks>(std::move(reader));
		seen = {};
		seen.to = made.length();
		wide = true;
		++changes;
		return true;
	}

	void TakeSession::close()
	{
		if (plays)
			player.stop();
		plays = false;
		take = juce::File();
		shape.reset();
		trouble = {};
		++changes;
	}

	std::int64_t TakeSession::playhead() const { return plays ? made.shownOf(player.place(), seen.original) : seen.playhead; }

	void TakeSession::tick(bool held)
	{
		if (!isOpen())
			return;
		if (plays && player.playing() != take) // it came to its end, or another one is listened to
		{
			plays = false;
			seen.playhead = juce::jmin(began, made.length());
			++changes;
		}
		if (const auto at = playhead(); plays && !held && is(TakeAct::Follow) && (at < seen.from || at >= seen.to))
			look(at, seen.span());
		if (++ticks % LOOK_FRAMES == 0)
			if (const bool now = take.existsAsFile(); std::exchange(there, now) != now)
				++changes;
	}

	void TakeSession::settle()
	{
		while (const auto found = measurer.answer())
		{
			if (isOpen() && found->take == take)
			{
				known.erase(std::remove_if(known.begin(), known.end(), [&](const auto &one) { return one.first == found->shape; }), known.end()); // without its picture
				if (known.size() == MOST_KNOWN)
					known.erase(known.begin());
				known.push_back({found->shape, found->levels});
				if (!(found->shape == made.state()))
					continue;
				const bool news = !std::exchange(measured, found->levels).known; // or only its picture
				if (plays)
					player.polish(finish());
				if (news && !inHand && !made.isWhole())
					save();
				++changes;
				continue;
			}
			TakeStore::level(found->take, found->shape, found->levels);
			if (player.playing() == found->take)
				player.polish(FinishSettings::of(found->shape.polish, found->levels));
		}
	}

	void TakeSession::measure()
	{
		const auto &now = made.state();
		const auto found = std::find_if(known.begin(), known.end(), [&](const auto &one) { return one.first == now; });
		if (found != known.end())
			measured = found->second;
		else
			measured.known = false; // the last ones do until then
		if (!measured.known || !(measured.drawn || made.polish().isNone()))
			measurer.ask(recipe(), now);
		if (plays)
			player.polish(finish());
	}

	TakeRecipe TakeSession::recipe() const { return {take, std::make_shared<const TakeProgram>(made.program(false)), made.polish(), measured}; }

	bool TakeSession::exportTo(const juce::File &target)
	{
		const bool can = isOpen() && exporter.start(recipe(), target);
		++changes;
		return can;
	}

	std::shared_ptr<const TakeProgram> TakeSession::program() const
	{
		auto said = made.program(seen.original);
		if (seen.loops)
		{
			const auto from = seen.chosen ? made.heardOf(seen.chosen->first, seen.original) : 0, to = seen.chosen ? made.heardOf(seen.chosen->second, seen.original) : said.length();
			if (static_cast<double>(to - from) >= SHORTEST_LOOP * framesPerSecond)
			{
				said.loopFrom = from;
				said.loopTo = to;
			}
		}
		return std::make_shared<const TakeProgram>(std::move(said));
	}

	void TakeSession::play(std::int64_t from)
	{
		auto said = program();
		if (said->loopTo > said->loopFrom && (from < said->loopFrom || from >= said->loopTo))
			from = said->loopFrom;
		plays = true;
		player.play(take, std::move(said), from, finish());
		++changes;
	}

	void TakeSession::pause()
	{
		seen.playhead = playhead();
		plays = false;
		player.stop();
		++changes;
	}

	void TakeSession::again(std::int64_t at)
	{
		if (plays)
			play(made.heardOf(at, seen.original));
	}

	bool TakeSession::changed(bool did)
	{
		if (!did)
			return false;
		measure();
		save();
		const auto length = made.length();
		if (seen.chosen && seen.chosen->first >= length)
			seen.chosen.reset();
		else if (seen.chosen)
			seen.chosen->second = juce::jmin(seen.chosen->second, length);
		seen.playhead = juce::jmin(seen.playhead, length);
		look(seen.from, wide ? length : seen.span());
		++changes;
		return true;
	}

	void TakeSession::say(const juce::String &problem)
	{
		trouble = problem;
		++changes;
	}

	void TakeSession::save()
	{
		trouble = TakeStore::write(take, made.frames(), {bars, made.isWhole() ? TakeShape{} : made.state(), measured}) ? juce::String() : juce::String("What is made of this take could not be saved beside it.");
		++written;
	}

	bool TakeSession::can(TakeAct act) const
	{
		if (!isOpen() || !there)
			return act == TakeAct::Play && plays;
		switch (act)
		{
		case TakeAct::Play: return plays || heard() > 0;
		case TakeAct::Undo: return made.canUndo();
		case TakeAct::Redo: return made.canRedo();
		case TakeAct::CutOut: case TakeAct::KeepOnly: case TakeAct::Silence: case TakeAct::Cut: case TakeAct::Copy: case TakeAct::None: return seen.chosen.has_value();
		case TakeAct::Paste: return made.copied() > 0;
		case TakeAct::StartOver: return !made.isWhole();
		case TakeAct::Bars: return bars.known() && bars.steady;
		case TakeAct::Closer: return seen.span() > shortest();
		case TakeAct::Farther: return seen.span() < made.length();
		default: return true;
		}
	}

	bool TakeSession::is(TakeAct act) const
	{
		switch (act)
		{
		case TakeAct::Play: return plays;
		case TakeAct::Loop: return seen.loops;
		case TakeAct::Original: return seen.original;
		case TakeAct::Alone: return kept(ALONE_KEY, false);
		case TakeAct::Follow: return kept(FOLLOW_KEY, true);
		case TakeAct::Bars: return bars.known() && bars.steady && kept(BARS_KEY, false);
		default: return false;
		}
	}

	juce::String TakeSession::whyNoBars() const
	{
		return !bars.known() ? "Nothing was playing when this take was recorded: it has no bars" : !bars.steady ? "The tempo or the bars changed while this take was recorded" : juce::String();
	}

	bool TakeSession::act(TakeAct act)
	{
		if (!can(act))
			return false;
		trouble = {}; // what was said was about another gesture
		const auto at = playhead();
		const Stretch where = seen.chosen ? Stretch{seen.chosen->first, seen.chosen->second} : Stretch{at, at};
		const auto turn = [this](const char *key, bool now) { settings.setValue(key, now); ++changes; };
		const auto edits = [&](auto &&change)
		{
			const bool was = std::exchange(seen.original, false); // what is changed is what is heard
			if (changed(change()) || was)
				again(at);
		};
		switch (act)
		{
		case TakeAct::Play:
			if (plays)
				pause();
			else
			{
				const auto from = made.heardOf(at, seen.original);
				play(from >= heard() ? 0 : from);
				began = made.shownOf(from >= heard() ? 0 : from, seen.original);
			}
			break;
		case TakeAct::Loop: seen.loops = !seen.loops; again(at); break;
		case TakeAct::Original: seen.original = !seen.original; again(at); break;
		case TakeAct::Alone: turn(ALONE_KEY, !is(act)); player.hearAlone(is(act)); break;
		case TakeAct::Follow: turn(FOLLOW_KEY, !is(act)); break;
		case TakeAct::Bars: turn(BARS_KEY, !is(act)); break;
		case TakeAct::Undo: edits([&] { return made.undo(); }); break;
		case TakeAct::Redo: edits([&] { return made.redo(); }); break;
		case TakeAct::CutOut: edits([&] { return made.cut(where); }); break;
		case TakeAct::KeepOnly: edits([&] { return made.keepOnly(where); }); break;
		case TakeAct::Silence: edits([&] { return made.silence(where); }); break;
		case TakeAct::StartOver: edits([&] { return made.startOver(); }); break;
		case TakeAct::Copy: made.copy(where); break;
		case TakeAct::Cut:
			made.copy(where);
			edits([&] { return made.cut(where); });
			break;
		case TakeAct::Paste:
			edits([&]
			{
				const bool did = made.paste(where);
				seen.chosen = {where.from, where.from + made.copied()};
				return did;
			});
			break;
		case TakeAct::All: choose({0, made.length()}); chosen(); break;
		case TakeAct::None: choose({}); chosen(); break;
		case TakeAct::Closer: case TakeAct::Farther:
			zoom(act == TakeAct::Closer ? ZOOM : 1.0 / ZOOM, seen.chosen ? (where.from + where.to) / 2 : at);
			break;
		case TakeAct::Fit:
		{
			const auto room = seen.chosen ? static_cast<std::int64_t>(ROOM * static_cast<double>(where.length())) : 0;
			look(seen.chosen ? where.from - room : 0, seen.chosen ? where.length() + 2 * room : made.length());
			break;
		}
		case TakeAct::Start: stand(0); look(0, seen.span()); break;
		case TakeAct::End: stand(made.length()); look(made.length(), seen.span()); break;
		}
		++changes;
		return true;
	}

	void TakeSession::choose(Stretch stretch)
	{
		const auto length = made.length();
		const auto from = juce::jlimit<std::int64_t>(0, length, stretch.from), to = juce::jlimit<std::int64_t>(0, length, stretch.to);
		seen.chosen.reset();
		if (to > from)
			seen.chosen = {from, to};
		if (!plays && to > from)
			seen.playhead = from;
		++changes;
	}

	void TakeSession::chosen()
	{
		if (seen.loops)
			again(playhead());
	}

	void TakeSession::stand(std::int64_t at)
	{
		began = seen.playhead = juce::jlimit<std::int64_t>(0, made.length(), at);
		again(seen.playhead);
		++changes;
	}

	void TakeSession::look(std::int64_t from, std::int64_t span)
	{
		const auto length = made.length();
		span = juce::jlimit(shortest(), length, span);
		seen.from = juce::jlimit<std::int64_t>(0, length - span, from);
		seen.to = seen.from + span;
		wide = span == length;
		++changes;
	}

	void TakeSession::zoom(double by, std::int64_t around)
	{
		around = juce::jlimit(seen.from, seen.to, around);
		const double part = static_cast<double>(around - seen.from) / static_cast<double>(juce::jmax<std::int64_t>(1, seen.span()));
		const auto span = juce::jlimit(shortest(), made.length(), static_cast<std::int64_t>(by * static_cast<double>(seen.span())));
		look(around - static_cast<std::int64_t>(part * static_cast<double>(span)), span);
	}

	void TakeSession::touch(std::int64_t at)
	{
		const auto place = made.clipAt(at);
		if (place.length() <= 0)
			return;
		const auto playing = playhead();
		if (changed(made.bringBack(at)))
		{
			seen.original = false;
			again(playing);
		}
		else
			choose(place);
		chosen();
	}

	void TakeSession::grab()
	{
		const auto at = playhead();
		if (std::exchange(seen.original, false)) // what is changed is what is heard
			again(at);
		made.grab();
		grabbed = made.fades();
		inHand = true;
	}

	void TakeSession::fade(TakeFades fades)
	{
		made.fade(fades);
		++changes;
	}

	void TakeSession::polish(const TakePolish &polish)
	{
		made.polish(polish);
		measure();
		++changes;
	}

	void TakeSession::release()
	{
		const auto at = playhead();
		inHand = false;
		if (changed(made.release()) && !(made.fades() == grabbed))
			again(at); // the last touch glides there by itself
	}

	void TakeSession::drop()
	{
		inHand = false;
		made.drop();
		measure();
		++changes;
	}

	void TakeSession::aim(TakeLoudness loudness)
	{
		grab();
		made.polish({made.polish().compress, loudness});
		release();
	}

	std::int64_t TakeSession::magnet(std::int64_t at, std::int64_t within) const
	{
		if (!is(TakeAct::Bars))
			return at;
		const double bar = bars.barFrames(framesPerSecond), origin = static_cast<double>(bars.origin);
		const auto line = std::llround(origin + std::round((static_cast<double>(at) - origin) / bar) * bar);
		return line >= 0 && line <= made.length() && std::abs(line - at) <= within ? line : at;
	}

	void TakeSession::listen(const juce::File &which)
	{
		if (which == take && isOpen())
			act(TakeAct::Play);
		else if (player.playing() == which)
			player.stop();
		else if (const auto reader = TakeLibrary::reader(which); reader != nullptr)
		{
			TakeEdit edit(reader->lengthInSamples);
			auto notes = TakeStore::read(which, edit.frames());
			if (!notes.shape.clips.empty())
				edit.restore(std::move(notes.shape));
			const TakeRecipe made{which, std::make_shared<const TakeProgram>(edit.program(false)), edit.polish(), notes.levels};
			player.play(which, made.program, 0, FinishSettings::of(made.polish, made.levels));
			if (!made.polish.isNone() && !made.levels.known)
				measurer.ask(made, edit.state());
		}
	}

	// A take that was just stopped may still be open.
	void TakeSession::letGo(const juce::File &which)
	{
		measurer.forget(which);
		if (const auto now = player.playing(); now == which || now == juce::File())
			player.release();
	}

	juce::String TakeSession::rename(const juce::File &which, const juce::String &name, juce::File &renamed)
	{
		renamed = which;
		if (exporter.holds(which))
			return "This take is being exported: its name can change right after.";
		trouble = {};
		// A file that is read cannot change its name everywhere.
		if (which == take && plays)
			pause();
		if (which == take && shape != nullptr && !shape->isWhole())
			shape.reset();
		letGo(which);
		const auto problem = TakeStore::rename(which, name, renamed);
		if (which == take)
		{
			take = renamed;
			if (shape == nullptr)
				if (auto reader = TakeLibrary::reader(take); reader != nullptr)
					shape = std::make_unique<TakePeaks>(std::move(reader));
			if (!measured.known)
				measure();
		}
		++changes;
		++written;
		return problem;
	}

	juce::String TakeSession::remove(const juce::File &which)
	{
		if (exporter.holds(which))
			return "This take is being exported: stop the export first.";
		if (which == take)
			close();
		letGo(which);
		const auto problem = TakeStore::remove(which);
		++written;
		return problem;
	}
}
