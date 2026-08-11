#pragma once
#include <JuceHeader.h>
#include <atomic>

class XSideAudioProcessor final
    : public juce::AudioProcessor,
      private juce::AudioProcessorValueTreeState::Listener,
      private juce::MidiInputCallback,
      private juce::AsyncUpdater
{
public:
    XSideAudioProcessor();
    ~XSideAudioProcessor() override;

    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "X-Side"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::var getFactoryPresets() const { return factoryPresets; }
    void loadFactoryPreset(const juce::var&);
    juce::String getCurrentPresetName() const { return currentPresetName; }

    void storeLiveSlot(int slot);
    void recallLiveSlot(int slot);
    juce::String getLiveSlotName(int slot) const;
    bool liveSlotHasData(int slot) const;

    // Safe MIDI OUT only
    juce::StringArray getMidiOutNames() const;
    void setSelectedMidiOutIndex(int index) { selectedMidiOutIndex = index; }
    int getSelectedMidiOutIndex() const { return selectedMidiOutIndex; }

    juce::StringArray getMidiInNames() const;
    void setSelectedMidiInIndex(int index) { selectedMidiInIndex = index; }
    int getSelectedMidiInIndex() const { return selectedMidiInIndex; }

    bool connectMidiIn();
    void disconnectMidiIn();
    bool isMidiInConnected() const { return midiIn != nullptr; }
    juce::String getMidiInStatusText() const;

    bool connectMidiOut();
    void disconnectMidiOut();
    bool isMidiOutConnected() const { return midiOut != nullptr; }
    juce::String getMidiStatusText() const;
    juce::String getLastMidiError() const { return lastMidiError; }
    juce::String getLastMidiInMessageText() const { return lastMidiInMessageText; }
    int getCurrentDSPProgram() const { return currentDSPProgram.load(); }
    bool isWaitingForDSPSync() const { return waitingForDSPSync.load(); }

    void setMidiChannel(int channel) { midiChannel = juce::jlimit(1, 16, channel); }
    int getMidiChannel() const { return midiChannel; }

    void setUserPresetSlot(int slot) { userPresetSlot = juce::jlimit(1, 100, slot); }
    int getUserPresetSlot() const { return userPresetSlot; }

    void storeCurrentToDSPUserSlot();
    void recallDSPUserSlot();

    void saveCurrentToLocalUserSlot();
    bool recallLocalUserSlot(int slot);
    bool localUserSlotHasData(int slot) const;

    bool isEdited() const { return edited.load(); }
    void clearEdited() { edited.store(false); }

    void setPresetBrowserFilters(const juce::String& instrument,
                                 const juce::String& effectType,
                                 const juce::String& style,
                                 bool favouritesOnly);
    juce::String getPresetInstrumentFilter() const { return presetInstrumentFilter; }
    juce::String getPresetEffectFilter() const { return presetEffectFilter; }
    juce::String getPresetStyleFilter() const { return presetStyleFilter; }
    bool getPresetFavouritesOnly() const { return presetFavouritesOnly; }

    bool isPresetFavourite(int factoryIndex) const;
    void setPresetFavourite(int factoryIndex, bool favourite);

private:
    juce::var factoryPresets;
    juce::String currentPresetName { "DSP Capture" };
    juce::Array<juce::var> liveSlots;
    juce::Array<juce::var> userSlotSnapshots;

    std::unique_ptr<juce::MidiOutput> midiOut;
    juce::CriticalSection midiOutLock;

    std::unique_ptr<juce::MidiInput> midiIn;

    int selectedMidiOutIndex = -1;
    int selectedMidiInIndex = -1;
    int midiChannel = 1;
    int userPresetSlot = 1;
    juce::String lastMidiError;

    std::atomic<bool> suppressMidiOut { false };
    std::atomic<bool> edited { false };

    std::atomic<int> pendingCC20 { -1 };
    std::atomic<int> pendingCC21 { -1 };
    std::atomic<int> pendingCC22 { -1 };
    std::atomic<int> pendingCC23 { -1 };
    std::atomic<int> pendingCC24 { -1 };
    std::atomic<int> pendingCC25 { -1 };
    std::atomic<int> pendingCC26 { -1 };
    std::atomic<int> pendingCC27 { -1 };
    std::atomic<int> pendingCC29 { -1 };
    std::atomic<int> pendingCC30 { -1 };
    std::atomic<int> pendingProgram { -1 };

    std::atomic<int> currentDSPProgram { 1 };
    std::atomic<bool> waitingForDSPSync { false };

    juce::String lastMidiInMessageText { "NO MIDI IN DATA" };

    juce::String presetInstrumentFilter { "ALL" };
    juce::String presetEffectFilter { "ALL" };
    juce::String presetStyleFilter { "ALL" };
    bool presetFavouritesOnly = false;
    juce::Array<int> presetFavourites;

    juce::var snapshot() const;
    void applySnapshot(const juce::var&);

    void parameterChanged(const juce::String&, float) override;
    void sendCC(int cc, int value);

    void handleIncomingMidiMessage(
        juce::MidiInput* source,
        const juce::MidiMessage& message) override;

    void handleAsyncUpdate() override;
    void applyIncomingCC(const juce::String& parameterId, int rawValue);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(XSideAudioProcessor)
};
