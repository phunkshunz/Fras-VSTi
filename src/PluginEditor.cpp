#include "Tele.h"
#include "PluginEditor.h"
#include "Sprak.h"

using namespace ArmColours;
using namespace fr;
using juce::String;
using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

namespace
{
const juce::Colour yellow { 0xffb8901a };
const juce::Colour violet { 0xff7d58c4 };
const juce::Colour red { 0xffc8483a };

juce::Colour laneColour (int i)
{
    static const juce::Colour c[] = { sodium, cold, yellow, violet };
    return c[juce::jlimit (0, kLanes - 1, i)];
}

// Formens storlek i hjulet: form 1 ytterst
float laneRadius (int i) { static const float r[] = { 1.0f, 0.8f, 0.6f, 0.42f }; return r[juce::jlimit (0, 3, i)]; }


//==============================================================================
class DiceButton : public juce::Button
{
public:
    explicit DiceButton (const String& tip = {}, const String& text = {}) : juce::Button ("dice"), label (text) { setTooltip (tip); }
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        if (label.isNotEmpty())
        {
            g.setColour (down ? raised.brighter (0.15f) : (over ? raised.brighter (0.06f) : raised)); g.fillRoundedRectangle (r, 4.0f);
            g.setColour (over ? sodium : line2); g.drawRoundedRectangle (r, 4.0f, 1.0f);
            g.setColour (tema::screenInk); g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
            g.drawText (sprak::tr (label), r.withTrimmedLeft (r.getHeight()), juce::Justification::centred);
            r = r.removeFromLeft (r.getHeight()).reduced (4.0f);
        }
        const float s = juce::jmin (r.getWidth(), r.getHeight());
        auto d = juce::Rectangle<float> (s, s).withCentre (r.getCentre());
        g.setColour (down ? sodium.brighter (0.2f) : (over ? sodium : sodiumDk)); g.fillRoundedRectangle (d, s * 0.22f);
        g.setColour (tema::paperHi); const float pr = s * 0.09f;
        auto pip = [&] (float fx, float fy) { g.fillEllipse (d.getX() + d.getWidth() * fx - pr, d.getY() + d.getHeight() * fy - pr, pr * 2, pr * 2); };
        if (face % 2 == 1) pip (0.5f, 0.5f);
        if (face >= 2) { pip (0.27f, 0.27f); pip (0.73f, 0.73f); }
        if (face >= 4) { pip (0.73f, 0.27f); pip (0.27f, 0.73f); }
        if (face == 6) { pip (0.27f, 0.5f); pip (0.73f, 0.5f); }
    }
    void roll() { face = juce::Random::getSystemRandom().nextInt (6) + 1; repaint(); }
    int face = 5; String label;
};

//==============================================================================
// Blixtar: varje hugg tänder hörnet och lanens färg en kort stund
struct Flash
{
    std::array<int, kLanes> lastCount {};
    std::array<float, kLanes> glow {};
    std::array<int, kLanes> vertex {};

    void update (FrasProcessor& p, float dt)
    {
        for (int i = 0; i < kLanes; ++i)
        {
            const int c = p.engine.hitCount[(size_t) i].load();
            if (c != lastCount[(size_t) i]) { lastCount[(size_t) i] = c; glow[(size_t) i] = 1.0f; vertex[(size_t) i] = p.engine.hitVertex[(size_t) i].load(); }
            else glow[(size_t) i] = juce::jmax (0.0f, glow[(size_t) i] - dt * 5.0f);
        }
    }
};

//==============================================================================
// Hjulet: takten som en cirkel, formerna roterar, varje hörn är ett hugg.
class Wheel : public juce::Component
{
public:
    Wheel (FrasProcessor& p, Flash& f) : proc (p), flash (f) {}

