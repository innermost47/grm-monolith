// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "core/engine/Engine.h"
#include "core/feel/AttackField.h"
#include "core/projects/AppFolders.h"
#include "core/feel/FeelMigration.h"
#include "core/gestures/PhraseLane.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/InstrumentKnobs.h"
#include "core/modules/ParameterRegistry.h"
#include "core/projects/SessionState.h"
#include "core/scenes/SceneBank.h"
#include "core/projects/ViewMemory.h"
#include "core/midi/TouchConstants.hpp"
#include "core/midi/lights/PadWishes.h"
#include "core/midi/WheelConstants.hpp"
#include "core/projects/PresetState.h"
#include "models/sequencer/SongPlace.hpp"

juce::AudioProcessorValueTreeState::ParameterLayout GrmMonolithAudioProcessor::createLayout()
{
	std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

	for (const auto& def : instrument::ParameterRegistry::definitions())
	{
		if (def.type == instrument::ParamType::Choice)
		{
			juce::StringArray choiceArray;
			for (const auto& c : def.choices)
				choiceArray.add(c);

			params.push_back(std::make_unique<juce::AudioParameterChoice>(
				juce::ParameterID(def.id, 1),
				def.name,
				choiceArray,
				(int)def.defaultValue));
		}
		else if (def.type == instrument::ParamType::Bool)
		{
			params.push_back(std::make_unique<juce::AudioParameterBool>(
				juce::ParameterID(def.id, 1),
				def.name,
				def.defaultValue >= 0.5f));
		}
		else
		{
			juce::NormalisableRange<float> range(def.min, def.max);
			if (def.logScale)
				range.setSkewForCentre(std::sqrt(def.min * def.max));

			params.push_back(std::make_unique<juce::AudioParameterFloat>(
				juce::ParameterID(def.id, 1),
				def.name,
				range,
				def.defaultValue,
				juce::AudioParameterFloatAttributes().withLabel(def.unit).withAutomatable(!def.retired)));
		}
	}
	return { params.begin(), params.end() };
}

// The main stereo mix, then one stereo stem per module (off until the host enables it), named after the module.
juce::AudioProcessor::BusesProperties GrmMonolithAudioProcessor::makeBuses()
{
	auto buses = BusesProperties().withOutput("Main", juce::AudioChannelSet::stereo(), true);
	if (juce::PluginHostType::getPluginLoadedAs() == wrapperType_Standalone)
		return buses.withInput("Interface", juce::AudioChannelSet::stereo(), true);
	for (int p = instrument::place::FIRST_INPUT; p < instrument::place::COUNT; ++p)
		buses = buses.withInput(instrument::input::name(p), juce::AudioChannelSet::stereo(), false);
	for (const auto *name : instrument::MODULE_NAMES)
		buses = buses.withOutput(name, juce::AudioChannelSet::stereo(), false);
	return buses;
}

bool GrmMonolithAudioProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
	if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
		return false;
	for (int bus = 1; bus < layouts.outputBuses.size(); ++bus)
	{
		const auto &set = layouts.outputBuses.getReference(bus);
		if (!set.isDisabled() && set != juce::AudioChannelSet::stereo())
			return false;
	}
	for (const auto &set : layouts.inputBuses)
		if (set.size() > (isHostDriven() ? 2 : instrument::input::CHANNELS))
			return false;
	return true;
}

instrument::OutputBuses GrmMonolithAudioProcessor::outputBuses(juce::AudioBuffer<float> &buffer)
{
	instrument::OutputBuses buses;
	// Reserve two slots per DAW bus, even when the previous bus is mono or disabled.
	const bool listen = isHostDriven() || monitoring.enabled();
	const bool preview = previews->readers.load(std::memory_order_relaxed) > 0;
	const int available = listen || preview ? getBusCount(true) : 0;
	const float fall = preview ? static_cast<float>(std::exp(-buffer.getNumSamples() / (0.15 * getSampleRate()))) : 0.0f;
	unsigned measured = 0;
	for (int b = 0; b < available; ++b)
	{
		const auto in = getBusBuffer(buffer, true, b);
		for (int c = 0; c < in.getNumChannels() && 2 * b + c < instrument::input::CHANNELS; ++c)
		{
			const int channel = 2 * b + c;
			if (preview)
			{
				auto &peak = previews->peaks[channel];
				peak.store(juce::jmax(in.getMagnitude(c, 0, in.getNumSamples()), peak.load(std::memory_order_relaxed) * fall), std::memory_order_relaxed);
				measured |= 1u << channel;
			}
			if (listen)
				buses.inputs[channel] = in.getReadPointer(c);
		}
	}
	if (preview)
		for (int c = 0; c < instrument::input::CHANNELS; ++c)
			if ((measured & (1u << c)) == 0)
				previews->peaks[c].store(0.0f, std::memory_order_relaxed);
	auto main = getBusBuffer(buffer, false, 0);
	buses.mainLeft = main.getWritePointer(0);
	buses.mainRight = main.getNumChannels() > 1 ? main.getWritePointer(1) : nullptr;
	for (int m = 0; m < instrument::NUM_MODULES && m + 1 < getBusCount(false); ++m)
	{
		auto *bus = getBus(false, m + 1);
		if (bus == nullptr || !bus->isEnabled() || bus->getNumberOfChannels() == 0)
			continue;
		auto stem = getBusBuffer(buffer, false, m + 1);
		buses.placeLeft[m] = stem.getWritePointer(0);
		buses.placeRight[m] = stem.getNumChannels() > 1 ? stem.getWritePointer(1) : nullptr;
	}
	return buses;
}

