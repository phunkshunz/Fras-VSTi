#include "PluginProcessor.h"
#include "Licens.h"
#include "PluginEditor.h"

using namespace fr;

FrasProcessor::FrasProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "FRAS", createLayout())
{
#if FRAS_TEST_UNLOCKED
    licens::upplast().store (true);
#else
    if (! FrasProcessor::isDemo) licens::kontrollera(); // fullversionen: finns en giltig nyckel?
#endif
    midiEvents.reserve (1024);
    if (isDemo) applyPreset (demoPresets().front());
    startTimerHz (30); // hämtar scener som MIDI bett om
}

const std::vector<int>& FrasProcessor::demoPresets()
{
    static const std::vector<int> v = []
    {
        std::vector<int> out;
        const char* names[] = { "Femkantig funk", "Kugghjul", "Gadd-hack", "Presslinje", "Marmorkulor", "Runt kicken" };
        const auto& all = presets();
        for (auto* nm : names)
            for (int i = 0; i < (int) all.size(); ++i)
                if (juce::String::fromUTF8 (all[(size_t) i].name) == juce::String::fromUTF8 (nm)) { out.push_back (i); break; }
        if (out.empty()) out.push_back (0);
        return out;
    }();
    return v;
}

bool FrasProcessor::presetAllowed (int index)
{
    if (! isDemo) return true;
    const auto& d = demoPresets();
    return std::find (d.begin(), d.end(), index) != d.end();
}

bool FrasProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return layouts.getMainInputChannelSet() == out;
}

void FrasProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    monoBuf.assign ((size_t) juce::jmax (8192, samplesPerBlock * 2), 0.0f);
}

static float pv (const juce::AudioProcessorValueTreeState& s, const juce::String& id)
{
    return s.getRawParameterValue (id)->load();
}

Patch FrasProcessor::readPatch() const
{
    Patch p;
    for (int i = 0; i < kLanes; ++i)
    {
        auto& l = p.lane[(size_t) i];
        l.on = pv (apvts, lid (i, "on")) > 0.5f;
        l.fx = juce::jlimit (0, FxCount - 1, (int) pv (apvts, lid (i, "fx")));
        l.shape.sides = juce::jlimit (1, kMaxSides, (int) std::round (pv (apvts, lid (i, "sides"))));
        l.shape.rot = pv (apvts, lid (i, "rot"));
        l.shape.spin = pv (apvts, lid (i, "spin"));
        l.amt = pv (apvts, lid (i, "amt"));
        l.tone = pv (apvts, lid (i, "tone"));
        l.len = pv (apvts, lid (i, "len"));
        l.cond = juce::jlimit (0, geo::CondCount - 1, (int) pv (apvts, lid (i, "cond")));
        l.fx2mode = juce::jlimit (0, 3, (int) pv (apvts, lid (i, "fx2m")));
        l.fx2 = l.fx2mode > 0 ? juce::jlimit (0, FxCount - 1, (int) pv (apvts, lid (i, "fx2"))) : -1;
    }
    p.cycleBeats = taktBeats ((int) pv (apvts, "takt"));
    p.svang = pv (apvts, "svang");
    p.kaos = pv (apvts, "kaos");
    p.makro = pv (apvts, "makro");
    p.linjar = pv (apvts, "linjar") > 0.5f;
    p.loopLen = loopVarv ((int) pv (apvts, "loop"));
    p.dejavu = pv (apvts, "dejavu");
    p.fyll = pv (apvts, "fyll") > 0.5f;
    p.frasTakter = frasTakter ((int) pv (apvts, "frasfyll"));
    p.kickSparr = pv (apvts, "kspar") > 0.5f;
    p.pump = pv (apvts, "pump");
    p.mix = pv (apvts, "mix");
    p.outGain = juce::Decibels::decibelsToGain (pv (apvts, "ut"));
    p.basHz = basHz ((int) pv (apvts, "bas"));
    p.karaktar = juce::jlimit (0, 2, (int) pv (apvts, "karaktar"));
    p.tonart = (int) pv (apvts, "tonart") - 1;
    p.folj = foljAmt ((int) pv (apvts, "folj"));
    p.midiUt = ! isDemo && pv (apvts, "midiut") > 0.5f;
    p.stok = pv (apvts, "stok");
    p.svans = pv (apvts, "svans");
    p.langMul = langMul ((int) pv (apvts, "lang"));
    p.smet = pv (apvts, "smet");
    p.omkast = pv (apvts, "omkast");
    p.omkastStil = juce::jlimit (0, 3, (int) pv (apvts, "omkstil"));
    p.frasbygge = pv (apvts, "frasbygge");
    return p;
}

