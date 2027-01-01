// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/ModulePages.h"
#include "core/strings/StringSetConstants.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "widgets/knobs/KnobSheet.h"
#include "widgets/pages/BodyPage.h"
#include "widgets/pages/ChikariPage.h"
#include "widgets/pages/DronesPage.h"
#include "widgets/pages/DrumPage.h"
#include "widgets/pages/KeysPage.h"
#include "widgets/pages/MouthPage.h"
#include "widgets/pages/SourcePage.h"
#include "widgets/pages/StringsPage.h"
#include "widgets/pages/TarabPage.h"
#include "widgets/pages/ThroatPage.h"
#include "widgets/pages/WordsPage.h"

using instrument::FocusTopic;

std::vector<FocusTopic> ModulePages::of(const ModuleControlWatcher &watcher)
{
	std::vector<FocusTopic> topics{FocusTopic::Sound};
	if (watcher.bodyOff())
		return topics;
	if (SourcePage::has(watcher))
		topics.push_back(FocusTopic::Source);
	if (watcher.hasStringOptions())
	{
		topics.push_back(FocusTopic::Strings);
		topics.push_back(FocusTopic::Body);
		topics.push_back(FocusTopic::Tarab);
		if (instrument::courses::hasChikari(static_cast<instrument::StringSet>(watcher.stringSet())))
			topics.push_back(FocusTopic::Chikari);
	}
	if (watcher.body() == instrument::GEOM_MEMBRANE)
		topics.push_back(FocusTopic::Drum);
	if (watcher.saysWords())
	{
		topics.push_back(FocusTopic::Throat);
		topics.push_back(FocusTopic::Words);
		topics.push_back(FocusTopic::Mouth);
	}
	topics.push_back(FocusTopic::Keys);
	if (!watcher.isTanpura()) // it has its own turn
		topics.push_back(FocusTopic::Drones);
	return topics;
}

juce::String ModulePages::nameOf(FocusTopic topic, const ModuleControlWatcher &watcher)
{
	switch (topic)
	{
	case FocusTopic::Source: return SourcePage::nameOf(watcher.exciter());
	case FocusTopic::Strings: return "Strings";
	case FocusTopic::Body: return "Body";
	case FocusTopic::Tarab: return "Tarab";
	case FocusTopic::Chikari: return "Chikari";
	case FocusTopic::Drum: return "Drum";
	case FocusTopic::Keys: return "Keys";
	case FocusTopic::Drones: return "Drones";
	case FocusTopic::Mouth: return "Mouth";
	case FocusTopic::Words: return "Words";
	case FocusTopic::Throat: return "Throat";
	default: return "Sound";
	}
}

std::unique_ptr<ModulePage> ModulePages::make(FocusTopic topic, UiContext &context, ModuleControlWatcher &watcher, int module)
{
	switch (topic)
	{
	case FocusTopic::Source: return std::make_unique<SourcePage>(context, watcher, module);
	case FocusTopic::Strings: return std::make_unique<StringsPage>(context, watcher, module);
	case FocusTopic::Body: return std::make_unique<BodyPage>(context, watcher, module);
	case FocusTopic::Tarab: return std::make_unique<TarabPage>(context, watcher, module);
	case FocusTopic::Chikari: return std::make_unique<ChikariPage>(context, watcher, module);
	case FocusTopic::Drum: return std::make_unique<DrumPage>(context, watcher, module);
	case FocusTopic::Keys: return std::make_unique<KeysPage>(context, watcher, module);
	case FocusTopic::Drones: return std::make_unique<DronesPage>(context, watcher, module);
	case FocusTopic::Mouth: return std::make_unique<MouthPage>(context, watcher, module);
	case FocusTopic::Throat: return std::make_unique<ThroatPage>(context, watcher, module);
	case FocusTopic::Words: return std::make_unique<WordsPage>(context, watcher, module);
	default: return std::make_unique<KnobSheet>(context, watcher, module);
	}
}

FocusTopic ModulePages::instrumentOf(const ModuleControlWatcher &watcher)
{
	return watcher.hasStringOptions() ? FocusTopic::Strings : watcher.body() == instrument::GEOM_MEMBRANE ? FocusTopic::Drum : watcher.saysWords() ? FocusTopic::Mouth : FocusTopic::Keys;
}

void ModulePages::open(UiContext &context, int module, FocusTopic topic)
{
	context.view.focusOf(module).topic.store(static_cast<int>(topic));
	context.show(instrument::MainView::Focus, module);
}
