#pragma once

/*
 * Copyright (c) 2026 Samsung Electronics Co., Ltd.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 */

// INTERNAL INCLUDES
#include <dali-ui-foundation/public-api/dali-ui-common.h>

/*
 * Pixel tags of the API documentation
 *
 * The API documentation marks every screen length -- a size, position, offset, distance, radius, thickness,
 * spacing, or a speed in pixels per unit of time -- with one of the three tags below, written as the first token
 * of the description it qualifies.
 *
 * @LOGICAL_PIXELS Logical pixels of the View that owns the value. dali-ui multiplies the value by that View's
 * effective scale, the window scale times the UI-scale term, each time it uses the value, so a later scale change
 * applies by itself. A getter returns the value as set. A plain number is not converted for screen density; the
 * _dp, _sdp and _spx literals produce logical pixels.
 *
 * @PHYSICAL_PIXELS Physical pixels of the window surface, the units of Actor::Property::SIZE and of touch
 * positions, shared by every View of a window. dali-ui applies no scale to the value. Geometry in physical pixels
 * reflects the effective scales in force when it was produced; a physical value that dali-ui stores, such as a
 * scroll position, keeps its number when the scale changes.
 *
 * @PHYSICAL_PIXELS_FIXED Physical pixels that dali-ui keeps the same at every scale on purpose, such as a blur
 * radius or an input threshold. The effective scale never applies to the value.
 *
 * A number without one of these tags is not a length in pixels: a ratio, a fraction of a size, an opacity, an
 * angle, a duration, a count, an index, a weight, a scale factor, a normalized or chart data coordinate, a count of
 * image pixels, or a font size in points, whose own text says how it follows the scale.
 *
 * Reading a tag: a tag right after @brief of a declaration without @param or @return text for the length covers the
 * lengths it takes and returns. A tag in a class description covers every length of the class (MeasuredSize is in
 * physical pixels). When a mode makes the value a fraction or a multiplier, or when it follows another factor such
 * as the system font size scale, the text after the tag says so. WRAP_CONTENT and MATCH_PARENT are sentinels, not
 * lengths. The generated *.autogen.h headers carry no tags. In other text, "logical" can also mean reading
 * direction (a logical edge) or layout order.
 *
 * The guide "Logical and Physical Pixels" of the API documentation, docs/logical-and-physical-pixels.md in the
 * dali-ui repository, has examples.
 */

namespace DALI_NAMESPACE
{

namespace Ui
{

/**
 * @brief Converts an integer spx value to logical pixels.
 * @SINCE_3_0.0
 * @details The input value is multiplied by a scaling-factor configured via UiConfig.
 *
 * @pre UiConfig::Apply() must have been called before using this operator.
 *      An assertion failure is triggered if UiConfig has not been initialized.
 * @warning Do NOT use this operator to initialize static or global variables.
 *          Static initialization order is undefined across translation units,
 *          so UiConfig::Apply() may not have been called yet at that point.
 *          Use lazy initialization or compute values at first access instead.
 *
 * @param v The value in spx (e.g. 35_spx)
 * @return @LOGICAL_PIXELS The converted value.
 */
DALI_UI_API float operator"" _spx(unsigned long long int v);

/**
 * @brief Converts a floating-point spx value to logical pixels.
 * @SINCE_3_0.0
 * @details The input value is multiplied by a scaling-factor configured via UiConfig.
 *
 * @pre UiConfig::Apply() must have been called before using this operator.
 *      An assertion failure is triggered if UiConfig has not been initialized.
 * @warning Do NOT use this operator to initialize static or global variables.
 *          Static initialization order is undefined across translation units,
 *          so UiConfig::Apply() may not have been called yet at that point.
 *          Use lazy initialization or compute values at first access instead.
 *
 * @param v The value in spx (e.g. 35.0_spx)
 * @return @LOGICAL_PIXELS The converted value.
 */
DALI_UI_API float operator"" _spx(long double v);

/**
 * @brief Converts an integer dp value to logical pixels.
 * @SINCE_3_0.0
 * @details The input value is computed with dpi and baseline-dpi configured via UiConfig.
 *
 * @pre UiConfig::Apply() must have been called before using this operator.
 *      An assertion failure is triggered if UiConfig has not been initialized.
 * @warning Do NOT use this operator to initialize static or global variables.
 *          Static initialization order is undefined across translation units,
 *          so UiConfig::Apply() may not have been called yet at that point.
 *          Use lazy initialization or compute values at first access instead.
 *
 * @param v The value in dp (e.g. 35_dp)
 * @return @LOGICAL_PIXELS The converted value.
 */
DALI_UI_API float operator"" _dp(unsigned long long int v);

/**
 * @brief Converts a floating-point dp value to logical pixels.
 * @SINCE_3_0.0
 * @details The input value is computed with dpi and baseline-dpi configured via UiConfig.
 *
 * @pre UiConfig::Apply() must have been called before using this operator.
 *      An assertion failure is triggered if UiConfig has not been initialized.
 * @warning Do NOT use this operator to initialize static or global variables.
 *          Static initialization order is undefined across translation units,
 *          so UiConfig::Apply() may not have been called yet at that point.
 *          Use lazy initialization or compute values at first access instead.
 *
 * @param v The value in dp (e.g. 35.0_dp)
 * @return @LOGICAL_PIXELS The converted value.
 */
DALI_UI_API float operator"" _dp(long double v);

/**
 * @brief Converts an integer sdp value to logical pixels.
 * @SINCE_3_0.0
 * @details The input value is computed with dpi, baseline-dpi and scaling-factor
 *          configured via UiConfig.
 *
 * @pre UiConfig::Apply() must have been called before using this operator.
 *      An assertion failure is triggered if UiConfig has not been initialized.
 * @warning Do NOT use this operator to initialize static or global variables.
 *          Static initialization order is undefined across translation units,
 *          so UiConfig::Apply() may not have been called yet at that point.
 *          Use lazy initialization or compute values at first access instead.
 *
 * @param v The value in sdp (e.g. 35_sdp)
 * @return @LOGICAL_PIXELS The converted value.
 */
DALI_UI_API float operator"" _sdp(unsigned long long int v);

/**
 * @brief Converts a floating-point sdp value to logical pixels.
 * @SINCE_3_0.0
 * @details The input value is computed with dpi, baseline-dpi and scaling-factor
 *          configured via UiConfig.
 *
 * @pre UiConfig::Apply() must have been called before using this operator.
 *      An assertion failure is triggered if UiConfig has not been initialized.
 * @warning Do NOT use this operator to initialize static or global variables.
 *          Static initialization order is undefined across translation units,
 *          so UiConfig::Apply() may not have been called yet at that point.
 *          Use lazy initialization or compute values at first access instead.
 *
 * @param v The value in sdp (e.g. 35.0_sdp)
 * @return @LOGICAL_PIXELS The converted value.
 */
DALI_UI_API float operator"" _sdp(long double v);

} // namespace Ui

} //namespace DALI_NAMESPACE
