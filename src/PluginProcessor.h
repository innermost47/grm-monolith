// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <optional>
#include "core/ApvtsParameterSource.h"
#include "core/LoadGauge.h"
#include "core/Metronome.h"
#include "core/MixerChannels.h"
#include "core/Engine.h"
#include "core/EditHistory.h"
#include "core/InstrumentNames.h"
#include "core/InputNames.h"
#include "core/InputMonitor.h"
#include "models/InputLevels.hpp"
#include "core/InternalClock.h"
#include "core/KnobRests.h"
#include "core/LiveKeeper.h"
#include "core/LiveStrokes.h"
#include "core/PhrasePlayer.h"
#include "core/SequencerPlayer.h"
#include "models/TransportState.hpp"
#if GRM_LOAD_TRACE
#include "core/LoadTrace.h"
#endif
#include "core/DiceHand.h"
#include "core/NoteDice.h"
#include "core/DicePads.h"
#include "core/DiceHand.h"
#include "core/MidiLearnManager.h"
#include "core/SceneSoundSwitch.h"
#include "core/RollLender.h"
#include "core/SceneSoundSync.h"
#include "core/ModuleSounds.h"
#include "core/PlayerSounds.h"
#include "core/Preferences.h"
#include "core/RecordPad.h"
#include "core/RoomKeyLibrary.h"
#include "core/TuningLibrary.h"
#include "core/PresetManager.h"
#include "core/ScreenKeys.h"
#include "core/SequencerTake.h"
#include "core/SolverThread.h"
#include "core/StandaloneSession.h"
#include "core/TripleBuffer.hpp"
#include "models/Model.hpp"
#include "models/SceneModel.hpp"
#include "models/SequencerData.h"
#include "models/ViewState.hpp"

