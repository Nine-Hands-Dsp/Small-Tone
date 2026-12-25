#include "PluginProcessor.h"
#include "NineHandsFolder.h"
#include "PluginEditor.h"

using namespace juce;

//==============================================================================
const std::vector<FactoryPreset>& SmallToneProcessor::factoryPresets()
{
    // position du potard RATE (0 … 1) / switch DEPTH
    static const std::vector<FactoryPreset> p {
        { "Classic Deep",       0.330f, true  },   // ≈ 1.2 Hz, de référence
        { "Grunge Water",       0.389f, true  },   // ≈ 1.45 Hz, RATE à 11 h + DEPTH
        { "Slow Ocean",         0.020f, true  },   // ≈ 0.45 Hz, houle lente
        { "Seasick",            0.670f, true  },   // ≈ 3.5 Hz
        { "Rotary Fast",        0.900f, true  },   // ≈ 7 Hz, haut-parleur tournant
        { "Subtle Thickener",   0.110f, false },   // ≈ 0.6 Hz, doublage discret
        { "Shimmer Clean",      0.560f, false },   // ≈ 2.5 Hz
        { "Warble",             0.850f, false },   // ≈ 6 Hz, presque vibrato
        { "Bass Chorus",        0.270f, false },   // ≈ 1 Hz, léger pour la basse
    };
    return p;
}

//==============================================================================
AudioProcessorValueTreeState::ParameterLayout SmallToneProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "rate", 1 }, "Rate",
        NormalisableRange<float> (0.0f, 1.0f), 0.33f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        {
            return String (smalltone::Engine::rateHz (v), 2) + " Hz";
        })));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "depth", 1 }, "Depth Switch (DIN. / DEPTH)", true,
        AudioParameterBoolAttributes().withStringFromValueFunction ([] (bool v, int) { return v ? String ("DEPTH") : String ("DIN."); })));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "on", 1 }, "Footswitch", true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "sync", 1 }, "Rate Tempo Sync", false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "stereo", 1 }, "Stereo Spread", false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "noise", 1 }, "BBD Hiss", true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "ringlfo", 1 }, "Rate Ring Follows LFO", true));
    p.push_back (std::make_unique<AudioParameterInt>  (ParameterID { "midichan", 1 }, "MIDI Channel (0 = Omni)", 0, 16, 0));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "ccmomentary", 1 }, "Footswitch CC Momentary", false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "vintage", 1 }, "Vintage Voicing", false,
        AudioParameterBoolAttributes().withStringFromValueFunction ([] (bool v, int) { return v ? String ("Vintage") : String ("Reissue"); })));
    return { p.begin(), p.end() };
}

//==============================================================================
const SmallToneProcessor::LearnDef& SmallToneProcessor::learnDef (int i)
{
    static const LearnDef defs[numLearn] =
    {
        { "ccFoot",  "Bypass",   -1, 80 },   // à accrochage ou momentané (option du menu MIDI)
        { "ccRate",  "Rate",         -1, 81 },
        { "ccDepth", "Depth Switch", -1, 82 },   // >= 64 : DEPTH
        { "ccSync",  "Sync",         -1, 83 },   // >= 64 : synchro tempo (LED STATUS)
    };
    return defs[jlimit (0, numLearn - 1, i)];
}

void SmallToneProcessor::resetMidiMap()
{
    for (int i = 0; i < numLearn; ++i) ccMap[i].store (learnDef (i).defaultCC);
}

SmallToneProcessor::SmallToneProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  AudioChannelSet::stereo(), true)
                        .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SmallToneState", createLayout())
{
    pRate = apvts.getRawParameterValue ("rate");       pDepth = apvts.getRawParameterValue ("depth");
    pOn = apvts.getRawParameterValue ("on");           pSync = apvts.getRawParameterValue ("sync");
    pStereo = apvts.getRawParameterValue ("stereo");   pNoise = apvts.getRawParameterValue ("noise");
    pMidiChan = apvts.getRawParameterValue ("midichan");
    pMomentary = apvts.getRawParameterValue ("ccmomentary");
    pVintage = apvts.getRawParameterValue ("vintage");
    presetName = factoryPresets()[0].name;
    resetMidiMap();
    startTimerHz (60);
}

