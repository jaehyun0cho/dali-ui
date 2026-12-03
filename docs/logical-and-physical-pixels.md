# Logical and Physical Pixels

The dali-ui API documentation marks every screen length with one of three tags. The tag says whether dali-ui
multiplies the value by the effective scale of a View, or whether the value is already in the pixels of the window
surface.

## Definitions

- **Logical pixels** (`@LOGICAL_PIXELS`, shown as **Logical pixels:**): Logical pixels of the View that owns the
  value. dali-ui multiplies the value by that View's effective scale, the window scale times the UI-scale term,
  each time it uses the value, so a later scale change applies by itself. A getter returns the value as set. A
  plain number is not converted for screen density; the _dp, _sdp and _spx literals produce logical pixels.
- **Physical pixels** (`@PHYSICAL_PIXELS`, shown as **Physical pixels:**): Physical pixels of the window surface,
  the units of Actor::Property::SIZE and of touch positions, shared by every View of a window. dali-ui applies no
  scale to the value. Geometry in physical pixels reflects the effective scales in force when it was produced; a
  physical value that dali-ui stores, such as a scroll position, keeps its number when the scale changes.
- **Fixed physical pixels** (`@PHYSICAL_PIXELS_FIXED`, shown as **Fixed physical pixels:**): Physical pixels that
  dali-ui keeps the same at every scale on purpose, such as a blur radius or an input threshold. The effective
  scale never applies to the value.

A number without one of these tags is not a length in pixels: a ratio, a fraction of a size, an opacity, an angle,
a duration, a count, an index, a weight, a scale factor, a normalized or chart data coordinate, a count of image
pixels, or a font size in points, whose own text says how it follows the scale.

The same definitions are in a comment near the top of `dali-ui-foundation/public-api/types/unit.h`, which is
installed with the other headers.

## How dali-ui decides

The tag follows what the code does.

1. dali-ui multiplies the length by a View's effective scale each time it uses it, in the layout or in the shader
   of a visual, or a getter returns such a value as set: logical pixels.
2. Otherwise the length is in the pixel space of the window surface: physical pixels. Measured sizes, arranged
   bounds, the arguments of OnMeasure() and OnArrange(), scroll positions and offsets, drag deltas, touch
   positions, window and surface sizes, the WindowFrame size and geometry, and the `Extension::View` geometry
   setters are physical pixels.
3. A physical length that an application, a style or a default sets, and that dali-ui keeps the same at every
   scale on purpose: fixed physical pixels. Blur radii of GaussianBlurEffect, BackgroundBlurEffect and of a text
   shadow or outline, the tap, pan and pinch gesture distances, the drag-and-drop thresholds and auto-scroll speed,
   the maximum fling distance of a ScrollView and the hit threshold of a ChartView are fixed physical pixels.
   Measurements, such as a window size, a drag delta or a fling velocity, are never fixed.
4. Image and texture pixel counts, such as the desired width and height an image is decoded at, carry no tag; their
   documentation says "image pixels".
5. A value whose kind depends on a mode, such as a flag, a policy or the type of a visual, carries the tag of the
   mode in which it is a length, and one sentence names the other mode, even when the other mode is the default.
   With the default ProportionFlags::ALL a visual offset is a fraction of the View's size, and with
   CornerRadiusPolicy::RELATIVE a corner radius is a fraction of the size; both carry `@LOGICAL_PIXELS` and say so.
   When both modes give a length, the tag names the default mode, or the common one when there is no default: the
   natural size of a visual (Integration::Visual::Base::GetNaturalSize()) is logical pixels, and its text says
   that it is physical pixels for a text visual.

## Reading a tag

- `@param[in] width @LOGICAL_PIXELS The requested width`: pass logical pixels.
- `@return @PHYSICAL_PIXELS The scroll position`: the value comes back in physical pixels.
- A tag right after `@brief` of a declaration without `@param` or `@return` text for the length covers the lengths
  it takes and returns.
- A tag in a class description covers every length of the class: every length of MeasuredSize is in physical
  pixels. LayoutRect has no class tag because it carries both; each use is tagged.
- WRAP_CONTENT and MATCH_PARENT are sentinels, not lengths.
- A font size in logical pixels can also follow the system font size scale; the text control documentation says
  where.
- The generated `*.autogen.h` headers carry no tags.
- In other text, "logical" can also mean reading direction (a logical edge) or layout order.

## Examples

| Value | Tag |
|---|---|
| View requested size and position, minimum and maximum size, margin, padding | logical pixels |
| Layout spacing, FlexLayout basis, GridLength::Absolute(), AbsoluteLayout bounds, LayoutBoundsLength::Pixel() | logical pixels |
| Corner radius (ABSOLUTE), borderline width, View shadow and inner shadow lengths, visual offset and size (absolute) | logical pixels |
| Font sizes in pixels, line height (ABSOLUTE), marquee speed and gap, ScrollView key step and focus peek, PageScrollView page size | logical pixels |
| WindowFrame decoration insets, resize handle sizes and shadow outsets; ChartView paddings, line widths and marker radii | logical pixels |
| View::Measure() constraints and result, Arrange() bounds, LayoutFinishedSignal() rects | physical pixels |
| Scroll positions, drag deltas, touch and drag-and-drop positions, window size, WindowFrame size and geometry | physical pixels |
| GaussianBlurEffect and BackgroundBlurEffect blur radius, text shadow and outline blur radius | fixed physical pixels |
| Tap, pan and pinch gesture distances, drag-and-drop thresholds, ScrollView maximum fling distance, ChartView hit threshold | fixed physical pixels |
| Desired width and height of an image, n-patch border | image pixels (no tag) |

```cpp
using namespace Dali;
using namespace Dali::Ui;

View card = View::New();
card.SetRequestedWidth(200.0_dp);      // logical pixels: twice as wide at an effective scale of 2.0
card.SetPadding(Insets(16, 16, 8, 8)); // logical pixels

ScrollView scroll = ScrollView::New();
scroll.ScrollTo(Vector2(0.0f, 600.0f)); // physical pixels

// Compare a physical value with another physical value, such as the size of a View after layout
// (header is a View in the content of the ScrollView):
const float headerHeight = header.GetProperty<Vector3>(Actor::Property::SIZE).height;
const bool  headerHidden = scroll.GetScrollPosition().y >= headerHeight;
```

## Stored physical values

A physical value that dali-ui keeps, such as the scroll position of a ScrollView, is not converted when the
effective scale changes, so after a scale change the same number can show a different part of the content.
Compare it with other physical values, such as the size of a View after layout, rather than with a design distance.