    void paint (juce::Graphics& g) override
    {
        const auto patch = proc.readPatch();
        fillNow = proc.engine.fillLive.load();
        const auto gl = makeGlobal (patch, fillNow);
        const double cycles = proc.engine.cyclesLive.load();
        const double frac = cycles - std::floor (cycles);

        auto b = getLocalBounds().toFloat();
        const auto c = b.getCentre();
        const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 34.0f;

        // glöd i mitten
        g.setGradientFill (juce::ColourGradient (sodium.withAlpha (0.10f), c, ground.withAlpha (0.0f), c.translated (R, 0), true));
        g.fillEllipse (juce::Rectangle<float> (R * 2.2f, R * 2.2f).withCentre (c));

        // ringar och prickar
        g.setColour (line2);
        g.drawEllipse (juce::Rectangle<float> (R * 2, R * 2).withCentre (c), 1.2f);
        // kicken blinkar i ytterringen
        const float kick = proc.engine.kickLive.load();
        if (kick > 0.02f)
        {
            g.setColour (text.withAlpha (0.35f * kick));
            g.drawEllipse (juce::Rectangle<float> (R * 2 + 8, R * 2 + 8).withCentre (c), 1.0f + 3.0f * kick);
        }
        g.setColour (line);
        for (float k : { 0.8f, 0.6f, 0.42f }) g.drawEllipse (juce::Rectangle<float> (R * 2 * k, R * 2 * k).withCentre (c), 0.8f);
        for (int i = 0; i < 16; ++i)
        {
            const auto pt = polar (c, R + 14.0f, i / 16.0);
            g.setColour (i % 4 == 0 ? muted : line2);
            const float s = i % 4 == 0 ? 3.5f : 2.0f;
            g.fillEllipse (pt.x - s * 0.5f, pt.y - s * 0.5f, s, s);
        }
        // 1 2 3 4 runt hjulet
        g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
        g.setColour (muted);
        for (int i = 0; i < 4; ++i)
        {
            const auto pt = polar (c, R + 28.0f, i / 4.0);
            g.drawText (String (i + 1), juce::Rectangle<float> (24, 18).withCentre (pt), juce::Justification::centred);
        }

        // formerna, ytterst först
        for (int li = 0; li < kLanes; ++li)
        {
            const auto& lp = patch.lane[(size_t) li];
            if (! lp.on) continue;
            drawShape (g, li, lp, gl, cycles, c, R * laneRadius (li));
        }

        // spelhuvudet
        const auto ph = polar (c, R, frac);
        g.setColour (text.withAlpha (0.35f));
        g.drawLine ({ c, ph }, 1.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.55f), ph, juce::Colours::white.withAlpha (0.0f), ph.translated (22, 0), true));
        g.fillEllipse (juce::Rectangle<float> (44, 44).withCentre (ph));
        g.setColour (juce::Colours::white);
        g.fillEllipse (juce::Rectangle<float> (9, 9).withCentre (ph));

        // mitten: tempo och läge
        auto mid = juce::Rectangle<float> (150, 80).withCentre (c);
        g.setColour (tema::paperHi.withAlpha (0.85f));
        g.fillRoundedRectangle (mid.reduced (8, 6), 6.0f);
        g.setColour (text);
        g.setFont (juce::FontOptions (40.0f, juce::Font::bold).withHorizontalScale (0.9f));
        g.drawText (String (juce::roundToInt (proc.engine.bpmLive.load())), mid.withTrimmedBottom (20), juce::Justification::centred);
        g.setColour (muted);
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        String sub = "BPM  " + sprak::trU ("·") + "  " + sprak::tr (taktNames()[(int) proc.apvts.getRawParameterValue ("takt")->load()]).toUpperCase();
        if (patch.linjar) sub << "  " << sprak::trU ("·  LINJÄR");
        g.drawText (sprak::tr (sub), mid.withTrimmedTop (50).withTrimmedBottom (8), juce::Justification::centred);
        const int gst = proc.engine.gestureLive.load();
        if (gst >= 0)
        {
            const char* nm = gst == midi::Broms ? "BROMS" : gst == midi::Frys ? "FRYS" : u8"BAKÅT";
            auto badge = juce::Rectangle<float> (74, 18).withCentre ({ c.x, mid.getY() - 28 });
            g.setColour (cold); g.fillRoundedRectangle (badge, 4.0f);
            g.setColour (tema::paperHi); g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
            g.drawText (sprak::trU (nm), badge, juce::Justification::centred);
        }
        if (fillNow)
        {
            auto badge = juce::Rectangle<float> (58, 18).withCentre ({ c.x, mid.getY() - 6 });
            g.setColour (sodium); g.fillRoundedRectangle (badge, 4.0f);
            g.setColour (tema::paperHi); g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
            g.drawText (sprak::tr ("FYLL"), badge, juce::Justification::centred);
        }
        if (patch.loopLen > 0 && patch.dejavu > 0.0f)
        {
            g.setColour (violet.withAlpha (0.8f));
            g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
            g.drawText (sprak::trU ("DÉJÀ VU ") + String (juce::roundToInt (patch.dejavu * 100)) + "%  /  " + String (patch.loopLen) + " " + sprak::tr ("VARV"),
                        juce::Rectangle<float> (200, 14).withCentre ({ c.x, mid.getBottom() + 4 }), juce::Justification::centred);
        }

        if (! proc.playingLive.load())
        {
            g.setColour (muted);
            g.setFont (juce::FontOptions (10.5f));
            g.drawText (sprak::trU ("Fritt varv – starta transporten för synk"), b.removeFromBottom (14), juce::Justification::centred);
        }
    }

private:
    static juce::Point<float> polar (juce::Point<float> c, float r, double turns)
    {
        const double a = turns * juce::MathConstants<double>::twoPi - juce::MathConstants<double>::halfPi;
        return { c.x + r * (float) std::cos (a), c.y + r * (float) std::sin (a) };
    }

    void drawShape (juce::Graphics& g, int li, const LanePatch& lp, const geo::Global& gl, double cycles, juce::Point<float> c, float r)
    {
        const int N = juce::jlimit (1, kMaxSides, lp.shape.sides);
        const double u = geo::laneU (cycles, lp.shape) * N;
        const int64_t g0 = (int64_t) std::floor (u) + 1; // kommande hörn
        const auto col = laneColour (li);
        const float glow = flash.glow[(size_t) li];

        std::vector<juce::Point<float>> pts;
        std::vector<bool> skip;
        std::vector<int64_t> ids;
        for (int k = 0; k < N; ++k)
        {
            const int64_t gg = g0 + k;
            pts.push_back (polar (c, r, geo::vertexAngle (li, gg, lp.shape, gl, cycles)));
            skip.push_back (geo::skipped (li, gg, lp.shape, gl) || ! geo::condPass (lp.cond, gg, lp.shape, fillNow));
            ids.push_back (gg);
        }
        // sortera hörnen runt cirkeln så att formen ritas rätt
        std::vector<int> order ((size_t) N);
        for (int k = 0; k < N; ++k) order[(size_t) k] = k;
        std::sort (order.begin(), order.end(), [&] (int a, int b)
        {
            return geo::vertexAngle (li, ids[(size_t) a], lp.shape, gl, cycles) < geo::vertexAngle (li, ids[(size_t) b], lp.shape, gl, cycles);
        });

        if (N >= 2)
        {
            juce::Path path;
            for (int k = 0; k < N; ++k)
            {
                const auto p = pts[(size_t) order[(size_t) k]];
                if (k == 0) path.startNewSubPath (p); else path.lineTo (p);
            }
            if (N >= 3) path.closeSubPath();
            g.setColour (col.withAlpha (0.05f + 0.10f * glow));
            if (N >= 3) g.fillPath (path);
            g.setColour (col.withAlpha (0.55f + 0.45f * glow));
            g.strokePath (path, juce::PathStrokeType (1.6f + 1.4f * glow));
        }
        else
        {
            g.setColour (col.withAlpha (0.5f));
            g.drawLine ({ c, pts[0] }, 1.4f);
        }

        // hörnen. Det som just huggit glöder (det sista hörnet i föregående varv = g0 - 1).
        for (int k = 0; k < N; ++k)
        {
            const auto p = pts[(size_t) k];
            const float s = 7.0f;
            if (skip[(size_t) k])
            {
                g.setColour (col.withAlpha (0.6f));
                g.drawEllipse (juce::Rectangle<float> (s, s).withCentre (p), 1.2f);
            }
            else
            {
                g.setColour (col);
                g.fillEllipse (juce::Rectangle<float> (s, s).withCentre (p));
            }
        }
        if (glow > 0.01f)
        {
            const auto hp = polar (c, r, geo::vertexAngle (li, g0 - 1, lp.shape, gl, cycles));
            const float s = 10.0f + 26.0f * glow;
            g.setColour (col.withAlpha (0.5f * glow));
            g.drawEllipse (juce::Rectangle<float> (s, s).withCentre (hp), 2.0f);
            g.setColour (col.withAlpha (0.35f * glow));
            g.fillEllipse (juce::Rectangle<float> (s * 0.5f, s * 0.5f).withCentre (hp));
        }
    }

    FrasProcessor& proc;
    Flash& flash;
    bool fillNow = false;
};