SmallToneProcessor::~SmallToneProcessor() { stopTimer(); }

bool SmallToneProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (out != AudioChannelSet::mono() && out != AudioChannelSet::stereo()) return false;
    return in == out || (in == AudioChannelSet::mono() && out == AudioChannelSet::stereo());
}

void SmallToneProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
}

//==============================================================================
String SmallToneProcessor::syncDivisionName (int i)
{
    static const char* n[] = { "2 BARS", "1 BAR", "1/2", "1/4.", "1/4", "1/4T", "1/8", "1/8T", "1/16" };
    return n[jlimit (0, numSyncDivisions - 1, i)];
}
double SmallToneProcessor::syncDivisionBeats (int i)
{
    static const double b[] = { 8.0, 4.0, 2.0, 1.5, 1.0, 2.0 / 3.0, 0.5, 1.0 / 3.0, 0.25 };
    return b[jlimit (0, numSyncDivisions - 1, i)];
}
int SmallToneProcessor::syncDivisionIndex (float r) { return jlimit (0, numSyncDivisions - 1, roundToInt (r * (numSyncDivisions - 1))); }

//==============================================================================
void SmallToneProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int inCh = getTotalNumInputChannels(), outCh = getTotalNumOutputChannels();
    for (int c = inCh; c < outCh; ++c) buffer.copyFrom (c, 0, buffer, 0, 0, n);   // mono -> stéréo

    // ---- MIDI : learn, CC, program change
    // Anti-gel v2 (NINE HANDS | DSP) : rien n'est envoyé à l'hôte d'ici (ni setValueNotifyingHost ni
    // triggerAsyncUpdate) ; les valeurs vont dans la file pending*, vidée par le timer du processeur.
    const int chan = (int) pMidiChan->load (std::memory_order_relaxed);
    const bool momentary = false;                   // footswitch MIDI : 127 = on / 0 = off (menu final)
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        if (chan != 0 && msg.getChannel() != chan) continue;
        if (msg.isController())
        {
            const int cc = msg.getControllerNumber(), v = msg.getControllerValue();
            const int lt = learnTarget.load();
            if (lt >= 0 && lt < numLearn && cc < 120)
            {
                for (int j = 0; j < numLearn; ++j)
                    if (j != lt && ccMap[j].load() == cc) ccMap[j].store (-1);   // numéro déjà pris : l'autre commande est désassignée
                ccMap[lt].store (cc);
                if (lt == 0) footCcWasHigh = v >= 64;
                if (lt == 1) { rateCcMin = v; rateCcMax = v; }
                lastLearned.store (lt); learnTarget.store (-1);
                continue;
            }
            if (cc == ccMap[0].load())
            {
                const bool high = v >= 64;
                if (momentary) { if (high && ! footCcWasHigh) pendingFootToggle.fetch_add (1); }
                else pendingFootSet.store (high ? 1 : 0);
                footCcWasHigh = high;
            }
            if (cc == ccMap[1].load())
            {
                // pedale d'expression : course apprise au fil de l'eau (0 et 100 % exacts meme si la pedale n'envoie que 2 a 116),
                // petites zones mortes aux butees
                rateCcMin = jmin (rateCcMin, v); rateCcMax = jmax (rateCcMax, v);
                float x = v / 127.0f;
                if (rateCcMax - rateCcMin >= 24) x = (float) (v - rateCcMin) / (float) (rateCcMax - rateCcMin);
                x = jlimit (0.0f, 1.0f, (x - 0.015f) / 0.97f);
                pendingRate.store (x);
            }
            if (cc == ccMap[2].load()) pendingDepth.store (v >= 64 ? 1 : 0);
            if (cc == ccMap[3].load()) pendingSync.store (v >= 64 ? 1 : 0);
        }
    }
    midi.clear();

    // ---- tempo
    double bpm = hostBpm.load();
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) bpm = *b;
    hostBpm.store (bpm);

    smalltone::Engine::Settings st;
    st.rate = getRate();
    st.deep = isDeep();
    st.on = isOn();
    st.stereoSpread = pStereo->load (std::memory_order_relaxed) > 0.5f;
    st.noise = pNoise->load (std::memory_order_relaxed) > 0.5f;
    st.vintage = pVintage->load (std::memory_order_relaxed) > 0.5f;
    if (pSync->load (std::memory_order_relaxed) > 0.5f)
    {
        const double beats = syncDivisionBeats (syncDivisionIndex ((float) st.rate));
        st.syncHz = jlimit (0.05, 20.0, bpm / 60.0 / beats);
        // transport en lecture : le LFO se cale sur la position du DAW (debut de chaque cycle sur le temps / la mesure)
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (pos->getIsPlaying())
                    if (auto ppq = pos->getPpqPosition())
                    {
                        const double cyc = *ppq / beats;
                        st.syncPhase = cyc - std::floor (cyc);
                    }
    }

    float* io[2] { buffer.getWritePointer (0), buffer.getWritePointer (jmin (1, outCh - 1)) };
    engine.process (io, jmin (2, outCh), n, st);

    lfoVisual.store ((float) engine.lfoNormalised());
    delayVisual.store ((float) engine.delayMs());
}

