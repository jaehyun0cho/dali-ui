# Pixel Tag Rules

These rules keep logical pixels, physical pixels and fixed physical pixels apart in the dali-ui API documentation.

## Rule: Tag Every Documented Screen Length

- Status: required
- Scope: public-api, extension-api, integration-api, docs
- Applies To: Every parameter, return value, out parameter, data member, constant, registered property, and
  signal or callback parameter that is a screen length (a size, position, offset, distance, radius, thickness,
  spacing, or a speed in pixels per unit of time) in the headers of `dali-ui-foundation/public-api`,
  `dali-ui-foundation/extension-api`, `dali-ui-foundation/integration-api`, `dali-ui-components/public-api` and
  `dali-ui-components/integration-api`.

### Intent

dali-core works in physical pixels everywhere. dali-ui mixes those with logical pixels that it multiplies by the
effective scale of a View later, and with physical lengths that it keeps the same at every scale on purpose. A tag
on each length keeps people and tools from passing one where another is expected.

- `@LOGICAL_PIXELS`: Logical pixels of the View that owns the value. dali-ui multiplies the value by that View's
  effective scale, the window scale times the UI-scale term, each time it uses the value, so a later scale change
  applies by itself. A getter returns the value as set. A plain number is not converted for screen density; the
  _dp, _sdp and _spx literals produce logical pixels.
- `@PHYSICAL_PIXELS`: Physical pixels of the window surface, the units of Actor::Property::SIZE and of touch
  positions, shared by every View of a window. dali-ui applies no scale to the value. Geometry in physical pixels
  reflects the effective scales in force when it was produced; a physical value that dali-ui stores, such as a
  scroll position, keeps its number when the scale changes.
- `@PHYSICAL_PIXELS_FIXED`: Physical pixels that dali-ui keeps the same at every scale on purpose, such as a blur
  radius or an input threshold. The effective scale never applies to the value.
- A number without one of these tags is not a length in pixels: a ratio, a fraction of a size, an opacity, an
  angle, a duration, a count, an index, a weight, a scale factor, a normalized or chart data coordinate, a count of
  image pixels, or a font size in points, whose own text says how it follows the scale.

The same definitions are in `docs/logical-and-physical-pixels.md`, in a comment near the top of the installed
header `dali-ui-foundation/public-api/types/unit.h` and in `DEFINITIONS` of `scripts/check-pixel-tags.py`. Change
all four together, and check the paraphrases in `wiki/Ui-Scale.md`, `wiki/Unit-&-Scale.md`, `wiki/ScrollView.md`
and their Korean twins.

The tag follows what the code does, not what it should do. Decide in this order:

1. dali-ui multiplies the value by a View's effective scale each time it uses it, in the layout or in the shader of
   a visual, or a getter returns such a value as set: `@LOGICAL_PIXELS`.
2. Otherwise it is in the window surface's pixel space: `@PHYSICAL_PIXELS` (measured sizes, arranged bounds,
   OnMeasure and OnArrange arguments, scroll positions and offsets, drag deltas, touch positions, window and
   surface sizes, `Extension::View` geometry setters, animation geometry that takes rendered values).
3. A physical length that an application, a style or a default sets and that dali-ui keeps the same at every scale
   on purpose: `@PHYSICAL_PIXELS_FIXED` (blur radii that do not follow the scale, input, gesture and hit
   thresholds, the maximum fling distance). Measurements, such as a window size, a drag delta or a fling velocity,
   are never fixed.
4. Image or texture pixel counts (decode sizes, framebuffer sizes): no tag; write "image pixels".
5. A value whose kind depends on a mode (a flag, a policy, the type of a visual): the tag of the mode in which it is
   a length, and one sentence that names the other mode, even when the other mode is the default (a proportional
   visual offset under the default ProportionFlags::ALL, a RELATIVE corner radius). When both modes give a length,
   the tag names the default mode, or the common one when there is no default, and the sentence the other one (the
   natural size of a visual from Integration::Visual::Base::GetNaturalSize(): logical pixels, and physical pixels
   for a text visual).

A font size in logical pixels may also follow the system font size scale; its text says so where it applies.

### Preferred

```cpp
/**
 * @brief Sets the requested width.
 * @param[in] width @LOGICAL_PIXELS The requested width, or WRAP_CONTENT / MATCH_PARENT
 */
void SetRequestedWidth(float width);

/**
 * @brief Gets the scroll position.
 * @return @PHYSICAL_PIXELS The current scroll position
 */
Vector2 GetScrollPosition() const;

/**
 * @brief Sets the blur radius.
 * @param[in] blurRadius @PHYSICAL_PIXELS_FIXED The radius of the Gaussian kernel
 */
void SetBlurRadius(uint32_t blurRadius);

float x; ///< @PHYSICAL_PIXELS X position

/// @brief @LOGICAL_PIXELS Title font size. Must be finite and non-negative.
float GetTitleFontSize() const;
```

- Exactly one tag, written as the first token of the description it qualifies. A declaration documented only by a
  brief carries the tag right after `@brief`; it then covers the lengths the declaration takes and returns.
- A Set/Get pair uses the same tag.
- One class-description line tags a type whose lengths have one meaning in every use (MeasuredSize: physical
  pixels).
- Text after the tag does not contradict it, does not repeat a unit ("in pixels", "pixel value", "logical
  pixels") and uses no older word for these kinds ("natural", "rendered", "surface" or "world" units or pixels).
- Words: "logical pixels", "physical pixels", "fixed physical pixels", "image pixels". Use "unit" only for the dp,
  spx and sdp literals and for existing API names (LayoutBoundsUnit, Gradient::Units, Text::Reveal::Unit).

### Avoid

```cpp
// No tag: the reader cannot tell what to pass.
void SetKeyScrollStep(float step);

// Two tags, or a tag that contradicts the text:
/// @param[in] width @LOGICAL_PIXELS @PHYSICAL_PIXELS The width in physical pixels
```

- No tag, two tags, a tag after other words, or an unknown `@..._PIXELS` word.
- A tag on a value that is not a length in pixels (see the untagged sentence above) or on image pixels.
- Telling applications to divide by `Extension::View::GetEffectiveLayoutScale()`.
- Hand edits in generated `*.autogen.h` headers.

### Exceptions

- Overrides documented with `@copydoc`, and undocumented overrides, inherit the base tag.
- A type used with both kinds (LayoutRect) gets no class tag; each use is tagged.
- False positives of the checker, and lengths deliberately left untagged for now, live in its `ALLOWLIST` with one
  reason each. An undocumented property index that only mirrors a documented index of the same name is
  allowlisted; the documented index carries the tag.
- Headers listed in `PENDING_TEXT_OWNER_REVIEW` of the checker are skipped as a whole until their owner reviews the
  tags; the list gives the reason.
- Private members, `@cond` blocks and `Internal` namespaces are not checked.
- Generated `*.autogen.h` headers are part of the API documentation but are not checked: their generator does not
  write tags, so their lengths are untagged.

### Validation

```sh
python3 scripts/check-pixel-tags.py --all
python3 scripts/check-pixel-tags.py --diff origin/devel
python3 scripts/check-pixel-tags.py --self-test
```

The script finds candidates by C++ type and name: a hit can be a false positive, and a length with an unusual type
(for example `uint32_t blurRadius`) can be missed, so review new length APIs by hand as well. `--all` also reports a stale allowlist entry and a copy of
the definitions that differs from `DEFINITIONS` in the script or, in `unit.h`, does not follow its tag. The guide
`docs/logical-and-physical-pixels.md` has examples.
