/* TAROT ORACLE: the kennel feature (plugin kind 3). Clock mode T2 page + the Shift + T2 shortcut.
 * Claims page:t2 (it replaces the core's "coming soon" placeholder there) and key:clock:shift+t2, so the workshop
 * warns before it clashes with another plugin. No audio-thread code: it loads into the cold tier (plugin.json).
 * Copyright (C) 2026 Nola Drift. GPL-3.0-or-later with the OP-1 firmware permission (see LICENSE). */
#include "tarot.h"
#include "op1_feature.h"

extern const op1_screen_t SCREEN_tarot;
void tarot_push(int knob);
void tarot_turn(int knob, int delta);
int tarot_input_key(int code, int pressed, int shift, int mode);

/* every key and encoder event, before the core's pages: only T2 is ever looked at (Shift + T2 in clock mode) */
static int ta_input(const op1_input *in)
{
    if (in->type != OP1_IN_KEY) return 0;
    return tarot_input_key(in->code, in->pressed, in->shift, in->mode);
}

static const op1_page_t ta_page = { 2, "usbout.svg", &SCREEN_tarot, tarot_push, tarot_turn };   /* empty svg: drawn in code */
static const char *const ta_claims[] = { "page:t2", "key:clock:shift+t2", 0 };

const op1_feature_t FEATURE_tarot = {
    .api = OP1_FEATURE_API,
    .priority = 900,
    .name = "tarot",
    .page = &ta_page,
    .input = ta_input,
    .claims = ta_claims,
};
