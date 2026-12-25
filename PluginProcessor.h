#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "SmallToneEngine.h"
#include "NineHandsPresets.h"
#include "NineHandsSize.h"

namespace stui
{
// pedale simple NINE HANDS | DSP (Echoflex, Holyverb, Screamer) : ouverture par defaut 493 px (« 60 % », = taille minimale),
// 75 % = 719 px, 100 % = 958 px, jusqu'a 150 %
constexpr int heightDefault = 493, height75 = 719, height100 = 958, heightMax = 1437;
}

struct FactoryPreset { const char* name; float rate; bool deep; };

class SmallToneProcessor : public juce::AudioProcessor,
                           private juce::Timer
{
public:
    SmallToneProcessor();
    ~SmallToneProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Small Tone"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.02; }

    // presets usine = programmes VST3 (menu déroulant de presets de la fenêtre du DAW)
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // ----- presets
    static const std::vector<FactoryPreset>& factoryPresets();
    std::atomic<int> currentPreset { 0 };    // 0.. usine, puis userIndex / editedIndex de NineHandsPresets.h
    std::atomic<int> presetCounter { 0 };    // incrémenté à chaque chargement de preset (la ligne d'état ne s'affiche pas)
    NineHandsPresets::Library presets { JucePlugin_Name, [this] (juce::XmlElement& x) { writePreset (x); }, [this] (const juce::XmlElement& x) { readPreset (x); },
                                        [this] { currentPreset = NineHandsPresets::userIndex; ++presetCounter; }, [] (NineHandsPresets::Library& l) { l.importSlots (l.appData().getChildFile ("Small Tone").getChildFile ("user_presets.xml")); } };
    void applyPreset (float rate, bool deep);
    void writePreset (juce::XmlElement&) const;        // presets du dossier choisi (NineHandsPresets.h)
    void readPreset (const juce::XmlElement&);

    // ----- MIDI
    // v1.2 MIDI Learn : toutes les commandes de la façade (0 footswitch, 1 rate, 2 depth, 3 sync / LED STATUS)
    // v1.3.1 : aucun CC assigné par défaut (MIDI Learn uniquement) ; legacyCC = ancienne table d'usine (CC 80 à 83),
    // seulement pour vider au chargement les anciens projets qui l'ont gardée telle quelle
    struct LearnDef { const char* key; const char* name; int defaultCC; int legacyCC; };
    static constexpr int numLearn = 4;
    static const LearnDef& learnDef (int i);
    std::atomic<int> ccMap[numLearn];         // numéro de CC de chaque commande, -1 = non assigné
    std::atomic<int> learnTarget { -1 };      // commande en attente d'un CC (-1 = pas de learn)
    std::atomic<int> lastLearned { -1 };      // pour l'affichage
    void resetMidiMap();                      // efface toutes les assignations
    NineHandsSize::OwnSize ownSize;          // taille choisie pour cette fenêtre, enregistrée avec le projet

    // ----- infos pour l'interface
    std::atomic<float> lfoVisual { 0.5f }, delayVisual { 4.0f };
    std::atomic<double> hostBpm { 120.0 };
    static juce::String syncDivisionName (int i);
    static double syncDivisionBeats (int i);
    static int syncDivisionIndex (float rate01);
    static constexpr int numSyncDivisions = 9;

    bool isOn() const     { return pOn->load (std::memory_order_relaxed) > 0.5f; }
    bool isDeep() const   { return pDepth->load (std::memory_order_relaxed) > 0.5f; }
    float getRate() const { return pRate->load (std::memory_order_relaxed); }

private:
    void timerCallback() override;      // anti-gel v2 : vide la file du MIDI (thread message, 60 Hz)

    // valeurs lues par le thread audio : pointeurs obtenus une fois dans le constructeur
    std::atomic<float>* pRate = nullptr, *pDepth = nullptr, *pOn = nullptr, *pSync = nullptr, *pStereo = nullptr,
                      * pNoise = nullptr, *pMidiChan = nullptr, *pMomentary = nullptr, *pVintage = nullptr;
    void setParam (const juce::String& id, float plainValue);

    smalltone::Engine engine;
    int currentProgram = 0;

    // changements venant du MIDI (thread audio) appliqués sur le thread de l'interface
    std::atomic<float> pendingRate { -1.0f };
    std::atomic<int> pendingDepth { -1 }, pendingFootToggle { 0 }, pendingFootSet { -1 }, pendingProgram { -1 }, pendingSync { -1 };
    bool footCcWasHigh = false;
    int rateCcMin = 128, rateCcMax = -1;        // course de la pedale d'expression apprise (Rate)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SmallToneProcessor)
};