// The timer keeps the parameters and preset bar on the selected scene's sound (SceneSoundSync): it runs editor or not.
class GrmMonolithAudioProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
	explicit GrmMonolithAudioProcessor(juce::File presetFolder = instrument::PresetLibrary::defaultFolder());
	~GrmMonolithAudioProcessor() override;

	instrument::SequencerData& getSequencerData() { return sequencer; }
	instrument::PhraseRecorder& getPhraseRecorder() { return phraseRecorder; }
	instrument::SequencerTake& take() { return sequencerTake; }

	// True inside a host: the host transport drives the sequencer (no internal play or tempo).
	bool isHostDriven() const;
	instrument::MidiLearnManager& getMidiLearnManager() { return midiLearn; }
	instrument::MidiRoutes& midiRoutes() { return routes; }
	instrument::PresetManager& getPresetManager() { return presets; }
	instrument::InstrumentNames& instrumentNames() { return names; }
	instrument::InputNames& inputNames() { return inputs; }
	instrument::InputMonitor& inputMonitor() { return monitoring; }
	std::shared_ptr<instrument::InputLevels> inputLevels() const { return previews; }
	void showMeters(bool visible) { engine.showMeters(visible); }
	instrument::KnobRests& knobRests() { return rests; }
	void nameStroke(int module, int pad, const instrument::GivenName &name);
	void nameInstrument(int module, const instrument::GivenName &name, const juce::String &sound = {}); // an edit of the sound, as a knob that turns
	const instrument::ModuleSounds &getModuleSounds() const { return moduleSounds; }
	const instrument::PlayerSounds &getPlayerSounds() const { return playerSounds; }
	const instrument::TuningLibrary &getTunings() const { return tunings; }
	const instrument::RoomKeyLibrary &getKeyLayouts() const { return keyLayouts; }
	instrument::Preferences &preferences() { return choices; }
	instrument::EditHistory& edits() { return history; }
	instrument::DicePads& dicePads() { return dice; }
	instrument::DiceHand& diceHand() { return thrower; }
	instrument::ViewState& viewState() { return view; }
	instrument::ScreenKeys& screenKeys() { return windowKeys; }
	// Given by the standalone application, null inside a DAW.
	void runAlone(juce::AudioDeviceManager &devices, juce::PropertySet &settings, std::unique_ptr<instrument::LinkClock> link = {});
	instrument::StandaloneSession *standalone() { return alone.get(); }

	void prepareToPlay(double sampleRate, int samplesPerBlock) override;
	void releaseResources() override;
	void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
	bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

	juce::AudioProcessorEditor* createEditor() override;
	bool hasEditor() const override { return true; }

	const juce::String getName() const override { return JucePlugin_Name; }
	bool acceptsMidi() const override { return true; }
	bool producesMidi() const override { return false; }
	double getTailLengthSeconds() const override { return instrument::HOST_TAIL_SECONDS; }

	int getNumPrograms() override { return presets.programCount(); }
	int getCurrentProgram() override { return juce::jmax(0, presets.currentProgram()); }
	void setCurrentProgram(int index) override { presets.loadProgram(index); history.invalidate(); }
	const juce::String getProgramName(int index) override { return presets.programName(index); }
	void changeProgramName(int, const juce::String&) override {}

	void getStateInformation(juce::MemoryBlock& destData) override;
	void setStateInformation(const void* data, int sizeInBytes) override;
	// All that a session keeps. `workAlone`: without its sounds nor what is only of the moment (ProjectContent).
	std::unique_ptr<juce::XmlElement> sessionXml(bool workAlone = false);
	bool restore(const juce::XmlElement &session);	  // false when it holds no parameters of this plugin: nothing has changed
	void syncSceneSound();
	void followTake(); // window or not
	void followRolls(); // a blank pattern opens in the roll its track was in
	instrument::RollLender &rollLender() { return rolls; }
	void playWhenSolved(); // starts the transport of the standalone once what was just written can be heard
	std::uint32_t solverTurns() const { return solver->turns(); }
	void recallSceneSound();
	instrument::SceneSound currentSound() const { return soundSync->liveSound(); }
	// The instruments of the patterns (SceneSoundSync). A sound the knobs have already, and which of its instruments are in sight.
	void holdSound(const instrument::SceneSound& sound);
	void alignSound(instrument::SceneSound& sound) const { soundSync->align(sound); }
	std::optional<instrument::PatternInstrument> instrumentOf(instrument::PatternId id) const { return soundSync->instrumentOf(id); }
	void bringInstrument(instrument::PatternId id, const instrument::PatternInstrument& brought);
	void spreadInstrument(instrument::PatternId id);

	juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
	instrument::LoadGauge& loadGauge() { return load; }

	float getModulePeakL(int i) const { return engine.getModulePeakL(i); }
	float getModulePeakR(int i) const { return engine.getModulePeakR(i); }
	float getMasterPeakL() const { return engine.getMasterPeakL(); }
	float getMasterPeakR() const { return engine.getMasterPeakR(); }
	instrument::BreathReading breath(int module) const { return engine.breath(module); }
	instrument::LiveKeeper &getLiveKeeper() { return liveKeeper; }
	instrument::PadStrokes padStrokes(int module) const { return engine.padStrokes(module); }
	float roomNote(int module, int voice) const { return engine.roomNote(module, voice); }
	// For the one window: what sounds, and the bodies as last solved; nullptr when it has them, but a window that opens has none.
	const instrument::SoundLight *readLight() { return engine.readLight(); }
	const instrument::SolvedBodies *readBodies(bool opening = false)
	{
		const auto &latest = bodies();
		return std::exchange(unseen, false) || opening ? &latest : nullptr;
	}
	const instrument::SolvedBodies &bodies() // as last solved, window or not; message thread
	{
		unseen |= shownBodies.consume() != nullptr;
		return shownBodies.held();
	}