//==============================================================================
// Remsan under hjulet: varje forms hugg på en linje, som ett trumprogram. 32 rutor per varv.
class Strip : public juce::Component
{
public:
    Strip (FrasProcessor& p, Flash& f) : proc (p), flash (f) {}

    void paint (juce::Graphics& g) override
    {
        const auto patch = proc.readPatch();
        const bool fill = proc.engine.fillLive.load();
        const auto gl = makeGlobal (patch, fill);
        const double cycles = proc.engine.cyclesLive.load();
        const double base = std::floor (cycles);
        constexpr int cells = 32;

        auto r = getLocalBounds().toFloat();
        const float labelW = 64.0f;
        const float rowH = r.getHeight() / (kLanes + 1);
        const float cw = (r.getWidth() - labelW) / cells;

        for (int li = 0; li < kLanes; ++li)
        {
            const auto& lp = patch.lane[(size_t) li];
            auto row = juce::Rectangle<float> (r.getX(), r.getY() + li * rowH, r.getWidth(), rowH);
            const auto col = laneColour (li);
            g.setColour (lp.on ? col : muted.withAlpha (0.5f));
            g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
            g.drawText (sprak::tr (fxNames()[lp.fx]), row.withWidth (labelW), juce::Justification::centredLeft);

            // vilka rutor får ett hugg i detta varv?
            std::array<bool, cells> on {};
            std::array<bool, cells> sk {};
            if (lp.on)
            {
                const int N = juce::jlimit (1, kMaxSides, lp.shape.sides);
                const double u0 = geo::laneU (base, lp.shape) * N, u1 = geo::laneU (base + 1.0, lp.shape) * N;
                for (int64_t gg = (int64_t) std::floor (u0) - 1; gg <= (int64_t) std::floor (u1) + 1; ++gg)
                {
                    const double t = geo::hitPos (li, gg, lp.shape, gl);
                    if (t < u0 || t >= u1) continue;
                    const int cell = juce::jlimit (0, cells - 1, (int) ((t - u0) / (u1 - u0) * cells));
                    bool blocked = geo::skipped (li, gg, lp.shape, gl) || ! geo::condPass (lp.cond, gg, lp.shape, fill);
                    if (patch.kickSparr)
                    {
                        // samma regel som i motorn: inga hugg där kicken brukar slå
                        const double pos = (base + (t - u0) / (u1 - u0)) * patch.cycleBeats * 4.0;
                        const double rr = std::round (pos);
                        if (proc.engine.kickMapLive[(size_t) geo::mod ((int64_t) rr, 16)].load() > 0.45f && std::abs (pos - rr) < 0.3) blocked = true;
                    }
                    if (blocked) sk[(size_t) cell] = true; else on[(size_t) cell] = true;
                }
            }
            for (int k = 0; k < cells; ++k)
            {
                auto cell = juce::Rectangle<float> (r.getX() + labelW + k * cw, row.getY(), cw, rowH).reduced (2.0f, rowH * 0.28f);
                if (on[(size_t) k])
                {
                    g.setColour (col.withAlpha (0.85f));
                    g.fillRoundedRectangle (cell, 2.5f);
                }
                else if (sk[(size_t) k])
                {
                    g.setColour (col.withAlpha (0.5f));
                    g.drawRoundedRectangle (cell, 2.5f, 1.0f);
                }
                else
                {
                    g.setColour (k % 8 == 0 ? muted : line2);
                    g.fillEllipse (juce::Rectangle<float> (2.5f, 2.5f).withCentre (cell.getCentre()));
                }
            }
        }
        // KICK-raden: var FRÄS har hört kicken slå (en takt, sextondelar)
        {
            auto row = juce::Rectangle<float> (r.getX(), r.getY() + kLanes * rowH, r.getWidth(), rowH);
            g.setColour (patch.kickSparr ? text : muted);
            g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
            g.drawText (sprak::tr ("KICK"), row.withWidth (labelW), juce::Justification::centredLeft);
            const double barsPerCycle = patch.cycleBeats / 4.0;
            const int binsShown = juce::jlimit (8, 32, (int) (16 * barsPerCycle));
            const float bw = (r.getWidth() - labelW) / (float) binsShown;
            for (int k = 0; k < binsShown; ++k)
            {
                const float v = proc.engine.kickMapLive[(size_t) (k % 16)].load();
                auto cell = juce::Rectangle<float> (r.getX() + labelW + k * bw, row.getY(), bw, rowH).reduced (2.0f, rowH * 0.28f);
                if (v > 0.1f)
                {
                    g.setColour (text.withAlpha (0.15f + 0.7f * v));
                    g.fillRoundedRectangle (cell, 2.5f);
                }
                else
                {
                    g.setColour (line2);
                    g.fillEllipse (juce::Rectangle<float> (2.5f, 2.5f).withCentre (cell.getCentre()));
                }
            }
        }

        // spelhuvud
        const float x = r.getX() + labelW + (float) (cycles - base) * (r.getWidth() - labelW);
        g.setColour (text.withAlpha (0.6f));
        g.drawLine (x, r.getY(), x, r.getBottom(), 1.2f);
    }

private:
    FrasProcessor& proc;
    Flash& flash;
};

