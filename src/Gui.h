#include "Tele.h"
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "Sprak.h"

// Utseende: MASKINHALLEN-temat (Tele.h) — krämvita paneler, kolgrå tryck och
// FRÄS jadegröna signalfärg.
namespace ArmColours
{
const juce::Colour ground   = tema::chassis;
const juce::Colour panel    = tema::paper;
const juce::Colour raised   = tema::knob;
const juce::Colour line     { 0xffcfc6b5 };
const juce::Colour line2    { 0xff9b9486 };
const juce::Colour text     = tema::ink;
const juce::Colour muted    = tema::inkSoft;
const juce::Colour sodium   = tema::accent;
const juce::Colour sodiumDk = tema::accentDk;
const juce::Colour cold     { 0xff3c6e9e };
const juce::Colour coldDk   { 0xff2d5479 };
const juce::Colour concrete { 0xffb89b3a };

inline juce::Colour lane (int i)
{
    static const juce::Colour c[] = { sodium, cold, coldDk, concrete };
    return c[(size_t) juce::jlimit (0, 3, i)];
}
} // namespace ArmColours

inline juce::String utf8 (const char* s) { return sprak::trU (s); }

class ArmLnF : public juce::LookAndFeel_V4
{
public:
    ArmLnF()
    {
        using namespace ArmColours;
        setColour (juce::ResizableWindow::backgroundColourId, ground);
        setColour (juce::TextButton::buttonColourId, raised);
        setColour (juce::TextButton::buttonOnColourId, sodium);
        setColour (juce::TextButton::textColourOffId, tema::screenInk);
        setColour (juce::TextButton::textColourOnId, tema::paperHi);
        setColour (juce::ComboBox::backgroundColourId, raised);
        setColour (juce::ComboBox::textColourId, tema::ink);
        setColour (juce::ComboBox::outlineColourId, line2);
        setColour (juce::ComboBox::arrowColourId, sodium);
        setColour (juce::PopupMenu::backgroundColourId, panel);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, sodium);
        setColour (juce::PopupMenu::highlightedTextColourId, tema::paperHi);
        setColour (juce::PopupMenu::headerTextColourId, muted);
        setColour (juce::Slider::rotarySliderFillColourId, sodium);
        setColour (juce::Slider::textBoxTextColourId, text);
        setColour (juce::Slider::textBoxBackgroundColourId, tema::paperHi);
        setColour (juce::Slider::backgroundColourId, line);
        setColour (juce::Slider::textBoxOutlineColourId, line2);
        setColour (juce::Label::textColourId, text);
        setColour (juce::ListBox::backgroundColourId, panel);
        setColour (juce::ScrollBar::thumbColourId, line2);
        setColour (juce::ToggleButton::textColourId, text);
        setColour (juce::ToggleButton::tickColourId, sodium);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        tele::dial(g,x+w*.5f,y+h*.5f,juce::jmin(w,h)*.47f,startAngle+pos*(endAngle-startAngle),startAngle,endAngle,
                   !s.isEnabled()?ArmColours::line2:s.isMouseOverOrDragging()?s.findColour(juce::Slider::rotarySliderFillColourId).brighter(.25f):s.findColour(juce::Slider::rotarySliderFillColourId));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bg, bool over, bool down) override
    {
        using namespace ArmColours;
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        auto c = b.getToggleState() ? b.findColour (juce::TextButton::buttonOnColourId) : bg;
        if (down) c = c.brighter (0.15f);
        else if (over) c = c.brighter (0.06f);
        tele::metal(g,r,c);
        g.setColour (b.getToggleState() ? c.darker (0.3f) : (over ? sodium : juce::Colours::black.withAlpha (0.6f)));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return juce::FontOptions (juce::jmin (14.0f, h * 0.56f), juce::Font::bold); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::FontOptions (13.0f, juce::Font::bold); }
    juce::Font getPopupMenuFont() override { return juce::FontOptions (14.0f); }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        using namespace ArmColours;
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        tele::metal (g, r, tema::paperHi, 4.0f);
        g.setColour (box.hasKeyboardFocus (true) ? sodium : line2); g.drawRoundedRectangle (r, 4.0f, 1.0f);
        juce::Path arrow;
        const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
        arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
        g.setColour (sodium); g.fillPath (arrow);
    }

    void drawComboBoxTextWhenNothingSelected (juce::Graphics& g, juce::ComboBox& box, juce::Label& label) override
    {
        g.setColour (tema::ink.withAlpha (0.8f));
        g.setFont (getComboBoxFont (box));
        g.drawFittedText (box.getTextWhenNothingSelected(), label.getBounds().reduced (2, 1), juce::Justification::centredLeft, 1, 1.0f);
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (6, 1, box.getWidth() - 24, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }
};

// Ratt med namn under och värde som visas när man skruvar.
class Knob : public juce::Component
{
public:
    Knob()
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        slider.onValueChange = [this] { repaint(); };
        slider.setDoubleClickReturnValue (false, 0.0);
        addAndMakeVisible (slider);
    }

    void attach (juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& label)
    {
        attachment.reset();
        name = label;
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, slider);
        if (auto* p = state.getParameter (id))
            slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        repaint();
    }

    void setAccent (juce::Colour c) { slider.setColour (juce::Slider::rotarySliderFillColourId, c); }

    // SIDA: kompakt läge. Ratten till vänster, namn och värde till höger (används i formraderna).
    bool sida = false;

    juce::String displayValue()
    {
        auto value = slider.getTextFromValue (slider.getValue());
        if (sprak::engelska())
        {
            if (value.startsWith ("LUGN ")) return "CALM " + value.substring (5);
            if (value.startsWith (juce::String::fromUTF8 ("STÖK "))) return "MESS " + value.substring (5);
        }
        return sprak::tr (value);
    }

    void paint (juce::Graphics& g) override
    {
        using namespace ArmColours;
        auto r = getLocalBounds();
        if (sida)
        {
            auto t = r.withTrimmedLeft (r.getHeight() + 4).withSizeKeepingCentre (r.getWidth() - r.getHeight() - 4, 26);
            g.setColour (muted);
            g.setFont (juce::FontOptions (9.5f));
            g.drawText (sprak::tr (name), t.removeFromTop (12), juce::Justification::centredLeft, true);
            g.setColour (text);
            g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
            g.drawText (displayValue(), t, juce::Justification::centredLeft, true);
            return;
        }
        auto bottom = r.removeFromBottom (28);
        g.setColour (muted);
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        g.drawText (sprak::tr (name), bottom.removeFromTop (13), juce::Justification::centred, true);
        g.setColour (text);
        g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
        g.drawText (displayValue(), bottom, juce::Justification::centred, true);
    }

    void resized() override
    {
        if (sida) slider.setBounds (getLocalBounds().withWidth (getHeight()));
        else slider.setBounds (getLocalBounds().withTrimmedBottom (28));
    }

    juce::Slider slider;

private:
    juce::String name;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// Rubrik + mörk ruta, återanvänds för alla paneler.
inline void drawPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title, const juce::String& sub = {})
{
    using namespace ArmColours;
    tele::enamel(g,r.toFloat());
    if (title.isNotEmpty())
    {
        auto t = r.reduced (17, 8).removeFromTop (16);
        g.setColour (text);
        g.setFont (juce::FontOptions (14.5f, juce::Font::bold));
        g.drawText (sprak::tr (title), t, juce::Justification::centredLeft, true);
        if (sub.isNotEmpty())
        {
            g.setColour (muted);
            g.setFont (juce::FontOptions (10.0f));
            g.drawText (sprak::tr (sub), t, juce::Justification::centredRight, true);
        }
    }
}