namespace
{
	// Every knob a gesture can record, by module and target.
	instrument::PhraseRecorder::Knobs gestureKnobs(juce::AudioProcessorValueTreeState &state, const instrument::HeldBreath &breath)
	{
		instrument::PhraseRecorder::Knobs knobs{};
		for (int m = 0; m < instrument::SEQ_TRACKS; ++m)
		{
			for (int t = instrument::LfoNone + 1; t < instrument::PHRASE_LANES; ++t)
				knobs[static_cast<size_t>(m)][static_cast<size_t>(t)] =
					state.getRawParameterValue(instrument::ParameterRegistry::modulePrefix(m) + instrument::PhraseLane::id(t));
			knobs[static_cast<size_t>(m)][instrument::BREATH_LANE] = &breath.of(m);
		}
		return knobs;
	}

	instrument::MidiRoutes::Channels midiChannels(juce::AudioProcessorValueTreeState &state)
	{
		instrument::MidiRoutes::Channels channels{};
		for (int m = 0; m < instrument::place::PLAYED; ++m)
			channels[static_cast<size_t>(m)] = state.getRawParameterValue(instrument::ParameterRegistry::modulePrefix(m) + instrument::midiroute::CHANNEL_ID);
		return channels;
	}
}

GrmMonolithAudioProcessor::GrmMonolithAudioProcessor(juce::File presetFolder)
	: AudioProcessor(makeBuses()),
	apvts(*this, nullptr, "PARAMS", createLayout()),
	parameterSource(apvts),
	sounding(std::make_unique<instrument::Engine>()),
	engine(*sounding),
	routes(midiChannels(apvts)),
	midiLearn(apvts, routes),
	moduleSounds(presetFolder.getChildFile(instrument::ModuleSounds::FOLDER)),
	playerSounds(presetFolder.getChildFile(instrument::PlayerSounds::FOLDER)),
	tunings(presetFolder.getChildFile(instrument::TuningLibrary::FOLDER)),
	keyLayouts(presetFolder.getChildFile(instrument::RoomKeyLibrary::FOLDER)),
	choices(presetFolder),
	mappings(presetFolder.getChildFile(instrument::MappingLibrary::FOLDER), choices),
	lamps(presetFolder.getChildFile(instrument::PadLampLibrary::FOLDER)),
	presets(apvts, names, rests, std::move(presetFolder)),
	phraseRecorder(gestureKnobs(apvts, heldBreath)),
	midiModeParam(apvts.getRawParameterValue(instrument::SEQ_MIDI_MODE_ID))
{
	solver = std::make_unique<instrument::SolverThread>(parameterSource, modelExchange, &sequencer, &sceneModelExchange, &shownBodies, &levelExchange);
	presets.onProgramsChanged = [this]
	{ updateHostDisplay(ChangeDetails().withProgramChanged(true)); };
	presets.onLoaded = [this]
	{
		const juce::ScopedLock guard(sessionLock);
		soundSync->loaded();
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
			instrument::SoundRolls::bring(sequencer, m, presets.rollsOfLoaded()[static_cast<std::size_t>(m)]);
	};
	presets.rollsNow = [this]
	{
		instrument::SoundRolls::Rolls rolls;
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
			if (!instrument::PlayerSounds::isOff(apvts, m))
				rolls[static_cast<std::size_t>(m)] = instrument::SoundRolls::of(sequencer, m);
		return rolls;
	};
	presets.onPresetSaved = [this](const juce::String &)
	{
		sequencer.sounds.replacePreset(currentSound());
		history.saved();
	};
	presets.onPresetRenamed = [this](const juce::String &oldName, const juce::String &newName)
	{ sequencer.sounds.renamePreset(oldName, newName); };

	sequencerPlayer.attachSounds(&soundSwitch);
	sequencer.feel.listen(0); // until a module asks for it
	engine.listen(sequencer.feel, &sequencer);
	engine.setGestures(&phrasePlayer);
	engine.singFrom(&texts);
	engine.tellMouths(&phraseRecorder);
	instrument::SceneSoundSync::Live live;
	live.parameters = &parameterSource;
	live.write = [this](const instrument::SceneSound& sound)
	{ writeSound(sound); };
	live.names = [this]
	{ return names.all(); };
	live.rests = [this]
	{ return rests.all(); };
	live.presetName = [this]
	{ return presets.currentName(); };
	live.presetDirty = [this]
	{ return presets.isDirty(); };
	live.showPreset = [this](const juce::String& name, bool dirty)
	{
		presets.restoreDirty(dirty);
		// A host may restore state off the message thread. Resolve the file list on the UI thread.
		if (juce::MessageManager::getInstance()->isThisTheMessageThread())
		{
			pendingPreset.reset();
			presets.showLoaded(name);
		}
		else
			pendingPreset = name;
	};
	soundSync = std::make_unique<instrument::SceneSoundSync>(sequencer, std::move(live));
	midiLearn.fromXml(*mappings.ofNewProject()); // a session that comes brings its own
	history.invalidate();
	startTimerHz(instrument::SCENE_SOUND_SYNC_HZ);
}