private:
	void nameChanged();
	static BusesProperties makeBuses();
	instrument::OutputBuses outputBuses(juce::AudioBuffer<float>& buffer);
	bool keysPlayScenes() const;
	void timerCallback() override;
	unsigned openStems() const; // the separate outputs the host has enabled
	void writeSound(const instrument::SceneSound& sound);
	juce::AudioProcessorValueTreeState apvts;
	instrument::ApvtsParameterSource parameterSource;
	instrument::MixerChannels channels{parameterSource};
	instrument::TripleBuffer<instrument::Model> modelExchange;
	instrument::TripleBuffer<instrument::MixLevels> levelExchange;
	instrument::TripleBuffer<instrument::SolvedBodies> shownBodies;
	bool unseen = false; // by the window
	std::unique_ptr<instrument::SolverThread> solver;
	instrument::Engine engine;
	instrument::ViewState view;
	instrument::ScreenKeys windowKeys;
	instrument::SequencerData sequencer;
	instrument::MidiRoutes routes;
	instrument::MidiLearnManager midiLearn;
	instrument::MidiDeck deck{sequencer, view, midiLearn.buttons()};
	instrument::DicePads dice{*this, deck};
	instrument::DiceHand thrower{apvts, sequencer};
	instrument::MidiMerge<instrument::MidiRoutes::SOURCES> arriving; // what each source sends in a block
	bool rolling = false;											  // the transport, in the last block
	instrument::ModuleSounds moduleSounds;
	instrument::PlayerSounds playerSounds;
	instrument::TuningLibrary tunings;
	instrument::RoomKeyLibrary keyLayouts;
	instrument::Preferences choices;
	instrument::InstrumentNames names;
	instrument::InputNames inputs;
	instrument::InputMonitor monitoring;
	std::shared_ptr<instrument::InputLevels> previews = std::make_shared<instrument::InputLevels>();
	instrument::KnobRests rests;
	instrument::PresetManager presets;
	instrument::PatternCue cue{sequencer};
	instrument::SequencerPlayer sequencerPlayer{cue};
	instrument::PhraseRecorder phraseRecorder;
	instrument::PhrasePlayer phrasePlayer{sequencer, cue, &phraseRecorder};
	instrument::LiveStrokes liveStrokes{sequencer, cue, phrasePlayer};
	void gather(const juce::MidiBuffer &fromHost, int numSamples);
	void followDrones(bool playing);
	static constexpr std::size_t MIDI_BYTES = 2048; // of each source, in a block, before anything is allocated
	std::atomic<float> *midiModeParam = nullptr; // what the MIDI keys play (instrument::SEQ_MIDI_MODE_ID)
	instrument::TripleBuffer<instrument::SceneModel> sceneModelExchange;
	instrument::SceneSoundSwitch soundSwitch{sequencer, sceneModelExchange};
	std::unique_ptr<instrument::SceneSoundSync> soundSync;
	juce::CriticalSection sessionLock;
	std::optional<std::uint32_t> startsAt; // turn of the solver
	std::optional<juce::String> pendingPreset;
	instrument::EditHistory history{*this};
	instrument::LiveKeeper liveKeeper{sequencer, liveStrokes, history};
	instrument::RollLender rolls{sequencer};
	instrument::SequencerTake sequencerTake{*this, phraseRecorder};
	instrument::RecordPad recordPad{deck, sequencerTake};
	instrument::InternalClock internalClock;
	instrument::Metronome metronome;
	instrument::LoadGauge load;
	std::unique_ptr<instrument::StandaloneSession> alone;
	juce::SpinLock aloneLock; // it comes while the audio may already run
#if GRM_LOAD_TRACE
	instrument::LoadTrace loadTrace;
#endif
	double sceneOrigin = 0.0;
	int clockScene = -1;
	double expectedHostPpq = 0.0; // predicted next PPQ when the host briefly omits position data at a loop edge
	bool expectedHostPpqValid = false;

	instrument::TransportState readTransport(int numSamples, double standaloneTempo, int selected, bool &linked);

	static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GrmMonolithAudioProcessor)
};
