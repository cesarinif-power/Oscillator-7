#include "CustomAudioEditor.h"

static juce::RangedAudioParameter&
findParameter(RNBO::JuceAudioProcessor* p, const juce::String& name)
{
    for (auto* param : p->getParameters())
    {
        if (param->getName(128) == name)
            return static_cast<juce::RangedAudioParameter&>(*param);
    }

    throw std::runtime_error("Parameter not found: " + name.toStdString());
}

// ---------------------------------------------------------------------
// POSIZIONI, misurate sul tuo disegno. Unità: il disegno 1250 x 500
// (se cambi la misura della finestra, tutto si ridimensiona da solo).
// ---------------------------------------------------------------------
namespace Design
{
    constexpr float width  = 1250.0f;
    constexpr float height = 500.0f;

    // Tre oscillatori (centro del cerchio) e i loro volumi sotto
    constexpr float oscX[3]   = { 123.5f, 307.5f, 491.5f };
    constexpr float oscY      = 205.0f;
    constexpr float volumeY   = 374.5f;

    // Noise
    constexpr float noiseTypeX   = 675.5f;
    constexpr float noiseActiveX = 793.0f;
    constexpr float noiseY       = 205.0f;
    constexpr float noiseVolumeX = 734.5f;

    // Quattro slider ADSR: X = centro, Y = bordo alto della guida
    constexpr float sliderX[4] = { 951.5f, 1027.5f, 1103.5f, 1179.0f };
    constexpr float sliderTop  = 160.0f;

    // Misure dei disegni (pixel del PNG diviso 4)
    constexpr float smallKnob = 75.0f;     // volume, noise type, noise on/off
    constexpr float oscW = 100.0f, oscH = 147.5f;
    constexpr float oscPivotY = 70.0f;     // centro del cerchio dall'alto nel PNG dell'oscillatore
    constexpr float oscBox = 170.0f;       // lato dell'area di ogni oscillatore (più grande = meno taglio)
    constexpr float sliderW = 50.0f, sliderH = 255.75f;

    // Angoli dei knob a scatti (gradi, 0 = tacca in alto)
    constexpr float oscStartDeg = -45.0f,   oscEndDeg = 45.0f;     // 4 scatti
    constexpr float noiseStartDeg = -22.5f, noiseEndDeg = 22.5f;   // 2 scatti: White / Pink
    constexpr float activeStartDeg = -22.5f, activeEndDeg = 22.5f; // 2 scatti: Off / On
    //   Nel tuo disegno le tacche del knob nero sono a 0 e +45 gradi.
    //   Se vuoi quello, scrivi:  activeStartDeg = 0.0f,  activeEndDeg = 45.0f
    constexpr float volumeStartDeg = -135.0f, volumeEndDeg = 135.0f;
}

static Rectangle<float> centredBox (float cx, float cy, float w, float h)
{
    return { cx - w * 0.5f, cy - h * 0.5f, w, h };
}

// ---- Look dei vari knob ----
static std::unique_ptr<LookAndFeel_V4> makeOscillatorLook()
{
    // Il centro di rotazione è il centro del cerchio, non il centro dell'immagine.
    return std::make_unique<ImageKnobLookAndFeel> (KnobBinaryData::knob_oscillator_png,
                                                   (size_t) KnobBinaryData::knob_oscillator_pngSize,
                                                   Design::oscW, 0.5f, Design::oscPivotY / Design::oscH,
                                                   Design::oscBox);
}

static std::unique_ptr<LookAndFeel_V4> makeVolumeLook()
{
    return std::make_unique<ImageKnobLookAndFeel> (KnobBinaryData::kmob_volume_png,
                                                   (size_t) KnobBinaryData::kmob_volume_pngSize,
                                                   Design::smallKnob);
}

static std::unique_ptr<LookAndFeel_V4> makeNoiseTypeLook()
{
    return std::make_unique<ImageKnobLookAndFeel> (KnobBinaryData::knob_noise_1_png,
                                                   (size_t) KnobBinaryData::knob_noise_1_pngSize,
                                                   Design::smallKnob);
}

static std::unique_ptr<LookAndFeel_V4> makeNoiseActiveLook()
{
    return std::make_unique<ImageKnobLookAndFeel> (KnobBinaryData::knob_noise_active_png,
                                                   (size_t) KnobBinaryData::knob_noise_active_pngSize,
                                                   Design::smallKnob);
}

static std::unique_ptr<LookAndFeel_V4> makeSliderLook()
{
    return std::make_unique<ImageSliderLookAndFeel> (KnobBinaryData::slider_adsr_png,
                                                     (size_t) KnobBinaryData::slider_adsr_pngSize,
                                                     Design::sliderW);
}