GrmMonolithAudioProcessor::~GrmMonolithAudioProcessor()
{
	stopTimer();
	solver.reset();
	releaseResources();
}

void GrmMonolithAudioProcessor::showMeters(bool visible) { engine.showMeters(visible); }
float GrmMonolithAudioProcessor::getModulePeakL(int i) const { return engine.getModulePeakL(i); }
float GrmMonolithAudioProcessor::getModulePeakR(int i) const { return engine.getModulePeakR(i); }
float GrmMonolithAudioProcessor::getMasterPeakL() const { return engine.getMasterPeakL(); }
float GrmMonolithAudioProcessor::getMasterPeakR() const { return engine.getMasterPeakR(); }
instrument::BreathReading GrmMonolithAudioProcessor::breath(int module) const { return engine.shown().breath(module); }
instrument::MouthReading GrmMonolithAudioProcessor::mouth(int module) const { return engine.shown().mouth(module); }
int GrmMonolithAudioProcessor::says(int module) const { return engine.shown().says(module); }
instrument::PadStrokes GrmMonolithAudioProcessor::padStrokes(int module) const { return engine.shown().strokes(module); }
float GrmMonolithAudioProcessor::roomNote(int module, int voice) const { return engine.shown().note(module, voice); }
unsigned GrmMonolithAudioProcessor::dronesOf(int module) const { return engine.shown().drones(module); }
const instrument::SoundLight *GrmMonolithAudioProcessor::readLight() { return engine.readLight(); }

// Only inside a host: the application has no button for it, its keys play notes, and a pad can learn any scene.
bool GrmMonolithAudioProcessor::keysPlayScenes() const
{
	return isHostDriven() && static_cast<int>(midiModeParam->load()) == instrument::SEQ_MIDI_MODE_SCENES;
}

void GrmMonolithAudioProcessor::timerCallback()
{
	syncSceneSound();
	followRolls();
	history.captureMappings();
	dice.advance();
	followTake();
	followPads();
	if (startsAt && static_cast<std::int32_t>(solver->turns() - *startsAt) >= 0)
	{
		startsAt.reset();
		sequencer.isPlaying.store(true);
	}
#if GRM_LOAD_TRACE
	loadTrace.write(presets.currentName(), openStems());
#endif
}

void GrmMonolithAudioProcessor::followTake()
{
	const juce::ScopedLock guard(sessionLock);
	recordPad.advance(midiLearn.buttons().triggers(instrument::midibutton::Record));
	sequencerTake.advance();
	verses.follow(sequencerTake.isOn());
	songs.follow(sequencerTake.isOn());
}

void GrmMonolithAudioProcessor::followPads()
{
	if (alone != nullptr)
		alone->lights.advance(instrument::PadWishes::of(*this), midiLearn.touches(), juce::Time::getMillisecondCounterHiRes());
}

void GrmMonolithAudioProcessor::followRolls()
{
	const juce::ScopedLock guard(sessionLock);
	if (!soundSync->followsSelection())
		syncSceneSound();
	rolls.follow();
}

void GrmMonolithAudioProcessor::playWhenSolved()
{
	if (!isHostDriven())
		startsAt = solver->turns() + 2; // the turn under way may have read before
}

void GrmMonolithAudioProcessor::recallSceneSound()
{
	const juce::ScopedLock guard(sessionLock);
	soundSync->recall(sequencer.editedScene.load());
}

void GrmMonolithAudioProcessor::holdSound(const instrument::SceneSound& sound)
{
	const juce::ScopedLock guard(sessionLock);
	soundSync->hold(sound);
}

void GrmMonolithAudioProcessor::bringInstrument(instrument::PatternId id, const instrument::PatternInstrument& brought)
{
	const juce::ScopedLock guard(sessionLock);
	soundSync->bring(id, brought);
}

