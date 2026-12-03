/* TAROT ORACLE: the kennel feature (plugin kind 3). A Help view, after Oblique Strategies in the Shift + Help cycle.
 * Claims view:tarot, so the workshop warns before it clashes with another plugin. Needs Hundekraft 3.4 (3.3.2 has
 * room for one view only, and Oblique Strategies takes it). No audio-thread code: it loads into the cold tier
 * (plugin.json). Copyright (C) 2026 Nola Drift. GPL-3.0-or-later with the OP-1 firmware permission (see LICENSE). */
#include "tarot.h"
#include "op1_feature.h"

extern const op1_screen_t SCREEN_tarot;
void tarot_push(int knob);
void tarot_turn(int knob, int delta);

/* tkey is ignored for a view: 0 */
static const op1_page_t ta_page = { 0, "usbout.svg", &SCREEN_tarot, tarot_push, tarot_turn };   /* empty svg: drawn in code */
static const char *const ta_claims[] = { "view:tarot", 0 };

const op1_feature_t FEATURE_tarot = {
    .api = OP1_FEATURE_API,
    .priority = 1100,                                       /* lower comes first: after Oblique (1000) */
    .name = "tarot",
    .view = &ta_page,
    .claims = ta_claims,
};
