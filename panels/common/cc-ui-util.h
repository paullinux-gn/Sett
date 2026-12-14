/* -*- Mode: C; tab-width: 2; indent-tabs-mode: nil; c-basic-offset: 2 -*-
 *
 * Copyright (C) 2024 Adrien Plazas <aplazas@gnome.org>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see <http://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <adwaita.h>

gboolean cc_util_keynav_propagate_vertical (GtkWidget *self, GtkDirectionType direction);
gboolean cc_util_keynav_propagate_up (GtkWidget *self, GtkDirectionType direction);

typedef struct {
    const char *value;
    const char *label;
} CcSettingOption;

void cc_combo_row_bind_setting (AdwComboRow            *row,
                                GSettings              *settings,
                                const char             *key,
                                const CcSettingOption  *options);
gboolean cc_settings_bind_if_available (const char *schema_id,
                                       const char *key,
                                       gpointer    object,
                                       const char *property);