void GrmMonolithAudioProcessor::spreadInstrument(instrument::PatternId id)
{
	const juce::ScopedLock guard(sessionLock);
	soundSync->spread(id);
}

void GrmMonolithAudioProcessor::syncSceneSound()
{
	const juce::ScopedLock guard(sessionLock);
	if (pendingPreset)
	{
		const auto name = *pendingPreset;
		pendingPreset.reset();
		presets.showLoaded(name);
	}
	// The parameters and preset bar follow the scene selected in the interface. In scenes mode, processBlock
	// deliberately ignores the solver models from these parameters so selecting another scene cannot replace the
	// sound that the DAW is currently playing.
	soundSync->update(sequencer.editedScene.load());
}

void GrmMonolithAudioProcessor::writeSound(const instrument::SceneSound& sound)
{
	const auto& defs = instrument::ParameterRegistry::definitions();
	for (size_t i = 0; i < defs.size() && i < sound.values.size(); ++i)
	{
		if (defs[i].session && instrument::InstrumentKnobs::moduleOf(i) < 0)
			continue;
		if (auto* param = apvts.getParameter(defs[i].id))
			param->setValueNotifyingHost(param->convertTo0to1(sound.values[i]));
	}
	names.set(sound.names);
	rests.set(sound.rests);
}

void GrmMonolithAudioProcessor::nameInstrument(int module, const instrument::GivenName &name, const juce::String &sound)
{
	names.give(module, name, sound);
	nameChanged();
}

void GrmMonolithAudioProcessor::nameStroke(int module, int pad, const instrument::GivenName &name)
{
	names.givePad(module, pad, name);
	nameChanged();
}

void GrmMonolithAudioProcessor::nameChanged()
{
	presets.restoreDirty(true);
	updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
}

unsigned GrmMonolithAudioProcessor::openStems() const
{
	unsigned stems = 0;
	for (int m = 0; m < instrument::NUM_MODULES && m + 1 < getBusCount(false); ++m)
		if (const auto *bus = getBus(false, m + 1); bus != nullptr && bus->isEnabled() && bus->getNumberOfChannels() > 0)
			stems |= 1u << m;
	return stems;
}

void GrmMonolithAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
	monitoring.suspend();
	previews->clear();
	solver->setSampleRate(sampleRate);
	arriving.prepare(MIDI_BYTES);
	if (alone != nullptr)
	{
		alone->controllers.prepare(sampleRate);
		alone->recorder.prepare(sampleRate);
		alone->film.prepare(sampleRate);
		alone->takes.prepare(sampleRate);
	}
	engine.setHeard(channels.heard());
	engine.prepare(sampleRate, samplesPerBlock, openStems());
	sequencer.feel.reset();
	load.prepare(sampleRate, samplesPerBlock);
	if (!isHostDriven())
		metronome.prepare(sampleRate);

	const auto initialModel = std::make_unique<instrument::Model>();
	if (instrument::NetworkSolver::solve(instrument::ParameterRegistry::snapshot(parameterSource), sampleRate, *initialModel))
		engine.updateModel(*initialModel);
	soundSwitch.holds(instrument::Lineup::at(sequencer.knobs.lineup.load()));
}

void GrmMonolithAudioProcessor::releaseResources()
{
	monitoring.suspend();
	previews->clear();
	if (alone != nullptr)
	{
		alone->sync.stop();
		if (alone->link)
			alone->link->reset();
	}
	liveStrokes.stop(engine);
	phrasePlayer.stop(engine);
	cue.enter(-1);
	engine.reset();
	routes.forget();
	phraseRecorder.resetKeys();
	sequencerPlayer.reset();
	clockScene = -1;
	sceneOrigin = 0.0;
	sequencer.hostPlaying.store(false);
	sequencer.isPlaying.store(false);
	sequencer.currentStep.store(-1);
	sequencer.songPlace.store(-1);
	sequencer.playingScene.store(-1);
}

// The lane of a tanpura that plays by itself starts and stops it, even at rest.
void GrmMonolithAudioProcessor::followDrones(bool playing)
{
	unsigned rolling = 0, resting = 0;
	for (int t = 0; t < instrument::SEQ_TRACKS; ++t)
	{
		auto &track = sequencer.tracks[static_cast<std::size_t>(t)];
		if (playing)
			track.alone.store(false);
		if (!sequencer.isAudible(t))
			continue;
		rolling |= track.running.load() ? 1u << t : 0u;
		resting |= track.alone.load() ? 1u << t : 0u;
	}
	engine.setDrones(rolling, resting);
}

