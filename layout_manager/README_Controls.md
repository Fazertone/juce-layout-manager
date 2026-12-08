# XML controls

Register components with `LayoutManager::registerComponent`, set `scaling`, and
call `applyResize()`. Geometry is in layout units. Top-level bounds are relative
to the component's parent; `slider_widget` bounds are local to the slider.
The consumer owns components, parameter ranges, defaults and bindings. XML owns
visuals. Existing `RotarySlider` documents keep their original rendering unless
new attributes are supplied.

## Text buttons and fields

`TextButton` accepts optional `fillColourHover`, `fillColourDown`, and
`fillColourFocus` on its `btn_text` (or `btn_txt`) child. Press takes precedence
over hover, then keyboard focus. Missing attributes preserve JUCE's usual text
colour, and disabled buttons use the normal colour at half opacity. Leave the
`btn_bg` child empty for text-only actions. Font size and `letterSpacing` use the
same font configuration as labels.

```xml
<TextButton name="confirm" x="0" y="0" width="60" height="24">
  <Rectangle name="btn_bg"/>
  <Object name="btn_text" text="YES" fontName="Jost SemiBold" fontSize="11"
          fillColour="#ff554360" fillColourHover="#ffc993ec"
          fillColourDown="#ffe3b5ff" fillColourFocus="#ff9474a6"/>
</TextButton>
```

`TextEditor` corner radii are in layout units and scale with its bounds. A
20-unit-high field with `cornerRadius="10"` remains a pill at every scale.

A `TextEditor`'s right-click menu (Cut/Copy/Paste) is a rounded dark menu in the
`text_editor_entry` font, scaled with the editor like the field it opens from.
To restyle it, set `popupStyle` to the name of any element in the layout; these
attributes on that element override the defaults (sizes in layout units):

| Attribute | Default |
|---|---|
| `fontName`, `fontSize`, `fontType` | the `text_editor_entry` font |
| `textColour` / `highlightColour` | `#ffd9d9d9` / `#ff424141` |
| `popupBackgroundColour` / `popupOutlineColour` | `#ff101010` / `#80696969` |
| `popupStrokeWidth`, `popupPadding`, `popupCornerRadius` | 0.25, 1, 2.25 |
| `popupTextInset`, `popupItemHeight` | 3, 1.7 × font height |

The names match Pressure's selector styles, so a field can share one
(`popupStyle="settings_selector_style"`).

## Sliders

Use `juce::Slider` for the standard interaction model, or `LMSlider` for on-demand
value entry. Both use the same XML-driven `LMLookAndFeel`.

```xml
<RotarySlider name="attack" x="20" y="30" width="44" height="44"
              textBox="none" startAngle="225" endAngle="495"
              showValueOnHover="true">
  <SliderWidget name="slider_widget" x="5" y="5" width="34" height="34"
                visualStyle="arc" roundedEnds="true"
                arcActiveColour="#ffc993ec" arcActiveWidth="3"
                arcBgColour="#ffc993ec" arcBgWidth="0.6">
    <Effects target="arcActive">
      <DropShadow blur="2" colour="#ffc993ec" opacity="0.7"/>
    </Effects>
  </SliderWidget>
</RotarySlider>
```

`startAngle` and `endAngle` use JUCE's clockwise degrees from twelve o'clock;
225–495 gives a sweep with the opening at the bottom. `textBox="none"` hides the
text box; `below` enables it (use `slider_value_text` for its local bounds and
font). Omitting these attributes preserves the old slider configuration.
`roundedEnds` defaults to false for compatibility. Arc and circle attributes
and effect targets remain those in `README_Effects.md`.

Alternative `visualStyle` values on `slider_widget`:

| Style | Behaviour | Additional attributes (defaults) |
| --- | --- | --- |
| `sector` | Outlined quadrant rotates with the value | `rotationRange=180` |
| `bipolarSector` | Vertical line at centre; an outlined sector opens anticlockwise/clockwise below/above centre | `maximumSweep=360` (degrees in either direction) |
| `pan` | A circle with a 90° bottom notch closes towards its fixed lower-left/right edge, becoming a single diagonal at either extreme | |
| `ring` | Inner ring expands; its outer stroke stays inside the backplate | `minimumRadius=0.12`, `maximumRadius=0.5`, `minimumSymbolWidth=symbolWidth` |
| `jaggedRing` | Ring becomes increasingly irregular | `teeth=16`, `maximumDepth=0.3`, `irregularity=0.12` |
| `svgMorph` | Interpolates cached circle/SVG contour keyframes | `SvgInterpolator` child, below |
| `dome` | Arched outline opens and its notch deepens | `minimumOpening=0.60`, `maximumOpening=0.75`, `maximumNotchDepth=0.18` |

