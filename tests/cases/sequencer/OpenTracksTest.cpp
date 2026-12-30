// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/sequencer/OpenTracksTest.h"
#include <cstdio>
#include "core/sequencer/tracks/OpenTracks.h"
#include "core/projects/ViewMemory.h"

namespace grmtest
{
	using namespace instrument;

	bool OpenTracksTest::run()
	{
		bool ok = true;
		const auto check = [&ok](bool passed, const char *what)
		{
			std::printf("    [%s] %s\n", passed ? "ok" : "FAIL", what);
			ok &= passed;
		};
		ViewState view;
		OpenTracks tracks(view.openTracks, view.module, 4);
		const auto choose = [&](int module) // elsewhere
		{
			view.module.store(module);
			tracks.follow();
		};

		check(tracks.open() == 0b0001 && tracks.count() == 1, "the first one, to begin with");
		choose(2);
		check(tracks.open() == 0b0100, "one alone follows the module that is chosen");
		tracks.hold();
		view.module.store(1);
		check(tracks.open() == 0b0100, "chosen from the sequencer, nothing moves");
		choose(3);
		check(tracks.open() == 0b1000, "and one alone follows again");
		tracks.set(0, true);
		choose(1);
		check(tracks.open() == 0b1001 && tracks.isOpen(0) && !tracks.isOpen(1), "two that are open stay");
		tracks.set(3, false);
		tracks.set(0, false);
		choose(2);
		check(tracks.open() == 0 && tracks.count() == 0, "with none, none opens by itself");
		tracks.setAll(true);
		choose(0);
		check(tracks.open() == 0b1111 && tracks.count() == 4, "all of them, all of them stay");
		tracks.set(1, false);

		ViewState again;
		ViewMemory::fromXml(*ViewMemory::toXml(view), again);
		check(OpenTracks(again.openTracks, again.module, 4).open() == 0b1101, "a session keeps them");
		tracks.setAll(false);
		ViewMemory::fromXml(*ViewMemory::toXml(view), again);
		check(OpenTracks(again.openTracks, again.module, 4).count() == 0, "all folded too");
		auto older = ViewMemory::toXml(ViewState{});
		older->removeAttribute("openTracks");
		older->setAttribute("module", 2);
		ViewState old;
		ViewMemory::fromXml(*older, old);
		check(OpenTracks(old.openTracks, old.module, 4).open() == 0b0100, "one from before opens the track of its module");
		return ok;
	}
}