void GrmMonolithAudioProcessor::runAlone(juce::AudioDeviceManager &devices, juce::PropertySet &settings, std::unique_ptr<instrument::LinkClock> link)
{
	monitoring.attach(devices);
	auto session = std::make_unique<instrument::StandaloneSession>(*this, routes, devices, settings, sequencer, std::move(link));
	session->recorder.prepare(getSampleRate());
	session->film.prepare(getSampleRate());
	session->takes.prepare(getSampleRate());
	const juce::SpinLock::ScopedLockType lock(aloneLock);
	alone = std::move(session);
}

// What the host, the window and each controller send, side by side: which one it is says which modules hear it.
void GrmMonolithAudioProcessor::gather(const juce::MidiBuffer &fromHost, int numSamples)
{
	for (int s = 0; s < instrument::MidiRoutes::SOURCES; ++s)
		arriving[s].clear();
	arriving[instrument::MidiRoutes::HOST].addEvents(fromHost, 0, -1, 0);
	if (const juce::SpinLock::ScopedTryLockType lock(aloneLock); lock.isLocked() && alone != nullptr && numSamples > 0)
		alone->controllers.collect(arriving, numSamples);
	if (const auto moved = routes.changed())
		engine.restHands(moved);
}

void GrmMonolithAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
	juce::ScopedNoDenormals noDenormals;
	const instrument::LoadGauge::Block measured(load, buffer.getNumSamples());
	engine.ease(isNonRealtime() ? 0.0 : load.share());
#if GRM_LOAD_TRACE
	instrument::LoadTrace::Block traced(loadTrace, buffer.getNumSamples(), getSampleRate());