All symbol styles accept `padding` (layout units), `symbolRadius` (fraction of
backplate radius), `symbolWidth`, `symbolColour`, and the existing circle
fill/stroke attributes. Ring radii are fractions of the backplate radius;
dome openings are fractions of pi. Use `Effects target="symbol"` for outline
glow and `Effects target="circle"` for backplate effects.

Set `maximumRadius="1"` on a ring to reach the backplate's full usable radius.
`minimumSymbolWidth` optionally interpolates the stroke width from minimum to
`symbolWidth` at maximum, so a small ring can grow into a thicker full-size ring.

### SVG contour interpolation

`LMSvgInterpolator` is a reusable path generator, also used by `svgMorph` knobs.
Call `setSource(tree)` when the XML changes, then `createPath(position)` to get a
closed path centred at the origin. LayoutManager configures and caches it for
sliders automatically; paint calls perform no SVG parsing or file reads.

```xml
<SliderWidget name="slider_widget" x="4" y="4" width="40" height="40"
              visualStyle="svgMorph" symbolRadius="0.74" symbolWidth="1.5">
  <SvgInterpolator>
    <Circle at="0" radius="0.08"/>
    <Path at="0.5" viewBox="0 0 20 20" scale="0.6"
          d="M10 0 L20 10 L10 20 L0 10 Z"/>
    <Path at="1" viewBox="0 0 20 20"
          d="M10 0 L20 10 L10 20 L0 10 Z"/>
  </SvgInterpolator>
</SliderWidget>
```

Copy SVG path `d` and `viewBox` attributes directly into `Path` keyframes.
The viewBox centre becomes the origin and its largest dimension maps to 2 units;
optional `scale` defaults to 1. Circle radii use those normalized units. The
slider then scales the result by `symbolRadius` times its backplate radius.
Optional `SliderWidget` attributes `rotationStart` and `rotationEnd` interpolate
clockwise rotation in degrees around the symbol centre as the slider moves from
minimum to maximum. Both default to 0; use `rotationStart="-180" rotationEnd="0"`
to twist half a turn into the original SVG orientation at maximum.
Colours, strokes and glow come from the widget, allowing the same shape data to
use any theme. Embedded path data works with bundled XML without asset files.

Keyframe `at` values must be distinct and within 0–1; values outside the authored
range clamp to its endpoints. At least two frames are required. Paths must be
single closed contours with corresponding start points and matching winding.
Equal vertex counts interpolate corresponding vertices directly. Different
counts are resampled along their perimeters while preserving authored corners;
curves are flattened once at normalized tolerance 0.002. SVG groups, transforms,
multiple contours, fills and strokes are not imported. Bake transforms into path
data before use. Invalid keyframes clear the cached path and `setSource` returns
false. Editing the source tree and applying the layout refreshes the cache.

```xml
<LinearSlider name="gain" x="20" y="100" width="24" height="110" textBox="none">
  <SliderWidget name="slider_widget" x="6" y="5" width="12" height="100"
                visualStyle="bar" trackWidth="0.7" trackColour="#ffbe8cd5"
                activeWidth="4" thumbColour="#ffc993ec">
    <Effects target="thumb"><DropShadow blur="2" colour="#ffc993ec"/></Effects>
  </SliderWidget>
</LinearSlider>
```

`LinearSlider` is vertical: minimum is at the bottom, maximum at the top.
`visualStyle="bar"` fills from minimum to the current value with rounded ends.
`visualStyle="dot"` uses a circular thumb (`thumbRadius`, default 4) and no fill.
Effects target `track` and `thumb`. Leave room around `slider_widget` for glows.
Resizing updates both drawing and JUCE's value-to-pointer mapping.

`LMSlider` shows a value bubble while hovering or dragging, controlled by
`showValueOnHover`. It also offers right-click → Enter value / Reset, Enter to
open numeric entry, arrow-key adjustment and JUCE's double-click reset. Configure
`textFromValueFunction` for bubble formatting and `setDoubleClickReturnValue`
from the parameter's actual default. Numeric entry uses **native parameter
units**, with the accepted range displayed in its title, and clamps/snaps to the
slider's range. `commitNumericText` rejects non-finite or malformed values.
Every numeric/keyboard edit emits a complete JUCE slider gesture, including to
`SliderAttachment` listeners. Call `cancelInteraction()` before rebinding or
hiding; pending dialogs/menus cannot then edit a different parameter.