//==============================================================================
void SmallToneProcessor::setParam (const String& id, float plain)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (plain));
        p->endChangeGesture();
    }
}

void SmallToneProcessor::timerCallback()
{
    const float r = pendingRate.exchange (-1.0f);
    if (r >= 0.0f) setParam ("rate", r);
    const int d = pendingDepth.exchange (-1);
    if (d >= 0) setParam ("depth", (float) d);
    const int sy = pendingSync.exchange (-1);
    if (sy >= 0) setParam ("sync", (float) sy);
    const int fs = pendingFootSet.exchange (-1);
    if (fs >= 0) setParam ("on", (float) fs);
    const int ft = pendingFootToggle.exchange (0);
    if (ft % 2 == 1) setParam ("on", isOn() ? 0.0f : 1.0f);
    const int pg = pendingProgram.exchange (-1);
    if (pg >= 0 && pg < getNumPrograms()) setCurrentProgram (pg);
}

//==============================================================================
int SmallToneProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

const String SmallToneProcessor::getProgramName (int i)
{
    if (isPositiveAndBelow (i, (int) factoryPresets().size())) return factoryPresets()[(size_t) i].name;
    return {};
}

void SmallToneProcessor::setCurrentProgram (int i)
{
    if (! isPositiveAndBelow (i, (int) factoryPresets().size())) return;
    currentProgram = i;
    const auto& p = factoryPresets()[(size_t) i];
    applyPreset (p.rate, p.deep, p.name);
}

void SmallToneProcessor::applyPreset (float rate, bool deep, const String& name)
{
    setParam ("rate", rate);
    setParam ("depth", deep ? 1.0f : 0.0f);
    setParam ("on", 1.0f);
    presetName = name;
    presetCounter.fetch_add (1);
}

//==============================================================================
File SmallToneProcessor::userPresetFile()
{
    return File::getSpecialLocation (File::userApplicationDataDirectory)
             .getChildFile (nhd::folderName()).getChildFile ("Small Tone").getChildFile ("user_presets.xml");
}

static std::unique_ptr<XmlElement> readUserPresets()
{
    auto f = SmallToneProcessor::userPresetFile();
    if (f.existsAsFile())
        if (auto x = parseXML (f)) if (x->hasTagName ("SmallToneUserPresets")) return x;
    return std::make_unique<XmlElement> ("SmallToneUserPresets");
}