#endif
	const bool scenesMode = keysPlayScenes();
	const double blockTime = juce::Time::getMillisecondCounterHiRes();
	gather(midiMessages, buffer.getNumSamples());

	if (const auto* newModel = modelExchange.consume())
		if (!scenesMode && soundSwitch.take(*newModel, engine))
		{
#if GRM_LOAD_TRACE
			traced.newModel();
#endif
		}
	if (const auto *moved = levelExchange.consume())
		if (!scenesMode)
			soundSwitch.take(*moved, engine);
	soundSwitch.beginBlock(engine, scenesMode || sequencer.liveMode.load(), isNonRealtime());
	engine.setHeard(channels.heard());

	const int numSamples = buffer.getNumSamples();
	const bool host = isHostDriven();
	const int playing = sequencer.playingScene.load();
	const int selected = scenesMode && playing >= 0 ? playing : sequencer.editedScene.load();
	auto timing = sequencer.timing(selected);
	bool linked = false;
	auto transport = readTransport(numSamples, timing.tempo, selected, linked);
	const double hostOrigin = transport.barOrigin;
	if (!linked)
		transport.grid = cue.grid(selected);
	if (!transport.playing || clockScene != selected)
		sceneOrigin = 0.0;
	clockScene = selected;
	if (!host || timing.meter)
		transport.barOrigin = sceneOrigin;
	transport.bar = transport.grid.barAt(transport.barOrigin - sceneOrigin);
	const bool allowLateKey = scenesMode && !sequencer.liveMode.load() && isHostDriven();
	int stepCount = sequencerPlayer.schedule(transport, getSampleRate(), numSamples, allowLateKey);
	if (std::exchange(rolling, transport.playing) && !transport.playing)
		engine.setSustainPedal(false); // at rest, the pedal is the player's
	if (!transport.playing)
	{
		sequencer.currentStep.store(-1);
		sequencer.playingScene.store(-1);
		sequencerPlayer.transportStopped(sequencer, engine);
		cue.enter(-1);
	}
	// Keys playing notes: the song has its own time line, whatever bar the transport starts from. A launched scene starts
	// where it was launched (SequencerPlayer).
	else if (!scenesMode && !sequencer.liveMode.load())
		cue.enter(sequencer.editedScene.load());
	if (transport.playing)
		sequencerPlayer.followPatterns(sequencer, engine, transport.ppq);

	// The block is rendered in ranges split at every MIDI event and step boundary: sample accurate.
	// The mix writes every output sample after all inputs have read it.
	const auto buses = outputBuses(buffer);
	followDrones(transport.playing);
	engine.beginBlock(transport);
	windowKeys.drain(arriving[instrument::MidiRoutes::WINDOW], engine);
	int cursor = 0;
	int nextStep = 0;
	int scheduleStart = 0;

	auto renderUntil = [&](int position)
	{
		if (position > cursor)
		{
			if (!host)
			{
				const juce::SpinLock::ScopedTryLockType guard(aloneLock);
				if (guard.isLocked() && alone != nullptr)
				{
					if (isNonRealtime())
						alone->sync.stop();
					else
						alone->sync.render(transport, getSampleRate(), cursor, position, blockTime);
				}
			}
			liveStrokes.render(engine, buses, transport, getSampleRate(), cursor, position - cursor);
			cursor = position;
		}
	};
	auto playStepsUntil = [&](int position)
	{
		while (nextStep < stepCount && scheduleStart + sequencerPlayer.event(nextStep).sampleOffset <= position)
		{
			const auto e = sequencerPlayer.event(nextStep++);
			const int boundary = scheduleStart + e.sampleOffset;
			renderUntil(boundary);
			sequencerPlayer.playStep(sequencer, engine, e, scenesMode, &phraseRecorder);
			liveStrokes.sync(e.ppq);
			const int launched = sequencer.playingScene.load();
			if (launched < 0 || launched == clockScene)
				continue;
			clockScene = launched;
			const auto incoming = sequencer.timing(launched);
			const auto grid = cue.grid(launched);
			// Launched on a bar in the middle of the last scene, it starts from its own first step.
			const bool inside = sequencer.liveMode.load() && (e.step != 0 || grid.bars != transport.grid.bars);
			const double tempo = host || linked ? transport.bpm : incoming.tempo;
			if (!inside && grid.meter == transport.grid.meter && grid.triplets == transport.grid.triplets &&
				tempo == transport.bpm && (!host || (timing.meter == 0) == (incoming.meter == 0)))
				continue;

			// The outgoing bar owns this boundary. Discard its remaining events, including
			// the stale tempo, and schedule the new scene after its already-played attack.
			timing = incoming;
			sceneOrigin = e.ppq;
			transport.barOrigin = host && !timing.meter ? hostOrigin : sceneOrigin;
			transport.grid = grid;
			transport.bar = grid.barAt(transport.barOrigin - sceneOrigin);
			const double perSample = tempo / (instrument::SECONDS_PER_MINUTE * getSampleRate());
			if (!host && tempo != transport.bpm)
			{
				transport.bpm = tempo;
				transport.ppq = e.ppq - boundary * perSample;
				internalClock.setNextPosition(transport.ppq + numSamples * perSample);
			}
			engine.changeClock(transport);
			auto tail = transport;
			scheduleStart = boundary + 1;
			tail.ppq += scheduleStart * perSample;
			nextStep = 0;
			stepCount = sequencerPlayer.schedule(tail, getSampleRate(), numSamples - scheduleStart, allowLateKey);
		}
	};

	// Controllers act the same whether the keys play notes or scenes.
	const auto controllers = [this](const juce::MidiMessage &msg, unsigned modules, int source)
	{
		if (msg.isController())
			midiLearn.processMidiMessage(msg, source);
		if (msg.isController() && msg.getControllerNumber() == instrument::damper::CONTROLLER)
			engine.setPedalValue(msg.getControllerValue(), modules);
		else if (msg.isPitchWheel())
			engine.setPitchWheel(msg.getPitchWheelValue(), modules);
		else if (msg.isControllerOfType(instrument::wheels::MODULATION) && !midiLearn.isLearned(msg, source))
		{
			engine.setModulationWheel(msg.getControllerValue() / 127.0, modules);
			heldBreath.turn(msg.getControllerValue() / 127.0, modules, engine.parts());
		}
		else if (msg.isControllerOfType(instrument::wheels::BREATH) && !midiLearn.isLearned(msg, source))
		{
			engine.setBreath(msg.getControllerValue() / 127.0, modules);
			heldBreath.blow(msg.getControllerValue() / 127.0, modules);
		}
		else if (msg.isChannelPressure())
			engine.setPressure(msg.getChannelPressureValue() / 127.0, modules);
		else if (msg.isAftertouch())
			engine.setKeyPressure(msg.getNoteNumber(), msg.getAfterTouchValue() / 127.0, modules);
	};

	arriving.forEach([&](int source, const juce::MidiMessageMetadata &metadata)
	{
		const int position = juce::jlimit(0, numSamples - 1, metadata.samplePosition);
		const auto msg = metadata.getMessage();
		if (msg.getChannel() == 0)
			return; // nothing here answers what is said to the whole system
		if (instrument::midibutton::Presses presses; midiLearn.take(source, msg, presses))
		{
			for (int i = 0; i < presses.count; ++i)
				deck.press(presses.events[static_cast<std::size_t>(i)], transport.playing, host, engine.parts().drones());
			return;
		}
		const unsigned hearing = routes.heard(source, msg.getChannel());
		if (scenesMode)
		{
			// PPQ and MIDI can round the same boundary to adjacent samples. Finish the MIDI
			// group before triggering that step, including a loop's note-off/note-on pair.
			playStepsUntil(position - 1 - (allowLateKey ? 1 : 0));
			renderUntil(position);
			controllers(msg, hearing, source);
			if (msg.isNoteOn() || msg.isNoteOff())
				sequencerPlayer.sceneKey(msg.getNoteNumber(), msg.isNoteOn(), sequencer, engine);
			return; // the keys play the scenes, never notes
		}

		playStepsUntil(position);
		renderUntil(position);
		controllers(msg, hearing, source);
		if (!msg.isNoteOnOrOff())
			return;
		const unsigned played = msg.isNoteOn() ? routes.press(source, msg.getChannel(), msg.getNoteNumber()) : routes.lift(source, msg.getChannel(), msg.getNoteNumber());
		// Observe the physical key once, before an armed Paint roll maps it to the scale.
		const auto heard = msg.isNoteOn() ? played & engine.parts().hearing(msg.getNoteNumber()) & ~engine.parts().spoken(msg.getNoteNumber()) & engine.parts().sounding() : played;
		bool pitched = false;
		for (int t = 0; t < instrument::SEQ_TRACKS && msg.isNoteOn() && !pitched; ++t)
			pitched = (heard & (1u << t)) && engine.parts().pitched(t, msg.getNoteNumber());
		sequencer.feel.touch(msg.getNoteNumber(), msg.isNoteOn() ? msg.getFloatVelocity() : 0.0f, heard, true, pitched);
		const bool unmeasured = !msg.isNoteOn() && (msg.getVelocity() == 0 || msg.getVelocity() == instrument::touch::UNMEASURED_VELOCITY);
		phraseRecorder.perform(engine, msg.getNoteNumber(), msg.isNoteOn(), unmeasured ? -1.0f : msg.getFloatVelocity(), played, sequencer.keyRoot.load(), sequencer.keyScale.load());
	});

	playStepsUntil(numSamples - 1);
	renderUntil(numSamples);
	engine.endBlock();
	if (!host)
	{
		// A take holds what is played, not the metronome, nor another take that is listened to.
		const juce::SpinLock::ScopedTryLockType guard(aloneLock);
		const bool apart = guard.isLocked() && alone != nullptr;
		if (apart)
		{
			alone->recorder.feed().push(buses.mainLeft, buses.mainRight, numSamples, {transport.playing, transport.bpm, transport.grid.barQuarters(), transport.ppq - transport.barOrigin});
			alone->film.pass(buses.mainLeft, buses.mainRight, numSamples);
		}
		metronome.render(buses, transport, numSamples, sequencer.metronome.load());
		if (apart)
			alone->takes.render(buses.mainLeft, buses.mainRight, numSamples);
	}
	sequencer.songPlace.store(instrument::SongPlace::at(transport).packed());