//==============================================================================
// En form: på/av, effekt, tärning och sex rattar.
class LanePanel : public juce::Component
{
public:
    LanePanel (FrasProcessor& p, int laneIndex) : proc (p), li (laneIndex)
    {
        const auto col = laneColour (li);
        onBtn.setButtonText (sprak::tr ("FORM") + " " + String (li + 1));
        onBtn.setClickingTogglesState (true);
        onBtn.setColour (juce::TextButton::buttonOnColourId, col);
        onAtt = std::make_unique<ButtonAtt> (proc.apvts, lid (li, "on"), onBtn);
        addAndMakeVisible (onBtn);

        fx.addItemList (fxNames(), 1);
        fx.setColour (juce::ComboBox::arrowColourId, col);
        fxAtt = std::make_unique<ComboAtt> (proc.apvts, lid (li, "fx"), fx);
        fx.onChange = [this] { fx.setTooltip (sprak::tr (fxHelp()[juce::jlimit (0, FxCount - 1, fx.getSelectedItemIndex())])); repaint(); };
        addAndMakeVisible (fx);

        cond.addItemList (condNames(), 1);
        cond.setColour (juce::ComboBox::arrowColourId, col);
        condAtt = std::make_unique<ComboAtt> (proc.apvts, lid (li, "cond"), cond);
        cond.onChange = [this] { cond.setTooltip (sprak::tr (condHelp()[juce::jlimit (0, geo::CondCount - 1, cond.getSelectedItemIndex())])); repaint(); };
        cond.setTooltip (sprak::trU ("Villkor: när formen får hugga"));
        addAndMakeVisible (cond);

        // EFFEKT PER HÖRN: en andra effekt på vissa hörn
        fx2m.addItemList (fx2ModeNames(), 1);
        fx2m.setColour (juce::ComboBox::arrowColourId, col);
        fx2mAtt = std::make_unique<ComboAtt> (proc.apvts, lid (li, "fx2m"), fx2m);
        fx2m.setTooltip (sprak::trU ("Effekt per hörn: vilka hörn som hugger med effekt 2 i stället"));
        fx2m.onChange = [this] { fx2.setEnabled (fx2m.getSelectedItemIndex() > 0); repaint(); };
        addAndMakeVisible (fx2m);
        fx2.addItemList (fxNames(), 1);
        fx2.setColour (juce::ComboBox::arrowColourId, col);
        fx2Att = std::make_unique<ComboAtt> (proc.apvts, lid (li, "fx2"), fx2);
        fx2.setTooltip (sprak::trU ("Effekt 2: används på hörnen som HÖRN-valet pekar ut"));
        fx2.setEnabled (fx2m.getSelectedItemIndex() > 0);
        addAndMakeVisible (fx2);

        dice.onClick = [this] { dice.roll(); proc.randomiseLane (li); };
        addAndMakeVisible (dice);

        const char* ids[] = { "sides", "rot", "spin", "amt", "tone", "len" };
        const char* names[] = { u8"HÖRN", "VRID", "SNURR", "DJUP", "TON", u8"LÄNGD" };
        for (int k = 0; k < 6; ++k)
        {
            knobs[(size_t) k].attach (proc.apvts, lid (li, ids[k]), sprak::trU (names[k]));
            knobs[(size_t) k].setAccent (col);
            knobs[(size_t) k].sida = true;   // kompakt: ratt till vänster, text till höger
            addAndMakeVisible (knobs[(size_t) k]);
        }
        knobs[0].slider.setTooltip (sprak::trU ("Antal hörn = antal hugg per varv"));
        knobs[1].slider.setTooltip (sprak::trU ("Vrider formen: flyttar alla hugg"));
        knobs[2].slider.setTooltip (sprak::trU ("Formen snurrar av sig själv. Plus medsols, minus motsols"));
        knobs[3].slider.setTooltip (sprak::trU ("Hur hårt effekten hugger"));
        knobs[4].slider.setTooltip (sprak::trU ("Effektens färg: cutoff, bitens längd, tonhöjd eller krossgrad"));
        knobs[5].slider.setTooltip (sprak::trU ("Hur länge hugget håller, som del av avståndet till nästa hörn"));
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (panel);
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (line);
        g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
        // färgkant till vänster
        g.setColour (laneColour (li).withAlpha (proc.apvts.getRawParameterValue (lid (li, "on"))->load() > 0.5f ? 0.9f : 0.25f));
        g.fillRoundedRectangle (r.removeFromLeft (4.0f).reduced (0, 6), 2.0f);

        g.setColour (muted);
        g.setFont (juce::FontOptions (10.5f));
        const int fxi = juce::jlimit (0, FxCount - 1, fx.getSelectedItemIndex());
        const int ci = juce::jlimit (0, geo::CondCount - 1, cond.getSelectedItemIndex());
        if (! helpArea.isEmpty()) g.drawFittedText (sprak::tr (ci > 0 ? condHelp()[ci] : fxHelp()[fxi]), helpArea, juce::Justification::centredLeft, 2, 0.9f);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (12, 8);
        auto top = r.removeFromTop (26);
        onBtn.setBounds (top.removeFromLeft (84));
        top.removeFromLeft (8);
        fx.setBounds (top.removeFromLeft (112));
        top.removeFromLeft (6);
        cond.setBounds (top.removeFromLeft (88));
        dice.setBounds (top.removeFromRight (26));
        top.removeFromRight (6);
        top.removeFromLeft (6);
        fx2m.setBounds (top.removeFromLeft (juce::jmin (118, top.getWidth() / 2)));
        top.removeFromLeft (4);
        fx2.setBounds (top);
        helpArea = {};
        r.removeFromTop (6);
        const int w = r.getWidth() / 6;
        for (auto& k : knobs) k.setBounds (r.removeFromLeft (w).withSizeKeepingCentre (w, juce::jmin (44, r.getHeight())));
    }

    // DEMO: allt utom FORM på/av och DJUP låses
    void lockForDemo (std::vector<juce::Component*>& locked)
    {
        locked.push_back (&fx); locked.push_back (&cond); locked.push_back (&dice); locked.push_back (&fx2m); locked.push_back (&fx2);
        for (int k : { 0, 1, 2, 4, 5 }) locked.push_back (&knobs[(size_t) k]);
    }

private:
    FrasProcessor& proc;
    int li;
    juce::TextButton onBtn;
    juce::ComboBox fx, cond, fx2m, fx2;
    DiceButton dice { sprak::trU ("Slumpa den här formen") };
    std::array<Knob, 6> knobs;
    std::unique_ptr<ButtonAtt> onAtt;
    std::unique_ptr<ComboAtt> fxAtt, condAtt, fx2mAtt, fx2Att;
    juce::Rectangle<int> helpArea;
};
} // namespace