// MOTOR: BETONG:s motor berättar via NAV var i låten vi är. FRÄS lugnar sig i introt,
// stökar mer och mer i uppbyggnaden, låter effekterna klinga i breaket och går loss i droppet.
void FrasProcessor::foljMotorn (Patch& p, int n)
{
    const float amt = pv (apvts, "motor");
    if (! navReady.load (std::memory_order_relaxed) || amt <= 0.001f) { navMotor.active = false; return; }
    navMotor.update (nav, (int64_t) juce::Time::currentTimeMillis(), n / juce::jmax (1.0, getSampleRate()));
    if (! navMotor.active) return;
    const auto& m = navMotor;
    const float e = (m.energy - 0.5f) * amt;
    p.stok = juce::jlimit (0.0f, 1.0f, p.stok + 0.35f * e + 0.45f * amt * m.lift - 0.3f * amt * m.brk + 0.3f * amt * m.drop);
    p.makro = juce::jlimit (0.0f, 1.0f, p.makro + 0.25f * e + 0.3f * amt * m.lift + 0.2f * amt * m.drop);
    p.kaos = juce::jlimit (0.0f, 1.0f, p.kaos + 0.2f * amt * m.drop + 0.15f * amt * m.lift);
    p.svans = juce::jlimit (0.0f, 1.0f, p.svans + 0.6f * amt * m.brk + 0.25f * amt * m.lift);
    p.omkast = juce::jlimit (0.0f, 1.0f, p.omkast * (1.0f - m.brk * amt) + 0.3f * amt * m.drop);
    if (m.fas == mh::FasIntro) p.mix *= 1.0f - 0.5f * amt;
    if (m.lift > 0.85f) p.fyll = true;   // sista biten av lyftet: fyll
}

void FrasProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    // Ingen giltig nyckel: rakt igenom tills maskinen låses upp
    if (! FrasProcessor::isDemo && ! licens::upplast().load (std::memory_order_relaxed)) { for (int c = getTotalNumInputChannels(); c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, buffer.getNumSamples()); midi.clear(); return; }
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0) return;

    // Följer värdens tempo och position. Står transporten still snurrar FRÄS ändå, i eget tempo.
    double bpm = 120.0, ppq = freePpq; bool play = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto bb = pos->getBpm()) bpm = *bb;
            if (pos->getIsPlaying()) { play = true; if (auto q = pos->getPpqPosition()) ppq = *q; }
        }
    bpm = juce::jlimit (20.0, 400.0, bpm);
    playingLive.store (play);

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (R == nullptr)
    {
        if ((int) monoBuf.size() < n) return; // ska aldrig hända
        std::copy (L, L + n, monoBuf.begin()); R = monoBuf.data();
    }

    // MIDI till motorn, med sampelposition
    midiEvents.clear();
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (midiEvents.size() >= midiEvents.capacity()) break; // aldrig allokera i ljudtråden
        if (isDemo) break; // MIDI-gester finns i fullversionen
        if (m.isNoteOn()) midiEvents.push_back ({ meta.samplePosition, m.getNoteNumber(), m.getFloatVelocity(), true });
        else if (m.isNoteOff()) midiEvents.push_back ({ meta.samplePosition, m.getNoteNumber(), 0.0f, false });
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            for (int nn : { midi::Broms, midi::Rusa, midi::Frys, midi::Fyll, midi::Bakat, midi::Halva })
                if (midiEvents.size() < midiEvents.capacity()) midiEvents.push_back ({ meta.samplePosition, nn, 0.0f, false });
    }
    auto patch = readPatch();
    foljMotorn (patch, n);
    engine.process (patch, bpm, ppq, L, R, n, midiEvents.data(), (int) midiEvents.size());
    midi.clear();
    // MIDI UT: varje hugg som en not (C2 = form 1 ... D#2 = form 4) på kanal 1
    for (int k = 0; k < engine.midiOutN; ++k)
    {
        const auto& m = engine.midiOut[(size_t) k];
        midi.addEvent (m.on ? juce::MidiMessage::noteOn (1, m.note, (juce::uint8) m.vel) : juce::MidiMessage::noteOff (1, m.note), juce::jlimit (0, n - 1, m.offset));
    }

    if (buffer.getNumChannels() == 1)
        for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + R[i]);

    if (! play) freePpq += n * bpm / 60.0 / getSampleRate(); else freePpq = ppq;
}