#if GRM_LOAD_TRACE
	traced.notes(engine.soundingNotes());
#endif
}

bool GrmMonolithAudioProcessor::isHostDriven() const
{
	return wrapperType != wrapperType_Standalone;
}

instrument::TransportState GrmMonolithAudioProcessor::readTransport(int numSamples, double standaloneTempo, int selected, bool &linked)
{
	if (!isHostDriven())
	{
		sequencer.hostPlaying.store(false);
		expectedHostPpqValid = false;
		const juce::SpinLock::ScopedTryLockType guard(aloneLock);
		if (guard.isLocked() && alone && alone->link && alone->link->enabled() && getSampleRate() > 0.0 && numSamples > 0)
		{
			linked = true;
			auto state = internalClock.advance(sequencer.isPlaying.load(), standaloneTempo, getSampleRate(), 0);
			state.grid = cue.grid(selected);
			alone->link->advance(state, sequencer.isPlaying, getSampleRate(), numSamples);
			internalClock.setNextPosition(state.playing ? state.ppq + state.bpm * numSamples / (instrument::SECONDS_PER_MINUTE * getSampleRate()) : 0.0);
			return state;
		}
		return internalClock.advance(sequencer.isPlaying.load(), standaloneTempo, getSampleRate(), numSamples);
	}

	// Inside a host the host's transport is the only master of the sequencer.
	instrument::TransportState state;
	state.bpm = sequencer.displayedTempo();
	if (auto* playHead = getPlayHead())
	{
		if (const auto position = playHead->getPosition())
		{
			const bool hostPlaying = position->getIsPlaying();
			sequencer.hostPlaying.store(hostPlaying);
			if (const auto bpm = position->getBpm(); bpm && std::isfinite(*bpm) && *bpm > 0.0)
			{
				state.bpm = *bpm;
				sequencer.externalTempo.store(static_cast<float>(*bpm));
			}
			if (const auto signature = position->getTimeSignature())
			{
				using Grid = instrument::SequencerGrid;
				const int id = signature->numerator > 0 && signature->numerator <= 16 &&
					signature->denominator > 0 && signature->denominator <= 16
					? Grid::signature(signature->numerator, signature->denominator) : Grid::common;
				sequencer.hostMeter.store(Grid::valid(id) ? id : Grid::common);
			}
			if (const auto bar = position->getPpqPositionOfLastBarStart(); bar && std::isfinite(*bar))
				state.barOrigin = *bar;
			const auto ppq = position->getPpqPosition();
			const double sampleRate = getSampleRate();
			if (ppq)
				state.ppq = *ppq;
			else if (hostPlaying && expectedHostPpqValid)
				state.ppq = expectedHostPpq;

			if (hostPlaying && sampleRate > 0.0 && (ppq || expectedHostPpqValid))
			{
				state.playing = hostPlaying;
				expectedHostPpq = state.ppq + state.bpm / (instrument::SECONDS_PER_MINUTE * sampleRate) * numSamples;
				expectedHostPpqValid = true;
			}
			else
				expectedHostPpqValid = false;
		}
		else
		{
			sequencer.hostPlaying.store(false);
			expectedHostPpqValid = false;
		}
	}
	else
	{
		sequencer.hostPlaying.store(false);
		expectedHostPpqValid = false;
	}
	return state;
}