//==============================================================================
class FrasContent : public juce::Component, private juce::Timer
{
public:
    explicit FrasContent (FrasProcessor& p) : proc (p), wheel (p, flash), strip (p, flash)
    {
        addAndMakeVisible (wheel);
        addAndMakeVisible (strip);
        for (int i = 0; i < kLanes; ++i) { lanes[(size_t) i] = std::make_unique<LanePanel> (p, i); addAndMakeVisible (*lanes[(size_t) i]); }

        // presets, grupperade per kategori
        refreshPresetBox();
        presetBox.onChange = [this]
        {
            const int id = presetBox.getSelectedId();
            if (id > 0) proc.applyPreset (id - 1);
        };
        presetBox.setTextWhenNothingSelected (sprak::trU ("Eget läge"));
        addAndMakeVisible (presetBox);

        prev.setButtonText ("<"); next.setButtonText (">");
        prev.onClick = [this] { step (-1); };
        next.onClick = [this] { step (1); };
        addAndMakeVisible (prev); addAndMakeVisible (next);

        allt.onClick = [this] { allt.roll(); proc.randomiseAll(); presetBox.setSelectedId (0, juce::dontSendNotification); };
        addAndMakeVisible (allt);

        mix.attach (proc.apvts, "mix", "MIX");
        ut.attach (proc.apvts, "ut", "UT");
        for (auto* k : { &svang, &kaos, &dejavu, &pump }) k->sida = true;   // kompakt: större rattar med text bredvid
        svang.attach (proc.apvts, "svang", sprak::trU ("SVÄNG"));
        kaos.attach (proc.apvts, "kaos", "KAOS");
        makro.attach (proc.apvts, "makro", "MAKRO");
        svang.setAccent (yellow); kaos.setAccent (violet);
        svang.slider.setTooltip (sprak::trU ("Släpar vartannat hugg: funk och ghost-känsla"));
        kaos.slider.setTooltip (sprak::trU ("Hörnen hoppar lite och hugg faller bort, nytt varje varv"));
        makro.slider.setTooltip (sprak::trU ("En ratt för allt: från lugn fyrkant till fullt fräs-kaos"));
        dejavu.attach (proc.apvts, "dejavu", sprak::trU ("DÉJÀ VU"));
        pump.attach (proc.apvts, "pump", "PUMP");
        dejavu.setAccent (violet); pump.setAccent (concrete);
        dejavu.slider.setTooltip (sprak::trU ("Låser kaoset i en loop. 100 % = samma stök varje loop, 0 % = nytt varje varv"));
        pump.slider.setTooltip (sprak::trU ("Kicken trycker undan effekten och går igenom torr"));
        for (auto* k : { &mix, &ut, &svang, &kaos, &makro, &dejavu, &pump }) addAndMakeVisible (*k);

        // 1.0: STÖK-panelen — stöka roligare, inte bara glitchigt
        {
            struct K { Knob* k; const char* id; const char* name; juce::Colour c; const char* tip; };
            const K ks[] = {
                { &stok, "stok", "STÖK", sodium, "Under mitten: färre och längre hugg som hinner låta. Över mitten: mer kaos och kortare hugg" },
                { &svans, "svans", "SVANS", cold, "Effekterna klingar ut i ett mörkt eko efter hugget, i stället för att klippas av" },
                { &smet, "smet", "MJUK", concrete, "Mjukare kanter: huggen tonar in och ut i stället för att klippa" },
                { &omkast, "omkast", "OMKAST", violet, "Byter ut sextondelar mot andra ur takten, i takt. Som en remix av loopen" },
                { &frasbygge, "frasbygge", "BYGG", yellow, "Frasbygge: lugnt i början av frasen, mer och mer stök fram till slutet" },
                { &motorK, "motor", "MOTOR", sodium, "Följer motorn i BETONG (NAV): lugnt i introt, mer stök i uppbyggnaden, svans i breaket och fullt ös i droppet. 0 = av" },
            };
            for (const auto& k : ks)
            {
                k.k->sida = false;   // namnet under ratten, så att alla sex får plats
                k.k->attach (proc.apvts, k.id, sprak::trU (k.name));
                k.k->setAccent (k.c);
                k.k->slider.setTooltip (sprak::trU (k.tip));
                addAndMakeVisible (*k.k);
            }
            langBox.addItemList (langNames(), 1);
            langBox.setTooltip (sprak::trU ("Långa hugg: huggen blir 2, 4 eller 8 gånger längre och får klinga klart"));
            valAtt.push_back (std::make_unique<ComboAtt> (proc.apvts, "lang", langBox));
            omkBox.addItemList (omkastNames(), 1);
            omkBox.setColour (juce::ComboBox::arrowColourId, violet);
            omkBox.setTooltip (sprak::trU ("Omkast: BYT = grannar byter plats, EKO = en sextondel upprepas, HOPP = inom samma slag, SLUMP = var som helst"));
            valAtt.push_back (std::make_unique<ComboAtt> (proc.apvts, "omkstil", omkBox));
            addAndMakeVisible (langBox); addAndMakeVisible (omkBox);
        }

        loop.addItemList (loopNames(), 1);
        loopAtt = std::make_unique<ComboAtt> (proc.apvts, "loop", loop);
        loop.setTooltip (sprak::trU ("Hur många varv DÉJÀ VU-loopen är"));
        loop.setColour (juce::ComboBox::arrowColourId, violet);
        addAndMakeVisible (loop);

        fras.addItemList (frasNames(), 1);
        frasAtt = std::make_unique<ComboAtt> (proc.apvts, "frasfyll", fras);
        fras.setTooltip (sprak::trU ("Slår på FYLL automatiskt sista takten i varje fras"));
        addAndMakeVisible (fras);

        fyll.setButtonText ("FYLL");
        fyll.setClickingTogglesState (true);
        fyll.setTooltip (sprak::trU ("Fyll: mer kaos, och former med villkor FYLL hugger. Mappa till en MIDI-knapp för live"));
        fyllAtt = std::make_unique<ButtonAtt> (proc.apvts, "fyll", fyll);
        addAndMakeVisible (fyll);

        kspar.setButtonText (sprak::trU ("KICK-SPÄRR"));
        kspar.setClickingTogglesState (true);
        kspar.setColour (juce::TextButton::buttonOnColourId, concrete);
        kspar.setTooltip (sprak::trU ("Inga hugg där kicken slår. FRÄS lär sig var kicken ligger (KICK-raden i remsan)"));
        ksparAtt = std::make_unique<ButtonAtt> (proc.apvts, "kspar", kspar);
        addAndMakeVisible (kspar);

        takt.addItemList (taktNames(), 1);
        taktAtt = std::make_unique<ComboAtt> (proc.apvts, "takt", takt);
        takt.setTooltip (sprak::trU ("Hur lång tid ett varv runt hjulet tar"));
        addAndMakeVisible (takt);

        linjar.setButtonText (sprak::trU ("LINJÄR"));
        linjar.setClickingTogglesState (true);
        linjar.setTooltip (sprak::trU ("Ett hugg åt gången. Nytt hugg tystar de andra, som linjärt trumspel"));
        linjarAtt = std::make_unique<ButtonAtt> (proc.apvts, "linjar", linjar);
        addAndMakeVisible (linjar);

        // 0.5: bas-skydd, karaktär, tonart, följ, scenglid och MIDI ut
        struct Val { juce::ComboBox* box; const char* id; const juce::StringArray* names; const char* tip; };
        const Val vals[] = {
            { &basBox, "bas", &basNames(), "Bas-skydd: allt under frekvensen går orört förbi effekterna, i mono. Kick och sub står tajta" },
            { &karBox, "karaktar", &karaktarNames(), "Filterkaraktär för POP och SKÄR. REN = rent, FET = varmt och runt, ARG = skrikig resonans" },
            { &tonBox, "tonart", &tonartNames(), "KAM och RING stäms i tonarten (naturlig moll). En hållen MIDI-ton från C4 och uppåt väljer tonart live" },
            { &foljBox, "folj", &foljNames(), "Följ: huggen slår hårdare där ljudet slår och svagare i dalarna. FULL hugger inte alls i tystnad" },
            { &glidBox, "glid", &glidNames(), "Scenbyte: direkt, eller låt rattarna glida över till den nya scenen under 1, 2 eller 4 takter" },
        };
        for (const auto& v : vals)
        {
            v.box->addItemList (*v.names, 1);
            v.box->setTooltip (sprak::trU (v.tip));
            valAtt.push_back (std::make_unique<ComboAtt> (proc.apvts, v.id, *v.box));
            addAndMakeVisible (*v.box);
        }
        basBox.setColour (juce::ComboBox::arrowColourId, concrete);
        midiUt.setButtonText ("MIDI UT");
        midiUt.setClickingTogglesState (true);
        midiUt.setColour (juce::TextButton::buttonOnColourId, violet);
        midiUt.setTooltip (sprak::trU ("Varje hugg skickas ut som en MIDI-not på kanal 1: C2 = form 1, C#2 = form 2, D2 = form 3, D#2 = form 4"));
        midiUtAtt = std::make_unique<ButtonAtt> (proc.apvts, "midiut", midiUt);
        addAndMakeVisible (midiUt);

        for (int i = 0; i < FrasProcessor::kScenes; ++i)
        {
            auto& b = sceneBtn[(size_t) i];
            b.setButtonText (String (i + 1));
            b.setTooltip (sprak::trU ("Scen ") + String (i + 1) + sprak::trU (": klicka för att hämta. Tryck SPARA först för att spara hit. MIDI: ")
                          + juce::MidiMessage::getMidiNoteName (midi::Scen1 + i, true, true, 3));
            b.onClick = [this, i]
            {
                if (spara.getToggleState()) { proc.storeScene (i); spara.setToggleState (false, juce::dontSendNotification); }
                else proc.recallScene (i);
                refreshScenes();
            };
            addAndMakeVisible (b);
        }
        spara.setButtonText ("SPARA");
        spara.setClickingTogglesState (true);
        spara.setColour (juce::TextButton::buttonOnColourId, red);
        spara.setTooltip (sprak::trU ("Tryck SPARA och sedan en siffra för att spara läget som en scen"));
        addAndMakeVisible (spara);
        refreshScenes();

        about = std::make_unique<AboutOverlay> (sprak::trU ("FRÄS"), sprak::trU ("geometrisk filtermaskin"));
        addChildComponent (*about);

        if (FrasProcessor::isDemo) setupDemo();

        startTimerHz (40);
    }