void FrasProcessor::setParam (const juce::String& id, float realValue)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (realValue));
        p->endChangeGesture();
    }
}

void FrasProcessor::applyPreset (int index)
{
    const auto& all = presets();
    if (index < 0 || index >= (int) all.size() || ! presetAllowed (index)) return;
    const auto& pr = all[(size_t) index];
    for (int i = 0; i < kLanes; ++i)
    {
        const auto& l = pr.l[i];
        setParam (lid (i, "on"), l.on ? 1.0f : 0.0f);
        setParam (lid (i, "fx"), (float) l.fx);
        setParam (lid (i, "sides"), (float) l.sides);
        setParam (lid (i, "rot"), l.rotDeg / 360.0f);
        setParam (lid (i, "spin"), l.spin);
        setParam (lid (i, "amt"), l.amt);
        setParam (lid (i, "tone"), l.tone);
        setParam (lid (i, "len"), l.len);
        setParam (lid (i, "cond"), (float) l.cond);
        setParam (lid (i, "fx2m"), (float) pr.x[i].fx2mode);
        setParam (lid (i, "fx2"), (float) (pr.x[i].fx2 >= 0 ? pr.x[i].fx2 : FxStutt));
    }
    setParam ("bas", (float) pr.bas);
    setParam ("karaktar", (float) pr.karaktar);
    setParam ("folj", (float) pr.folj);
    setParam ("takt", (float) pr.takt);
    setParam ("svang", pr.svang);
    setParam ("kaos", pr.kaos);
    setParam ("makro", pr.makro);
    setParam ("linjar", pr.linjar ? 1.0f : 0.0f);
    setParam ("loop", (float) pr.loop);
    setParam ("dejavu", pr.dejavu);
    setParam ("frasfyll", (float) pr.fras);
    setParam ("kspar", pr.kspar ? 1.0f : 0.0f);
    setParam ("pump", pr.pump);
    setParam ("stok", pr.stok);
    setParam ("svans", pr.svans);
    setParam ("lang", (float) pr.lang);
    setParam ("smet", pr.smet);
    setParam ("omkast", pr.omkast);
    setParam ("omkstil", (float) pr.omkstil);
    setParam ("frasbygge", pr.bygg);
    currentPreset.store (index);
   #if FRAS_DEMO
    captureDemoLocks();
   #endif
}

#if FRAS_DEMO
void FrasProcessor::captureDemoLocks()
{
    juce::StringArray ids { "takt", "linjar", "loop", "dejavu", "frasfyll", "kspar", "pump", "bas", "karaktar", "tonart", "folj", "glid", "midiut" };
    for (int i = 0; i < kLanes; ++i)
        for (auto* x : { "fx", "sides", "rot", "spin", "tone", "len", "cond", "fx2m", "fx2" }) ids.add (lid (i, x));
    demoLocked.clear();
    for (const auto& id : ids)
        if (auto* v = apvts.getRawParameterValue (id)) demoLocked.push_back ({ id, v->load() });
}
#endif