juce::AudioProcessorEditor* GrmMonolithAudioProcessor::createEditor()
{
	const auto sizeFile = isHostDriven()
		? instrument::PresetLibrary::defaultFolder().getSiblingFile("EditorSize.xml") : juce::File{};
	auto editor = std::make_unique<GrmMonolithPluginEditor>(*this, sizeFile);
	if (!choices.hasVisited())
		editor->showVisit();
	return editor.release();
}

std::unique_ptr<juce::XmlElement> GrmMonolithAudioProcessor::sessionXml(bool workAlone)
{
	const juce::ScopedLock guard(sessionLock);
	if (workAlone)
	{
		juce::XmlElement ofSession(apvts.state.getType().toString());
		inputs.write(ofSession);
		monitoring.write(ofSession);
		const auto &defs = instrument::ParameterRegistry::definitions();
		for (size_t i = 0; i < defs.size(); ++i)
			if (const auto &def = defs[i]; def.session && instrument::InstrumentKnobs::moduleOf(i) < 0)
			{
				auto *param = ofSession.createNewChildElement(instrument::APVTS_PARAM_TAG);
				param->setAttribute(instrument::APVTS_PARAM_ID, juce::String(def.id));
				param->setAttribute(instrument::APVTS_PARAM_VALUE, static_cast<double>(apvts.getRawParameterValue(def.id)->load()));
			}
		return instrument::SessionState::compose(ofSession, *sequencer.toXml(true), *midiLearn.toXml(), *instrument::ViewMemory::toXml(view), {}, false, routes.toXml().get());
	}
	const auto parameters = apvts.copyState().createXml();
	inputs.write(*parameters);
	monitoring.write(*parameters);
	instrument::InstrumentNames::write(*parameters, names.all());
	instrument::KnobRests::write(*parameters, rests.all());
	return instrument::SessionState::compose(*parameters, *sequencer.toXml(), *midiLearn.toXml(), *instrument::ViewMemory::toXml(view),
											 pendingPreset.value_or(presets.currentName()), presets.isDirty(), routes.toXml().get());
}

void GrmMonolithAudioProcessor::getStateInformation(juce::MemoryBlock& destData) { copyXmlToBinary(*sessionXml(), destData); }

void GrmMonolithAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
	if (const auto session = getXmlFromBinary(data, sizeInBytes))
		restore(*session);
}

bool GrmMonolithAudioProcessor::restore(const juce::XmlElement &session)
{
	const auto parts = instrument::SessionState::decompose(session, apvts.state.getType().toString());
	if (parts.parameters == nullptr)
		return false;
	const juce::ScopedLock guard(sessionLock);
	const auto route = monitoring.beginRestore(*parts.parameters);
	instrument::FeelMigration::bringOver(*parts.parameters, parts.sequencer.get());
	instrument::PresetState::upgrade(*parts.parameters);
	names.set(instrument::InstrumentNames::take(*parts.parameters));
	inputs.take(*parts.parameters);
	const bool rested = instrument::KnobRests::isIn(*parts.parameters);
	rests.set(instrument::KnobRests::take(*parts.parameters));
	if (!rested && parts.preset)
		rests.set(presets.restsOf(*parts.preset));
	apvts.replaceState(juce::ValueTree::fromXml(*parts.parameters));
	if (parts.sequencer)
		sequencer.fromXml(*parts.sequencer);
	soundSync->restoreSession(parts.preset, parts.presetDirty);
	if (parts.midiLearn)
		midiLearn.fromXml(*parts.midiLearn);
	else
		midiLearn.clearAll();
	routes.fromXml(parts.midiRoutes.get());
	if (parts.view)
		instrument::ViewMemory::fromXml(*parts.view, view);
	view.sceneBank.store(instrument::SceneBank::bankOf(sequencer.editedScene.load()));
	sequencerTake.forget();
	history.invalidate();
	rolls.forget();
	monitoring.restore(route);
	return true;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
	instrument::AppFolders::bringOver(); // before anything is read
	return new GrmMonolithAudioProcessor();
}
