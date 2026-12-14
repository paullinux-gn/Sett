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

#include <config.h>

#include "cc-ui-util.h"

#include <glib/gi18n.h>

gboolean
cc_util_keynav_propagate_vertical (GtkWidget *self, GtkDirectionType direction)
{
    GtkWidget *root = GTK_WIDGET (gtk_widget_get_root (self));

    if (root == NULL)
        return FALSE;

    switch (direction) {
    case GTK_DIR_UP:
        return gtk_widget_child_focus (root, GTK_DIR_TAB_BACKWARD);
    case GTK_DIR_DOWN:
        return gtk_widget_child_focus (root, GTK_DIR_TAB_FORWARD);
    default:
        return FALSE;
    }
}

gboolean
cc_util_keynav_propagate_up (GtkWidget *self, GtkDirectionType direction)
{
    GtkWidget *root = GTK_WIDGET (gtk_widget_get_root (self));

    if (root == NULL)
        return FALSE;

    switch (direction) {
    case GTK_DIR_UP:
        return gtk_widget_child_focus (root, GTK_DIR_TAB_BACKWARD);
    default:
        return FALSE;
    }
}

static gboolean
setting_to_choice (GValue *value, GVariant *variant, gpointer data)
{
    const CcSettingOption *options = data;
    const char *current = g_variant_get_string (variant, NULL);

    for (guint i = 0; options[i].value != NULL; i++) {
        if (g_str_equal (options[i].value, current)) {
            g_value_set_uint (value, i);
            return TRUE;
        }
    }

    g_value_set_uint (value, GTK_INVALID_LIST_POSITION);
    return TRUE;
}

static GVariant *
choice_to_setting (const GValue *value, const GVariantType *type, gpointer data)
{
    const CcSettingOption *options = data;
    guint selected = g_value_get_uint (value);

    for (guint i = 0; options[i].value != NULL; i++) {
        if (i == selected)
            return g_variant_new_string (options[i].value);
    }

    return NULL;
}

void
cc_combo_row_bind_setting (AdwComboRow           *row,
                           GSettings             *settings,
                           const char            *key,
                           const CcSettingOption *options)
{
    g_autoptr(GtkStringList) model = gtk_string_list_new (NULL);

    for (guint i = 0; options[i].value != NULL; i++)
        gtk_string_list_append (model, _(options[i].label));

    adw_combo_row_set_model (row, G_LIST_MODEL (model));
    g_settings_bind_with_mapping (settings, key, row, "selected", G_SETTINGS_BIND_DEFAULT,
                                  setting_to_choice, choice_to_setting, (gpointer) options, NULL);
}

gboolean
cc_settings_bind_if_available (const char *schema_id,
                               const char *key,
                               gpointer    object,
                               const char *property)
{
    GSettingsSchemaSource *source = g_settings_schema_source_get_default ();
    g_autoptr(GSettingsSchema) schema = g_settings_schema_source_lookup (source, schema_id, TRUE);
    g_autoptr(GSettings) settings = NULL;

    if (!schema || !g_settings_schema_has_key (schema, key)) {
        gtk_widget_set_visible (GTK_WIDGET (object), FALSE);
        return FALSE;
    }

    settings = g_settings_new_full (schema, NULL, NULL);
    g_settings_bind (settings, key, object, property, G_SETTINGS_BIND_DEFAULT);
    return TRUE;
}
