/* SPDX-License-Identifier: GPL-3.0-or-later */

#pragma once

#include <adwaita.h>

typedef enum {
    CC_THEME_CURSOR,
    CC_THEME_ICON,
    CC_THEME_GTK,
} CcThemeType;

void cc_background_bind_theme (AdwComboRow *row, GSettings *settings, const char *key, CcThemeType type);
void cc_background_bind_font (GtkFontDialogButton *button, GSettings *settings, const char *key);