## AHDSR

```xml
<AHDSR name="envelope" x="20" y="230" width="320" height="90"
       padding="10" peakInset="5" sustainWidth="0.2" minimumTimeSpan="100"
       lineColour="#ffc993ec" lineWidth="1.4"
       fillTopColour="#99c993ec" fillBottomColour="#00c993ec"
       guideColour="#ff303030" handleColour="#ffc993ec"
       handleRadius="3.6" hitRadius="10" handleSpacing="10"/>
```

Register an `LMAhdsrComponent` under that name. `Values` and `Ranges` are arrays
in `attack, hold, decay, sustain, release` order; the named `Stage` enum indexes
them. Time stages share the consumer's time unit; sustain is linear amplitude
0–1. Supply ranges with `setRanges`, and drive `setValues` or `setValue` from
message-thread parameter notifications. These setters never emit edit callbacks.

Connect `onGestureStart(Stage)`, `onValueChange(Stage, float)` and
`onGestureEnd(Stage)` to your parameter adapter. JUCE `ParameterAttachment`
provides message-thread notifications and host gesture handling; the envelope
itself does not depend on APVTS or a processor.

- Horizontal dragging adjusts each time stage. Sustain drags vertically; the
  decay endpoint edits decay horizontally and sustain vertically, beginning and
  ending both gestures.
- Stage widths show relative linear duration. The sustain preview occupies
  `sustainWidth` of the plot, not a timed sustain parameter. `minimumTimeSpan`
  prevents an unusable scale when all times are near zero.
- `timeAxis="fixed"` replaces the fitted scale with a static one: attack,
  hold, decay and release each own a quarter of the non-sustain width and are
  placed through their range's normalisation (so a skewed range gives short
  times more room). Editing one stage never rescales the others.
- The time scale is frozen during dragging and fitted again at gesture end.
  `peakInset` reserves headroom within the plot. Overlapping handles are offset
  with connectors, preserving access to zero-duration stages.
- The two peak handles stay visible; other handles appear on hover or focus.
  Left/right arrows select a stage; up/down edit it with complete gestures.
  The accompanying sliders provide accessible numeric editing of every stage.
- Call `cancelGesture()` before detaching bindings. Cancellation ends each
  active gesture once; subsequent drag events are ignored.

Colours, line width, padding, guide colour and handle sizes are styled in XML.
An optional `Effects target="line"` supplies a line glow. `AutoLabel` and
registered labels also accept `letterSpacing`, expressed as a fraction of font
height (0 preserves previous text spacing).

## Tests

`LayoutEffectsTests` includes `Tests/ControlsTests.cpp`: multi-scale hit mapping,
bar/dot geometry, all symbol styles, inner-shadow compositing, collapsed AHDSR
handles, two-axis gestures and cancellation. Run `ctest --test-dir build
--output-on-failure` after building the target.

## Panel colour washes

`Rectangle` also accepts `fill-gradient-type="radial"`, using the same normalized
start/end coordinates and colour-stop syntax as existing linear fills. The start
is the centre and its distance to the end sets the radius. Coordinates retain the
existing bottom-origin Y convention. Use a transparent final stop and layer
rounded rectangles to create soft colour washes without bitmap assets:

```xml
<Rectangle name="wash" x="0" y="0" width="405" height="407" cornerRadius="8"
           fill-gradient-type="radial" fill-gradient-start="0,0.9"
           fill-gradient-end="0.6,0.5"
           fill-gradient-stops="#253b85be:0,#00000000:1"/>
```

The fill is clipped to the rounded shape; gradients without the new `radial`
value retain their existing rendering. `ControlsTests` checks falloff and clipping.

### SVG buttons

Register an `LMSvgButton` against a `SvgButton` XML element. `svg` is relative
to `LayoutManager::assetsFolder`; artwork is retained as vector drawables.
`iconSize` sets the centred square artwork area in layout units.

