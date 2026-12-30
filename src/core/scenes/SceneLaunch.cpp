// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/scenes/SceneLaunch.h"

namespace instrument
{
	void SceneLaunch::pick(SequencerData &data, int scene)
	{
		if (!data.liveMode.load())
			return data.selectScene(scene);
		if (!data.isPlaying.load() && !data.hostPlaying.load())
		{
			data.livePendingScene.store(-1);
			data.requestedSound.store(scene);
			return data.selectScene(scene);
		}
		const int next = data.livePendingScene.load() == scene ? -1 : scene;
		data.requestedSound.store(next >= 0 ? next : data.soundScene.load());
		data.livePendingScene.store(next);
	}
}