    void paint (juce::Graphics& g) override
    {
        tele::chassis(g,getWidth(),getHeight());
        tele::enamel (g, { 4.0f, 3.0f, (float) getWidth() - 8.0f, 54.0f });   // krämvit rubrikpanel
        // toppen
        auto top = getLocalBounds().removeFromTop (60).reduced (18, 8);
        g.setColour (sodium);
        g.setFont (juce::FontOptions (40.0f, juce::Font::bold).withHorizontalScale (0.82f));
        tele::plaque(g,(top.removeFromLeft (110)).toFloat().reduced(1),sprak::trU ("FRÄS"));
        g.setColour (muted);
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        auto sub = top.removeFromLeft (190);
        if (FrasProcessor::isDemo) g.setColour (sodium);
        g.drawText (FrasProcessor::isDemo ? sprak::trU ("DEMO · MASKINHALLEN") : sprak::tr ("MASKINHALLEN"), sub.removeFromTop (sub.getHeight() / 2), juce::Justification::bottomLeft);
        g.setColour (muted);
        g.setFont (juce::FontOptions (10.0f));
        #if defined (JucePlugin_VersionString)
        g.drawText (sprak::trU ("geometrisk filtermaskin") + juce::String (" / v") + JucePlugin_VersionString, sub, juce::Justification::topLeft);
       #else
        g.drawText (sprak::trU ("geometrisk filtermaskin") + juce::String (" / v1.2.2"), sub, juce::Justification::topLeft);
       #endif

        // ram runt hjulet och remsan
        drawPanel (g, wheelArea, "");
        drawPanel (g, sceneArea, "");
        g.setColour (muted);
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.drawText (sprak::tr ("SCENER"), sceneArea.reduced (12, 0), juce::Justification::centredLeft);
        drawPanel (g, stripArea, "");
        drawPanel (g, stokArea, "");
        g.setColour (muted);
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.drawText (sprak::trU ("STÖK"), stokArea.reduced (12, 8).removeFromTop (24), juce::Justification::centredLeft);
        drawPanel (g, globalArea, "");
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop (60).reduced (18, 14);
        logoArea = juce::Rectangle<int> (18, 8, 300, 44);
        top.removeFromLeft (310);
        top.removeFromRight (190); // MIX och UT
        allt.setBounds (top.removeFromRight (90));
        if (FrasProcessor::isDemo) buyBtn.setBounds (allt.getBounds().withLeft (allt.getX() - 70));
        if (FrasProcessor::isDemo) top.removeFromRight (70);
        top.removeFromRight (12);
        next.setBounds (top.removeFromRight (30));
        top.removeFromRight (4);
        presetBox.setBounds (top.removeFromRight (FrasProcessor::isDemo ? 170 : 240));
        top.removeFromRight (4);
        prev.setBounds (top.removeFromRight (30));
        // mix och ut uppe till höger
        auto mu = getLocalBounds().removeFromTop (62).removeFromRight (196).reduced (10, 4);
        ut.setBounds (mu.removeFromRight (80));
        mix.setBounds (mu.removeFromRight (80));

        r.reduce (16, 0);
        r.removeFromBottom (14);
        auto left = r.removeFromLeft (470);   // kompakt (förut 540)
        r.removeFromLeft (14);

        sceneArea = left.removeFromTop (36);
        {
            auto sa = sceneArea.reduced (8, 5);
            sa.removeFromLeft (62);
            spara.setBounds (sa.removeFromRight (70));
            sa.removeFromRight (10);
            const int bw = sa.getWidth() / FrasProcessor::kScenes;
            for (auto& b : sceneBtn) b.setBounds (sa.removeFromLeft (bw).reduced (2, 0));
        }
        left.removeFromTop (8);
        stripArea = left.removeFromBottom (122);
        left.removeFromBottom (8);
        stokArea = left.removeFromBottom (112);
        left.removeFromBottom (8);
        {
            auto sa = stokArea.reduced (12, 8);
            auto top = sa.removeFromTop (24);
            top.removeFromLeft (52);
            const int cw = (top.getWidth() - 8) / 2;
            langBox.setBounds (top.removeFromLeft (cw)); top.removeFromLeft (8); omkBox.setBounds (top);
            sa.removeFromTop (4);
            const int kw = sa.getWidth() / 6;
            for (auto* k : { &stok, &svans, &smet, &omkast, &frasbygge, &motorK }) k->setBounds (sa.removeFromLeft (kw));
        }
        wheelArea = left;
        wheel.setBounds (wheelArea.reduced (6));
        strip.setBounds (stripArea.reduced (12, 10));

        globalArea = r.removeFromBottom (194);   // kompakt (förut 232)
        r.removeFromBottom (10);
        const int lh = (r.getHeight() - 3 * 8) / kLanes;
        for (int i = 0; i < kLanes; ++i)
        {
            lanes[(size_t) i]->setBounds (r.removeFromTop (lh));
            r.removeFromTop (8);
        }

        auto ga = globalArea.reduced (12, 10);
        {
            // två rader med de nya valen längst ner
            auto rows = ga.removeFromBottom (58);
            auto r1 = rows.removeFromTop (26); rows.removeFromTop (6); auto r2 = rows;
            const int w3 = (r1.getWidth() - 12) / 3;
            basBox.setBounds (r1.removeFromLeft (w3)); r1.removeFromLeft (6);
            karBox.setBounds (r1.removeFromLeft (w3)); r1.removeFromLeft (6);
            tonBox.setBounds (r1);
            foljBox.setBounds (r2.removeFromLeft (w3)); r2.removeFromLeft (6);
            glidBox.setBounds (r2.removeFromLeft (w3)); r2.removeFromLeft (6);
            midiUt.setBounds (r2);
            ga.removeFromBottom (6);
        }
        auto colA = ga.removeFromLeft (108);
        takt.setBounds (colA.removeFromTop (28)); colA.removeFromTop (10);
        linjar.setBounds (colA.removeFromTop (30)); colA.removeFromTop (10);
        kspar.setBounds (colA.removeFromTop (30));
        ga.removeFromLeft (10);
        auto colB = ga.removeFromLeft (108);
        loop.setBounds (colB.removeFromTop (28)); colB.removeFromTop (10);
        fyll.setBounds (colB.removeFromTop (30)); colB.removeFromTop (10);
        fras.setBounds (colB.removeFromTop (30));
        ga.removeFromLeft (8);
        auto grid = ga.removeFromLeft (juce::jmin (196, ga.getWidth() * 3 / 5));
        auto rowA = grid.removeFromTop (grid.getHeight() / 2).reduced (0, 4), rowB = grid.reduced (0, 4);
        svang.setBounds (rowA.removeFromLeft (rowA.getWidth() / 2)); kaos.setBounds (rowA);
        dejavu.setBounds (rowB.removeFromLeft (rowB.getWidth() / 2)); pump.setBounds (rowB);
        makro.setBounds (ga.reduced (4, 0));

        about->setBounds (getLocalBounds());
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (logoArea.contains (e.getPosition())) { about->setVisible (true); about->toFront (false); }
    }

private:
    void timerCallback() override
    {
        flash.update (proc, 1.0f / 40.0f);
        wheel.repaint();
        strip.repaint();
        if (proc.currentScene.load() != shownScene) refreshScenes();
        const int cur = proc.currentPreset.load();
        if (presetBox.getSelectedId() != cur + 1)
            presetBox.setSelectedId (cur >= 0 ? cur + 1 : 0, juce::dontSendNotification);
    }

