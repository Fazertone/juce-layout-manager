#pragma once

#include "../layout_manager.h" 

class LMLookAndFeel;

juce::ValueTree findComponentByName(const juce::String& componentName, const juce::ValueTree& tree);

// What a paint pass is drawing for: element states (state="on" etc.) and the
// value angle of the control that owns the subtree (radians, clockwise).
struct LMPaintContext
{
    juce::StringArray states;
    float valueAngle = 0.0f;
};

class RegisteredComponent {
public:
    RegisteredComponent(juce::Component* component, juce::String name);
    ~RegisteredComponent();

    juce::Component* component;
    juce::Component::SafePointer<juce::Component> safeComponent;
    juce::String name;
};

class LayoutManager : private juce::ValueTree::Listener {
public:
    // Constructor that takes XML file path
    LayoutManager(const juce::String& xmlFilePath);
    
    // Constructor that takes XML data directly
    LayoutManager(const juce::XmlElement& xmlData);
    
    LayoutManager(const char* xmlData, size_t xmlDataSize);

    // path to assets folder
    juce::File assetsFolder;

    // Destructor
    ~LayoutManager();

    std::vector<RegisteredComponent> registeredComponents;
    void registerComponent(juce::Component* component, juce::String name);

    void registerRotarySlider(juce::Component* component, juce::String name);

    void applyResize();
    void applyLayout();

    // Font registration - register fonts from binary data to be used by name in XML
    // fontName: the name to use in XML (e.g., "Wix Madefor Text")
    // fontData: pointer to font binary data
    // fontDataSize: size of font binary data
    void registerFont(const juce::String& fontName, const void* fontData, size_t fontDataSize);

    // Image registration: images painted by Image elements (image="name").
    void registerImage (const juce::String& name, const void* imageData, size_t imageDataSize);
    std::map<juce::String, juce::Image> registeredImages;

    // Themes. While a theme is active, an element with theme="dark" (or
    // "dark|light", "!dark") exists only if it matches, and a
    // <Theme name="dark" attr="..."/> child sets its parent's attributes.
    // Applied when the layout loads; the active theme is the one set here,
    // else the JUCELayout element's defaultTheme. setTheme reloads the layout
    // (call applyResize / repaint afterwards, as after a hot reload).
    void setTheme (const juce::String& themeName);
    juce::String getTheme() const;
    
    // Create a juce::FontOptions from XML element attributes (fontName, fontSize, fontType)
    // Uses registered fonts if available, otherwise falls back to system fonts
    juce::FontOptions createFontFromElement(const juce::ValueTree& elementData) const;

    // Set position of a component based on its name in the XML
    void setPosition(const RegisteredComponent& component);
    void setLabelLayout(juce::Component* component, const juce::ValueTree& elementData);
    void setTextButtonLayout(juce::Component* component, const juce::ValueTree& elementData);
    void setTextEditorLayout(juce::Component* component, const juce::ValueTree& elementData);
    void setHyperlinkButtonLayout(const RegisteredComponent& component, const juce::ValueTree& elementData);
    void setComboBoxLayout(juce::Component* component, const juce::ValueTree& elementData);
    void setRotarySliderLayout(juce::Component* component, const juce::ValueTree& elementData);
    void paintComponent(juce::Graphics& g, juce::String componentID);
    void paintComponent (juce::Graphics&, const juce::String& componentID, const LMPaintContext&);
    // Paints the painted children of an element (recursing into Groups).
    void paintChildren (juce::Graphics&, const juce::ValueTree& node, const LMPaintContext& = {});
    // Paints one element (Rectangle, Ellipse, Line, AutoLabel, Group, Ticks,
    // ConicStripes); other types are ignored.
    void paintElement (juce::Graphics&, const juce::ValueTree& node, const LMPaintContext& = {});
    static bool stateMatches (const juce::ValueTree& node, const juce::StringArray& states);
    // Fill gradient of a Rectangle/Ellipse in rect (pixels), if it has one.
    std::optional<juce::ColourGradient> createFillGradient (const juce::ValueTree& node,
                                                            juce::Rectangle<float> rect, float opacity) const;
    // Load layout from XML file
    bool loadFromFile(const juce::String& xmlFilePath);
    