void FrasProcessor::randomiseLane (int i)
{
    if (isDemo) return;
    auto& r = juce::Random::getSystemRandom();
    static const int goodSides[] = { 3, 4, 5, 5, 6, 7, 7, 8, 9, 11, 12, 16 };
    setParam (lid (i, "on"), 1.0f);
    setParam (lid (i, "fx"), (float) r.nextInt (FxCount));
    setParam (lid (i, "sides"), (float) goodSides[r.nextInt (12)]);
    // vridning i jämna steg ger mer groove än helt slumpad
    setParam (lid (i, "rot"), (float) r.nextInt (16) / 16.0f);
    setParam (lid (i, "spin"), r.nextFloat() < 0.6f ? 0.0f : (r.nextFloat() * 2.0f - 1.0f) * 0.6f);
    setParam (lid (i, "amt"), 0.5f + 0.45f * r.nextFloat());
    setParam (lid (i, "tone"), 0.15f + 0.75f * r.nextFloat());
    setParam (lid (i, "len"), 0.15f + 0.55f * r.nextFloat());
    // oftast ALLTID, ibland ett villkor som ger frasstruktur
    static const int conds[] = { 0, 0, 0, 0, 1, 2, 3, 6, 8, 9 };
    setParam (lid (i, "cond"), (float) conds[r.nextInt (10)]);
    // ibland en andra effekt på vissa hörn
    setParam (lid (i, "fx2m"), r.nextFloat() < 0.35f ? (float) (1 + r.nextInt (3)) : 0.0f);
    setParam (lid (i, "fx2"), (float) r.nextInt (FxCount));
    currentPreset.store (-1);
}

void FrasProcessor::randomiseAll()
{
    if (isDemo) return;
    auto& r = juce::Random::getSystemRandom();
    const int active = 2 + r.nextInt (3); // 2-4 former
    for (int i = 0; i < kLanes; ++i)
    {
        randomiseLane (i);
        if (i >= active) setParam (lid (i, "on"), 0.0f);
    }
    setParam ("svang", r.nextFloat() < 0.5f ? 0.0f : 0.2f + 0.4f * r.nextFloat());
    setParam ("kaos", r.nextFloat() * r.nextFloat() * 0.5f);
    setParam ("linjar", r.nextFloat() < 0.35f ? 1.0f : 0.0f);
    setParam ("loop", (float) (1 + r.nextInt (4)));
    setParam ("dejavu", r.nextFloat() < 0.3f ? 0.0f : 0.5f + 0.5f * r.nextFloat());
    setParam ("frasfyll", r.nextFloat() < 0.5f ? 0.0f : (float) (2 + r.nextInt (2)));
    setParam (lid (0, "cond"), 0.0f); // form 1 hugger alltid, så finns det en grund
    // 1.0: ibland längre hugg, svans och omkast
    setParam ("stok", 0.25f + 0.5f * r.nextFloat());
    setParam ("svans", r.nextFloat() < 0.5f ? 0.0f : 0.2f + 0.4f * r.nextFloat());
    setParam ("lang", r.nextFloat() < 0.6f ? 0.0f : (float) (1 + r.nextInt (2)));
    setParam ("smet", 0.5f * r.nextFloat());
    setParam ("omkast", r.nextFloat() < 0.6f ? 0.0f : 0.2f + 0.4f * r.nextFloat());
    setParam ("omkstil", (float) r.nextInt (4));
    setParam ("frasbygge", r.nextFloat() < 0.7f ? 0.0f : 0.5f + 0.5f * r.nextFloat());
    currentPreset.store (-1);
}

void FrasProcessor::storeScene (int i)
{
    if (isDemo) return;
    if (i < 0 || i >= kScenes) return;
    auto& sc = scenes[(size_t) i];
    sc.clear();
    for (auto* prm : getParameters())
        if (auto* ap = dynamic_cast<juce::AudioProcessorParameterWithID*> (prm))
            if (! sceneSkips (ap->paramID))
                sc.push_back ({ ap->paramID, ap->getValue() });
    currentScene.store (i);
}