```xml
<SvgButton name="grid" svg="beats_icons/Grid.svg" x="0" y="0" width="32" height="32"
           iconSize="23" colorOverride="#ff9874ad" colorOverrideHover="#ffc993ec"
           colorOverrideClick="#ff35263c" colorOverrideSelected="#ff35263c"
           backgroundCircle="true" circleDiameter="21" circleColour="#00000000"
           circleColourHover="#227e568f" circleColourSelected="#ffc993ec">
  <Effects target="selected"><DropShadow blur="4" colour="#ffc993ec" opacity="0.65"/></Effects>
</SvgButton>
```

Colour overrides are optional and tint visible SVG fills and strokes while
preserving their opacity. Omit them to retain multicolour artwork. Hover and
selected fall back to the base override; click falls back to selected. Pressed
artwork takes precedence over selected, then hover, then base.
`backgroundCircle` defaults to false. Its colours are `circleColour`,
`circleColourHover`, `circleColourClick`, and `circleColourSelected`; state colours
fall back to `circleColour`. `Effects target="circle"` applies to the unselected
background and `Effects target="selected"` to the selected background. Leave room
inside the component bounds for glow tails. Toggle/radio semantics and callbacks
remain the consumer's responsibility, using the standard JUCE Button API.

## Layered drawing: Group, Ticks, ConicStripes, LayeredKnob, StateButton

`LayoutManager::paintChildren (g, node, context)` paints an element's painted
children in order and recurses into `Group`s; `paintComponent` uses it, so
these work anywhere paint-only elements do.

- `Group x y scale rotation pivotX pivotY opacity rotateWithValue`: offsets,
  zooms and rotates its children (pivot in child units). `rotateWithValue="true"`
  adds the owning control's value angle.
- `Ticks cx cy count startAngle endAngle outerRadius length majorEvery majorLength strokeColour strokeWeight`:
  radial tick marks (angles in degrees, 0 = up, clockwise).
- `ConicStripes x y width height segments colourA colourB startAngle`: a
  knurled disc of alternating wedges.
- Any painted element: `state="on"`, `"!on"`, `"on|over"` paints it only for
  matching states (see the controls below). `hidden="true"` skips it.
- `Line dashPattern="6,4"`; `Rectangle`/`Ellipse` `fill-gradient-angle="160"`
  (CSS `linear-gradient` angle) in place of `fill-gradient-start`/`-end`;
  `Ellipse` gradient fills; shapes with only `<Effects>` paint their shadows.

Controls drawn entirely from their children:

```xml
<LayeredKnob name="gain_knob" x="0" y="0" width="200" height="200"
             startAngle="-135" endAngle="135" dragMode="circular" hitRadius="80">
  <Ellipse x="20" y="20" width="160" height="160" fillColour="#ffcbcac4"/>
  <Group rotateWithValue="true" pivotX="100" pivotY="100">
    <Rectangle x="97" y="30" width="6" height="34" cornerRadius="3" fillColour="#fff7f6f1"/>
  </Group>
</LayeredKnob>

<StateButton name="bypass_btn" x="0" y="0" width="100" height="60" toggles="true">
  <Group state="off"> ... </Group>
  <Group state="on" y="4"> ... </Group>
</StateButton>
```

`LMLayeredKnob` is a `juce::Slider` and `LMStateButton` a `juce::Button`, so
APVTS attachments work. States: `on`/`off` (toggle state), `over`, `down`,
`disabled`. `interactive="false"` makes a StateButton a display (an LED).

Images: `layout.registerImage ("grain", data, size)`, then
`<Image image="grain" x y width height cornerRadius opacity tileWidth tileHeight/>`
stretches the image over the box, or tiles it from the box's origin at
`tileWidth` x `tileHeight` (height defaults to the image's aspect).

Themes: `layout.setTheme ("dark")` reloads the layout for that theme (else
`<JUCELayout defaultTheme="dark">` applies). Any element with `theme="dark"`
(or `"dark|light"`, `"!dark"`) exists only in a matching theme, and a
`<Theme name="dark" .../>` child sets its parent's attributes in that theme:

```xml
<AutoLabel name="title" fillColour="#ff1c1c1a" ...>
  <Theme name="dark" fillColour="#ffdad8cf"/>
</AutoLabel>
<Group theme="dark"> ... </Group>
```

Elements are pruned and attributes set when the layout loads, so code reads
the themed tree as usual; after `setTheme`, re-apply bounds and styles as after
a hot reload (which keeps the theme).

Hot reload: `LMLayoutFileWatcher watcher (layout, file, [this] { /* applyResize, repaint, re-read styles */ });`
polls the file and reloads it on change; an unparseable file is ignored until
the next save.
