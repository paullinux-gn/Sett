/* SPDX-License-Identifier: GPL-3.0-or-later */

#pragma once

#include <gtk/gtk.h>

#define CC_TYPE_SEGMENTED_SCALE (cc_segmented_scale_get_type ())
G_DECLARE_FINAL_TYPE (CcSegmentedScale, cc_segmented_scale, CC, SEGMENTED_SCALE, GtkScale)