// Crea un controllo, lo collega al parametro e lo aggiunge alla finestra.
void CustomAudioEditor::addControl (std::unique_ptr<LookAndFeel_V4> look,
                                    Slider::SliderStyle style,
                                    Rectangle<float> designBounds,
                                    const String& paramName,
                                    float startDegrees, float endDegrees,
                                    bool resetOnDoubleClick)
{
    auto control = std::make_unique<DesignControl> (std::move (look), designBounds);
    auto& slider = control->slider;

    auto& param = findParameter (_audioProcessor, paramName);
    control->attachment = std::make_unique<SliderParameterAttachment> (param, slider);

    slider.setLookAndFeel (control->lookAndFeel.get());
    slider.setSliderStyle (style);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);

    if (style == Slider::RotaryHorizontalVerticalDrag)
        slider.setRotaryParameters (degreesToRadians (360.0f + startDegrees),
                                    degreesToRadians (360.0f + endDegrees),
                                    true);

    // Doppio clic = torna al valore iniziale del patch (solo per i controlli continui).
    if (resetOnDoubleClick)
        slider.setDoubleClickReturnValue (true, param.convertFrom0to1 (param.getDefaultValue()));

    addAndMakeVisible (slider);
    _controls.push_back (std::move (control));
}

CustomAudioEditor::CustomAudioEditor (RNBO::JuceAudioProcessor* const p,
                                      RNBO::CoreObject& rnboObject)
    : AudioProcessorEditor (p)
    , _audioProcessor (p)
    , _rnboObject (rnboObject)
{
    _background = loadScaledImage (KnobBinaryData::sfondo_png,
                                   (size_t) KnobBinaryData::sfondo_pngSize,
                                   Design::width);

    const char* waveParams[3]   = { "waveform1", "waveform2", "waveform3" };
    const char* volumeParams[3] = { "Volume1", "Volume2", "Volume3" };

    // ----- 3 oscillatori: forma d'onda (4 scatti) + volume sotto (continuo) -----
    for (int i = 0; i < 3; ++i)
    {
        const float cx = Design::oscX[i];

        // Area quadrata grande, centrata sul centro del cerchio: la leva non viene tagliata.
        addControl (makeOscillatorLook(), Slider::RotaryHorizontalVerticalDrag,
                    centredBox (cx, Design::oscY, Design::oscBox, Design::oscBox),
                    waveParams[i], Design::oscStartDeg, Design::oscEndDeg, false);

        addControl (makeVolumeLook(), Slider::RotaryHorizontalVerticalDrag,
                    centredBox (cx, Design::volumeY, Design::smallKnob, Design::smallKnob),
                    volumeParams[i], Design::volumeStartDeg, Design::volumeEndDeg, true);
    }

    // ----- Noise: tipo (White/Pink), on/off e volume -----
    addControl (makeNoiseTypeLook(), Slider::RotaryHorizontalVerticalDrag,
                centredBox (Design::noiseTypeX, Design::noiseY, Design::smallKnob, Design::smallKnob),
                "noise", Design::noiseStartDeg, Design::noiseEndDeg, false);

    addControl (makeNoiseActiveLook(), Slider::RotaryHorizontalVerticalDrag,
                centredBox (Design::noiseActiveX, Design::noiseY, Design::smallKnob, Design::smallKnob),
                "active", Design::activeStartDeg, Design::activeEndDeg, false);

    addControl (makeVolumeLook(), Slider::RotaryHorizontalVerticalDrag,
                centredBox (Design::noiseVolumeX, Design::volumeY, Design::smallKnob, Design::smallKnob),
                "Volume_Noise", Design::volumeStartDeg, Design::volumeEndDeg, true);

    // ----- 4 slider ADSR -----
    const char* adsrParams[4] = { "attack", "decay", "sustain", "release" };

    for (int i = 0; i < 4; ++i)
    {
        addControl (makeSliderLook(), Slider::LinearVertical,
                    Rectangle<float> (Design::sliderX[i] - Design::sliderW * 0.5f, Design::sliderTop,
                                      Design::sliderW, Design::sliderH),
                    adsrParams[i], 0.0f, 0.0f, true);
    }

    setSize (1250, 500);   // se la vuoi più piccola: per esempio 1000, 400 (stesso rapporto 2,5)
}

CustomAudioEditor::~CustomAudioEditor()
{
    _controls.clear();
}

void CustomAudioEditor::paint (Graphics& g)
{
    if (_background.isValid())
    {
        g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.drawImage (_background, getLocalBounds().toFloat());
    }
    else
    {
        g.fillAll (Colour (0xff191919));
    }
}

void CustomAudioEditor::resized()
{
    const float sx = (float) getWidth()  / Design::width;
    const float sy = (float) getHeight() / Design::height;

    for (auto& control : _controls)
    {
        const auto& b = control->designBounds;

        control->slider.setBounds (Rectangle<float> (b.getX() * sx, b.getY() * sy,
                                                     b.getWidth() * sx, b.getHeight() * sy).toNearestInt());
    }
}
