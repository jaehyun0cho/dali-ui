/* Copyright (c) 2026 Samsung Electronics Co., Ltd.
 * SPDX-License-Identifier: Apache-2.0
 */
#include <test-harness.h>

extern int UtcDaliDialogShowingBridgeSameHandleEmitsOnceP(void);
extern int UtcDaliDialogShowingBridgeHiddenOffsceneAndRemovalP(void);
extern int UtcDaliDialogShowingBridgeReplacementOrdersSourcesP(void);
extern int UtcDaliDialogShowingBridgeTransferImmediateFalseDeferredTrueP(void);
extern int UtcDaliDialogShowingBridgeRapidHideShowCoalescesLatestP(void);
extern int UtcDaliDialogShowingBridgeCaptureStartStopIsIdempotentP(void);
extern int UtcDaliDialogShowingBridgeWorldAlphaTransitionsP(void);
extern int UtcDaliDialogShowingBridgeCullingTransitionsP(void);
extern int UtcDaliIndependentFocusNotifiedWhenAccessibilityBridgeStartsP(void);
extern int UtcDaliHighlightShowingFalseWhenAncestorHiddenP(void);
extern int UtcDaliHighlightShowingFalseWhenPagePushedOverP(void);
extern int UtcDaliHighlightShowingFalseWhenPagePoppedP(void);
extern int UtcDaliHighlightNoShowingUnderPostedDialogP(void);
extern int UtcDaliHighlightedDialogDismissShowingOnceP(void);
extern int UtcDaliDialogShowingBridgeNavigatorEnterReportsAtEndP(void);
extern int UtcDaliDialogShowingBridgeNavigatorDismissDuringEnterSilentP(void);
extern int UtcDaliHighlightShowingFalseAfterPushTransitionP(void);
extern int UtcDaliNavigatorPushEmitsFocusedForIncomingP(void);

// Separate opt-in transport tests: no generated normal-suite header and no
// adaptor-internal/GIO dependency added to the normal Components executable.
static testcase tc_array[] = {
  {"UtcDaliDialogShowingBridgeSameHandleEmitsOnceP", UtcDaliDialogShowingBridgeSameHandleEmitsOnceP, nullptr, nullptr},
  {"UtcDaliDialogShowingBridgeHiddenOffsceneAndRemovalP", UtcDaliDialogShowingBridgeHiddenOffsceneAndRemovalP, nullptr, nullptr},
  {"UtcDaliDialogShowingBridgeReplacementOrdersSourcesP", UtcDaliDialogShowingBridgeReplacementOrdersSourcesP, nullptr, nullptr},
  {"UtcDaliDialogShowingBridgeTransferImmediateFalseDeferredTrueP", UtcDaliDialogShowingBridgeTransferImmediateFalseDeferredTrueP, nullptr, nullptr},
  {"UtcDaliDialogShowingBridgeRapidHideShowCoalescesLatestP", UtcDaliDialogShowingBridgeRapidHideShowCoalescesLatestP, nullptr, nullptr},
  {"UtcDaliDialogShowingBridgeCaptureStartStopIsIdempotentP", UtcDaliDialogShowingBridgeCaptureStartStopIsIdempotentP, nullptr, nullptr},
  {"UtcDaliDialogShowingBridgeWorldAlphaTransitionsP", UtcDaliDialogShowingBridgeWorldAlphaTransitionsP, nullptr, nullptr},
  {"UtcDaliDialogShowingBridgeCullingTransitionsP", UtcDaliDialogShowingBridgeCullingTransitionsP, nullptr, nullptr},
  {"UtcDaliIndependentFocusNotifiedWhenAccessibilityBridgeStartsP", UtcDaliIndependentFocusNotifiedWhenAccessibilityBridgeStartsP, nullptr, nullptr},
  {"UtcDaliHighlightShowingFalseWhenAncestorHiddenP", UtcDaliHighlightShowingFalseWhenAncestorHiddenP, nullptr, nullptr},
  {"UtcDaliHighlightShowingFalseWhenPagePushedOverP", UtcDaliHighlightShowingFalseWhenPagePushedOverP, nullptr, nullptr},
  {"UtcDaliHighlightShowingFalseWhenPagePoppedP", UtcDaliHighlightShowingFalseWhenPagePoppedP, nullptr, nullptr},
  {"UtcDaliHighlightNoShowingUnderPostedDialogP", UtcDaliHighlightNoShowingUnderPostedDialogP, nullptr, nullptr},
  {"UtcDaliHighlightedDialogDismissShowingOnceP", UtcDaliHighlightedDialogDismissShowingOnceP, nullptr, nullptr},
  {"UtcDaliDialogShowingBridgeNavigatorEnterReportsAtEndP", UtcDaliDialogShowingBridgeNavigatorEnterReportsAtEndP, nullptr, nullptr},
  {"UtcDaliDialogShowingBridgeNavigatorDismissDuringEnterSilentP", UtcDaliDialogShowingBridgeNavigatorDismissDuringEnterSilentP, nullptr, nullptr},
  {"UtcDaliHighlightShowingFalseAfterPushTransitionP", UtcDaliHighlightShowingFalseAfterPushTransitionP, nullptr, nullptr},
  {"UtcDaliNavigatorPushEmitsFocusedForIncomingP", UtcDaliNavigatorPushEmitsFocusedForIncomingP, nullptr, nullptr},
  {nullptr, nullptr, nullptr, nullptr}};

int main(int argc, char* const argv[])
{
  return TestHarness::RunTests(argc, argv, tc_array);
}
