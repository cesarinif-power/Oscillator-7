#pragma once

#include "JuceHeader.h"
#include "RNBO.h"
#include "RNBO_JuceAudioProcessor.h"
#include "KnobBinaryData.h"

// ---------------------------------------------------------------------
// Carica un PNG e lo rimpicciolisce a passi (diviso 2) finché è al massimo
// 2 volte più grande di come verrà mostrato. Bordi lisci e poca memoria.
// ---------------------------------------------------------------------
inline Image loadScaledImage (const void* data, size_t size, float designWidth)
{
    auto image = ImageCache::getFromMemory (data, (int) size);

    while (image.isValid() && (float) image.getWidth() > designWidth * 2.02f)
        image = image.rescaled (image.getWidth() / 2, image.getHeight() / 2,
                                Graphics::highResamplingQuality);

    return image;
}

// ---------------------------------------------------------------------
// KNOB: disegna un PNG e lo gira attorno al suo punto centrale.
// pivotX / pivotY = centro di rotazione, come frazione dell'immagine
// (0.5 = metà).
//
// componentDesignSize:
//   0     = l'immagine riempie tutto il rettangolo del controllo (knob semplici)
//   > 0   = il rettangolo è un QUADRATO più grande dell'immagine, centrato sul
//           centro di rotazione. L'immagine resta della sua misura e può girare
//           senza essere tagliata (serve per l'oscillatore con punta e leva).
// ---------------------------------------------------------------------
class ImageKnobLookAndFeel : public LookAndFeel_V4
{
public:
    ImageKnobLookAndFeel (const void* data, size_t size, float designWidth,
                          float pivotX = 0.5f, float pivotY = 0.5f,
                          float componentDesignSize = 0.0f)
        : image (loadScaledImage (data, size, designWidth)),
          imageDesignWidth (designWidth),
          pivotXFraction (pivotX), pivotYFraction (pivotY),
          boxDesignSize (componentDesignSize) {}

    void drawRotarySlider (Graphics& g, int, int, int, int,
                           float sliderPosProportional,
                           float rotaryStartAngle, float rotaryEndAngle,
                           Slider& slider) override
    {
        if (image.isNull())
            return;

        const float angle = rotaryStartAngle
                          + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        auto bounds = slider.getLocalBounds().toFloat();
        AffineTransform transform;

        if (boxDesignSize > 0.0f)
        {
            // Rettangolo grande: l'immagine ha la sua misura, col centro di rotazione
            // nel centro del rettangolo.
            const float scale  = bounds.getWidth() / boxDesignSize;
            const float imageW = imageDesignWidth * scale;
            const float imageH = imageW * (float) image.getHeight() / (float) image.getWidth();
            const auto centre  = bounds.getCentre();

            const float left = centre.x - pivotXFraction * imageW;
            const float top  = centre.y - pivotYFraction * imageH;

            transform = AffineTransform::scale (imageW / (float) image.getWidth(),
                                                imageH / (float) image.getHeight())
                            .translated (left, top)
                            .rotated (angle, centre.x, centre.y);
        }
        else
        {
            // Rettangolo = immagine
            const float sx = bounds.getWidth()  / (float) image.getWidth();
            const float sy = bounds.getHeight() / (float) image.getHeight();

            transform = AffineTransform::scale (sx, sy)
                            .rotated (angle,
                                      pivotXFraction * bounds.getWidth(),
                                      pivotYFraction * bounds.getHeight())
                            .translated (bounds.getX(), bounds.getY());
        }

        g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.drawImageTransformed (image, transform);
    }

private:
    Image image;
    float imageDesignWidth;
    float pivotXFraction, pivotYFraction;
    float boxDesignSize;
};

// ---------------------------------------------------------------------
// SLIDER VERTICALE: disegna la guida (PNG) e sopra un cursore bianco.
// Nel PNG gli ultimi 40 pixel in basso (su 1023) sono lo spazio del cursore.
// ---------------------------------------------------------------------
class ImageSliderLookAndFeel : public LookAndFeel_V4
{
public:
    ImageSliderLookAndFeel (const void* data, size_t size, float designWidth)
        : image (loadScaledImage (data, size, designWidth)) {}

    // La zona di trascinamento coincide con la corsa del cursore.
    Slider::SliderLayout getSliderLayout (Slider& slider) override
    {
        Slider::SliderLayout layout;
        layout.sliderBounds = slider.getLocalBounds()
                                    .reduced (0, roundToInt (thumbHeight (slider) * 0.5f));
        return layout;
    }

    void drawLinearSlider (Graphics& g, int, int, int, int,
                           float, float, float,
                           Slider::SliderStyle, Slider& slider) override
    {
        auto bounds = slider.getLocalBounds().toFloat();

        if (image.isValid())
        {
            g.setImageResamplingQuality (Graphics::highResamplingQuality);
            g.drawImage (image, bounds);
        }

        const float thumbH = thumbHeight (slider);
        const float proportion = (float) slider.valueToProportionOfLength (slider.getValue());
        const float y = bounds.getBottom() - thumbH - proportion * (bounds.getHeight() - thumbH);

        g.setColour (Colours::white);
        g.fillRect (Rectangle<float> (bounds.getX(), y, bounds.getWidth(), thumbH));
    }

private:
    static float thumbHeight (Slider& slider) { return (float) slider.getHeight() * (40.0f / 1023.0f); }

    Image image;
};

// ---------------------------------------------------------------------
// Un controllo completo (knob o slider). L'ordine dei membri conta:
// vengono distrutti al contrario (prima l'attachment, poi lo slider, poi il look).
// ---------------------------------------------------------------------
class DesignControl
{
public:
    DesignControl (std::unique_ptr<LookAndFeel_V4> look, Rectangle<float> bounds)
        : lookAndFeel (std::move (look)), designBounds (bounds) {}

    ~DesignControl() { slider.setLookAndFeel (nullptr); }

    std::unique_ptr<LookAndFeel_V4> lookAndFeel;
    Rectangle<float> designBounds;   // posizione e misura nel disegno 1250 x 500
    Slider slider;
    std::unique_ptr<SliderParameterAttachment> attachment;
};

class CustomAudioEditor : public AudioProcessorEditor
{
public:
    CustomAudioEditor (RNBO::JuceAudioProcessor* const p, RNBO::CoreObject& rnboObject);
    ~CustomAudioEditor() override;
    void paint (Graphics& g) override;
    void resized() override;

private:
    void addControl (std::unique_ptr<LookAndFeel_V4> look,
                     Slider::SliderStyle style,
                     Rectangle<float> designBounds,
                     const String& paramName,
                     float startDegrees, float endDegrees,
                     bool resetOnDoubleClick);

    RNBO::JuceAudioProcessor* _audioProcessor;
    RNBO::CoreObject&         _rnboObject;

    Image _background;
    std::vector<std::unique_ptr<DesignControl>> _controls;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CustomAudioEditor)
};