String SmallToneProcessor::userPresetName (int slot) const
{
    auto x = readUserPresets();
    for (auto* e : x->getChildIterator())
        if (e->getIntAttribute ("slot") == slot) return e->getStringAttribute ("name", "User " + String (slot));
    return {};
}

bool SmallToneProcessor::loadUserPreset (int slot)
{
    auto x = readUserPresets();
    for (auto* e : x->getChildIterator())
        if (e->getIntAttribute ("slot") == slot)
        {
            setParam ("vintage", e->getBoolAttribute ("vintage", pVintage->load() > 0.5f) ? 1.0f : 0.0f);
            applyPreset ((float) e->getDoubleAttribute ("rate", 0.33), e->getBoolAttribute ("deep", true),
                         e->getStringAttribute ("name", "User " + String (slot)));
            return true;
        }
    return false;
}

void SmallToneProcessor::saveUserPreset (int slot, const String& name)
{
    auto x = readUserPresets();
    for (int i = x->getNumChildElements(); --i >= 0;)
        if (x->getChildElement (i)->getIntAttribute ("slot") == slot) x->removeChildElement (x->getChildElement (i), true);
    auto* e = x->createNewChildElement ("Preset");
    e->setAttribute ("slot", slot);
    e->setAttribute ("name", name);
    e->setAttribute ("rate", (double) getRate());
    e->setAttribute ("deep", isDeep());
    e->setAttribute ("vintage", pVintage->load() > 0.5f);
    auto f = userPresetFile();
    f.getParentDirectory().createDirectory();
    x->writeTo (f);
    presetName = name;
}

//==============================================================================
void SmallToneProcessor::getStateInformation (MemoryBlock& dest)
{
    auto state = apvts.copyState();
    std::unique_ptr<XmlElement> xml (state.createXml());
    for (int i = 0; i < numLearn; ++i)
        xml->setAttribute (learnDef (i).key, ccMap[i].load());     // -1 = non assigné
    xml->setAttribute ("uiSize", uiSizeIdx.load());
    xml->setAttribute ("presetName", presetName);
    xml->setAttribute ("program", currentProgram);
    copyXmlToBinary (*xml, dest);
}

void SmallToneProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            bool untouchedFactory = true;     // ancien projet avec la table d'usine CC 80-83 jamais modifiée : on la vide
            for (int i = 0; i < numLearn; ++i)
            {
                ccMap[i].store (jlimit (-1, 127, xml->getIntAttribute (learnDef (i).key, learnDef (i).defaultCC)));
                if (ccMap[i].load() != learnDef (i).legacyCC) untouchedFactory = false;
            }
            if (untouchedFactory) resetMidiMap();
            {
                const int uh = xml->getIntAttribute ("uiHeight", 0);    // absent = taille par défaut choisie dans le menu
                uiHeight = uh > 0 ? jlimit (stui::heightDefault, stui::heightMax, uh) : 0;
                // taille du menu (v2.1.0) ; ancien projet : sa hauteur enregistree si c'est une des trois tailles du menu
                int idx = -1;
                const int hs[3] = { stui::heightDefault, stui::height75, stui::height100 };
                for (int i = 0; i < 3; ++i) if (uh > 0 && std::abs (uh - hs[i]) <= 2) idx = i;
                uiSizeIdx = jlimit (-1, 2, xml->getIntAttribute ("uiSize", idx));
                uiSizeIdx = -1;   // NINEHANDS_SIZE_SESSION : la fenetre rouvre a la taille par defaut du plugin (taille de l'instance gardee pendant la session seulement)
            }
            presetName = xml->getStringAttribute ("presetName");
            currentProgram = xml->getIntAttribute ("program", 0);
            apvts.replaceState (ValueTree::fromXml (*xml));
        }
    }
}

AudioProcessorEditor* SmallToneProcessor::createEditor() { return new SmallToneEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SmallToneProcessor(); }