    // Load layout from XML element
    bool loadFromXml(const juce::XmlElement& xmlData);
    
    // Check if layout data is valid
    bool isValid() const;
    
    // Get component bounds by name (useful for debugging)
    juce::Rectangle<float> getComponentBounds(const juce::String& componentName) const;
    
    // Get a specific attribute for a component by name
    juce::var getAttribute(const juce::String& componentName, const juce::String& attributeName) const;
    void setAttribute(const juce::String& componentName, const juce::String& attributeName, const juce::var& value);
    
    std::vector<LMShadowStyle> getEffects (const juce::String& name, const juce::String& target = {}) const;

    float scaling = 1.0f;
    
    juce::ValueTree layoutTree;
    bool layoutLoaded;

    std::map<juce::String, juce::Typeface::Ptr> registeredTypefaces;
private:
    // Store LookAndFeel instances for text buttons and text editors
    juce::OwnedArray<LMLookAndFeel> buttonLookAndFeels;
    
    struct LookAndFeelBinding
    {
        juce::Component::SafePointer<juce::Component> component;
        LMLookAndFeel* lookAndFeel;
    };
    std::vector<LookAndFeelBinding> lookAndFeelBindings;
    LMLookAndFeel* createLookAndFeel (juce::Component*, bool reuse = false);
    struct PaintedEffect
    {
        juce::ValueTree node;
        LMEffectRenderer renderer;
    };
    std::vector<std::unique_ptr<PaintedEffect>> paintedEffects;
    struct PaintedLayer
    {
        juce::ValueTree node, artwork;
        juce::Image image;
        juce::Rectangle<float> bounds;
        float scale = 0.0f, density = 0.0f;
    };
    std::vector<std::unique_ptr<PaintedLayer>> paintedLayers;
    void paintShape (juce::Graphics&, const juce::ValueTree&);
    void paintShapeContents (juce::Graphics&, const juce::ValueTree&);
    LMEffectRenderer& effectsFor (const juce::ValueTree&);
    void repaintEffects();
    void configureLabelEffects (juce::Label&, const juce::ValueTree&);
    void refreshLabelEffects (const juce::ValueTree&);
    void valueTreePropertyChanged (juce::ValueTree&, const juce::Identifier&) override;
    void valueTreeChildAdded (juce::ValueTree&, juce::ValueTree&) override;
    void valueTreeChildRemoved (juce::ValueTree&, juce::ValueTree&, int) override;
    void valueTreeChildOrderChanged (juce::ValueTree&, int, int) override { repaintEffects(); }
    void valueTreeParentChanged (juce::ValueTree&) override {}

    // Registered typefaces by font name

    // Helper methods for painting
    void paintRectangle(juce::Graphics& g, const juce::ValueTree& rectData);
    void paintEllipse (juce::Graphics&, const juce::ValueTree&);
    void paintLine(juce::Graphics& g, const juce::ValueTree& lineData);
    void paintAutoLabel(juce::Graphics& g, const juce::ValueTree& labelData);
    void paintGroup (juce::Graphics&, const juce::ValueTree&, const LMPaintContext&);
    void paintTicks (juce::Graphics&, const juce::ValueTree&);
    void paintConicStripes (juce::Graphics&, const juce::ValueTree&);
    void paintImage (juce::Graphics&, const juce::ValueTree&);
    static void applyTheme (juce::ValueTree&, const juce::String& theme);
    juce::String theme;
    std::unique_ptr<juce::XmlElement> sourceXml; // as loaded, before the theme
    static bool hasEffects (const juce::ValueTree&);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LayoutManager)
};