void FrasProcessor::recallScene (int i)
{
    if (isDemo) return;
    if (! sceneStored (i)) return;
    const double beats = glidBeats ((int) pv (apvts, "glid"));
    glide.clear();
    for (const auto& [id, v] : scenes[(size_t) i])
        if (auto* prm = apvts.getParameter (id))
        {
            // SCENGLID: rattarna glider till scenen, val och knappar byts direkt
            if (beats > 0.0 && dynamic_cast<juce::AudioParameterFloat*> (prm) != nullptr && std::abs (prm->getValue() - v) > 1.0e-4f)
            {
                glide.push_back ({ id, prm->getValue(), v });
                continue;
            }
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (v);
            prm->endChangeGesture();
        }
    glideStart = engine.ppqLive.load();
    glideLen = beats;
    currentScene.store (i);
    currentPreset.store (-1);
}

void FrasProcessor::timerCallback()
{
    if (! navReady.load() && pv (apvts, "motor") > 0.001f && ++navTries < 3) navReady.store (nav.open());
   #if FRAS_DEMO
    // låsta parametrar (även automation från DAW:en) går tillbaka till läget
    for (const auto& [id, v] : demoLocked)
        if (auto* raw = apvts.getRawParameterValue (id); raw != nullptr && std::abs (raw->load() - v) > 1.0e-4f)
            setParam (id, v);
   #endif
    const int s = engine.pendingScene.exchange (-1);
    if (s >= 0) recallScene (s);

    // SCENGLID: följer takten (även när transporten står, eftersom FRÄS då snurrar i eget tempo)
    if (! glide.empty())
    {
        const double t = juce::jlimit (0.0, 1.0, (engine.ppqLive.load() - glideStart) / juce::jmax (0.001, glideLen));
        const float k = (float) (t * t * (3.0 - 2.0 * t));   // mjuk start och landning
        for (const auto& g : glide)
            if (auto* prm = apvts.getParameter (g.id)) prm->setValueNotifyingHost (g.from + (g.to - g.from) * k);
        if (t >= 1.0 || engine.ppqLive.load() < glideStart) glide.clear();
    }
}

void FrasProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset.load(), nullptr);
    // scenerna följer med i projektet
    juce::ValueTree sc ("SCENER");
    for (int i = 0; i < kScenes; ++i)
    {
        if (scenes[(size_t) i].empty()) continue;
        juce::ValueTree one ("SCEN");
        one.setProperty ("nr", i, nullptr);
        for (const auto& [id, v] : scenes[(size_t) i]) one.setProperty (id, v, nullptr);
        sc.appendChild (one, nullptr);
    }
    state.removeChild (state.getChildWithName ("SCENER"), nullptr);
    state.appendChild (sc, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void FrasProcessor::setStateInformation (const void* data, int size)
{
    if (isDemo) return; // demon sparar inget: den startar alltid på första läget
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto t = juce::ValueTree::fromXml (*xml);
            currentPreset.store ((int) t.getProperty ("preset", -1));
            for (auto& sc : scenes) sc.clear();
            if (auto sc = t.getChildWithName ("SCENER"); sc.isValid())
            {
                for (auto one : sc)
                {
                    const int nr = (int) one.getProperty ("nr", -1);
                    if (nr < 0 || nr >= kScenes) continue;
                    for (int k = 0; k < one.getNumProperties(); ++k)
                    {
                        const auto name = one.getPropertyName (k).toString();
                        if (name != "nr") scenes[(size_t) nr].push_back ({ name, (float) one.getProperty (name) });
                    }
                }
                t.removeChild (sc, nullptr);
            }
            apvts.replaceState (t);
        }
}

juce::AudioProcessorEditor* FrasProcessor::createEditor() { return new FrasEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FrasProcessor(); }