    void refreshScenes()
    {
        shownScene = proc.currentScene.load();
        for (int i = 0; i < FrasProcessor::kScenes; ++i)
        {
            auto& b = sceneBtn[(size_t) i];
            const bool has = proc.sceneStored (i);
            b.setColour (juce::TextButton::buttonColourId, has ? raised.brighter (0.25f) : raised);
            b.setColour (juce::TextButton::textColourOffId, has ? tema::screenInk : ArmColours::line2);
            b.setToggleState (i == shownScene && has, juce::dontSendNotification);
        }
    }

    void refreshPresetBox()
    {
        presetBox.clear (juce::dontSendNotification);
        const auto& all = presets();
        for (const auto& cat : presetCats())
        {
            presetBox.addSectionHeading (cat);
            for (int i = 0; i < (int) all.size(); ++i)
                if (sprak::trU (all[(size_t) i].cat) == cat && FrasProcessor::presetAllowed (i))
                    presetBox.addItem (sprak::trU (all[(size_t) i].name), i + 1);
        }
    }

    void step (int d)
    {
        if (FrasProcessor::isDemo)
        {
            const auto& v = FrasProcessor::demoPresets();
            const int n = (int) v.size();
            const auto it = std::find (v.begin(), v.end(), proc.currentPreset.load());
            int pos = it == v.end() ? (d > 0 ? -1 : 0) : (int) (it - v.begin());
            proc.applyPreset (v[(size_t) ((pos + d + n) % n)]);
            return;
        }
        const int n = (int) presets().size();
        int cur = proc.currentPreset.load();
        cur = cur < 0 ? (d > 0 ? 0 : n - 1) : (cur + d + n) % n;
        proc.applyPreset (cur);
    }

    // ---------------- demo ----------------
    void setupDemo()
    {
        std::vector<juce::Component*> l { &takt, &linjar, &kspar, &loop, &fras, &dejavu, &pump, &spara, &basBox, &karBox, &tonBox, &foljBox, &glidBox, &midiUt };
        for (auto& b : sceneBtn) l.push_back (&b);
        for (auto& lp : lanes) lp->lockForDemo (l);
        demoLocked = l;
        const auto tip = sprak::trU ("Finns i fullversionen");
        for (auto* c : demoLocked)
        {
            c->setEnabled (false);
            c->setAlpha (0.35f);
            if (auto* k = dynamic_cast<Knob*> (c)) k->slider.setTooltip (tip);
            else if (auto* t = dynamic_cast<juce::SettableTooltipClient*> (c)) t->setTooltip (tip);
        }
        allt.setVisible (false);
        buyBtn.setButtonText (sprak::trU ("KÖP FULLVERSION"));
        buyBtn.setTooltip (sprak::trU ("Lås upp allt i FRÄS: €20, eller alla 13 maskiner för €89"));
        buyBtn.setColour (juce::TextButton::buttonColourId, sodium);
        buyBtn.setColour (juce::TextButton::textColourOffId, juce::Colours::black);
        buyBtn.onClick = [] { juce::URL ("https://payhip.com/b/yeWTr").launchInDefaultBrowser(); };
        addAndMakeVisible (buyBtn);
        prev.setTooltip (sprak::trU ("Förra demoläget"));
        next.setTooltip (sprak::trU ("Nästa demoläge"));
    }

    void paintOverChildren (juce::Graphics& g) override
    {
        if (! FrasProcessor::isDemo || about->isVisible()) return;
        for (auto* c : demoLocked)
        {
            if (! c->isShowing() || c->getWidth() < 12) continue;
            // litet hänglås i övre högra hörnet
            const auto b = getLocalArea (c->getParentComponent(), c->getBounds()).toFloat();
            const float w = 8.0f, h = 6.0f;
            juce::Rectangle<float> body (b.getRight() - w - 1.0f, b.getY() + 5.0f, w, h);
            g.setColour (sodium);
            g.fillRoundedRectangle (body, 1.2f);
            juce::Path shackle;
            shackle.addCentredArc (body.getCentreX(), body.getY(), w * 0.32f, w * 0.38f, 0.0f,
                                   -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
            g.strokePath (shackle, juce::PathStrokeType (1.3f));
        }
    }

    FrasProcessor& proc;
    Flash flash;
    Wheel wheel;
    Strip strip;
    std::array<std::unique_ptr<LanePanel>, kLanes> lanes;
    juce::ComboBox presetBox, takt;
    juce::TextButton prev, next, linjar;
    DiceButton allt { sprak::trU ("Slumpa ett helt nytt läge"), "ALLT" };
    Knob mix, ut, svang, kaos, makro, dejavu, pump;
    Knob stok, svans, smet, omkast, frasbygge, motorK;
    juce::ComboBox langBox, omkBox;
    juce::ComboBox loop, fras;
    juce::ComboBox basBox, karBox, tonBox, foljBox, glidBox;
    juce::TextButton midiUt;
    std::vector<std::unique_ptr<ComboAtt>> valAtt;
    std::unique_ptr<ButtonAtt> midiUtAtt;
    juce::TextButton fyll, kspar;
    std::unique_ptr<ComboAtt> taktAtt, loopAtt, frasAtt;
    std::unique_ptr<ButtonAtt> linjarAtt, fyllAtt, ksparAtt;
    std::array<juce::TextButton, FrasProcessor::kScenes> sceneBtn;
    juce::TextButton spara;
    juce::TextButton buyBtn;
    std::vector<juce::Component*> demoLocked;
    juce::Rectangle<int> sceneArea, stokArea;
    std::unique_ptr<AboutOverlay> about;
    juce::TooltipWindow tips { this, 600 };
    juce::Rectangle<int> wheelArea, stripArea, globalArea, logoArea;
    int shownScene = -2;
};

//==============================================================================
FrasEditor::FrasEditor (FrasProcessor& p) : juce::AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    sprak::laddaOm();
    byggPanel();
    sprakKnapp.accent = sodium;
    sprakKnapp.onClick = [this]
    {
        sprak::sattEngelska (! sprak::engelska());
        // bygg om panelen efter klicket, aldrig mitt i det
        juce::Component::SafePointer<FrasEditor> self (this);
        juce::MessageManager::callAsync ([self] { if (self != nullptr) self->byggPanel(); });
    };
    addAndMakeVisible (sprakKnapp);
    if (! FrasProcessor::isDemo) addChildComponent (licensRuta);
    setResizable (true,true);
    setResizeLimits (kW/2,kH/2,kW*3/2,kH*3/2);
    if(auto* limits=getConstrainer()) limits->setFixedAspectRatio(double(kW)/kH);
    setSize (kW, kH);
}

FrasEditor::~FrasEditor() { setLookAndFeel (nullptr); }

void FrasEditor::byggPanel()
{
    content.reset();
    content = std::make_unique<FrasContent> (proc);
    sprak::oversattAllt (*content);
    addAndMakeVisible (*content);
    sprakKnapp.toFront (false);
    licensRuta.texter();
    licensRuta.toFront (false);
    sprakKnapp.repaint();
    if (getWidth() > 0) resized();
}

void FrasEditor::resized()
{
    if(!content || getWidth()<1 || getHeight()<1)return;
    const auto zoom=juce::AffineTransform::scale(juce::jmin(float(getWidth())/kW,float(getHeight())/kH));
    content->setTransform(zoom);
    sprakKnapp.setTransform(zoom);

    content->setBounds (0,0,kW,kH);
    // SV | EN, i samma skala som panelen

    sprakKnapp.setBounds (18 + 260, 8 + 4, 38, 14);
    licensRuta.setBounds (getLocalBounds());
    licensRuta.toFront (false);
}
