/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <config.h>
#include <glib/gi18n.h>

#include "cc-interface-dialog.h"

static AdwComboRow *
add_choice (AdwPreferencesGroup *group,
            GSettings          *settings,
            const char         *key,
            const char         *title,
            const char * const *choices)
{
    AdwComboRow *row = ADW_COMBO_ROW (adw_combo_row_new ());
    g_autoptr(GtkStringList) model = gtk_string_list_new (choices);

    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), title);
    adw_combo_row_set_model (row, G_LIST_MODEL (model));
    g_settings_bind (settings, key, row, "selected", G_SETTINGS_BIND_DEFAULT);
    adw_preferences_group_add (group, GTK_WIDGET (row));
    return row;
}

static void
add_number (AdwPreferencesGroup *group,
            GSettings          *settings,
            const char         *key,
            const char         *title,
            double              min,
            double              max)
{
    GtkAdjustment *adjustment = gtk_adjustment_new (min, min, max, 1, 5, 0);
    AdwSpinRow *row = ADW_SPIN_ROW (adw_spin_row_new (adjustment, 1, 0));

    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), title);
    g_settings_bind (settings, key, row, "value", G_SETTINGS_BIND_DEFAULT);
    adw_preferences_group_add (group, GTK_WIDGET (row));
}

static gboolean
blur_style_is_custom (GBinding     *binding,
                      const GValue *value,
                      GValue       *result,
                      gpointer      user_data)
{
    g_value_set_boolean (result, g_value_get_uint (value) == 4);
    return TRUE;
}

void
cc_interface_dialog_present (GtkWidget *parent)
{
    const char *schemes[] = { _("Follow System"), _("Light"), _("Dark"), _("Dark and Light"), NULL };
    const char *blur_styles[] = { _("Off"), _("Subtle"), _("Glass"), _("Frosted"), _("Custom"), NULL };
    g_autoptr(GSettings) settings = g_settings_new ("io.github.paullinux_gn.Sett.Interface");
    AdwPreferencesDialog *dialog = ADW_PREFERENCES_DIALOG (adw_preferences_dialog_new ());
    AdwPreferencesPage *page = ADW_PREFERENCES_PAGE (adw_preferences_page_new ());
    AdwPreferencesGroup *appearance = ADW_PREFERENCES_GROUP (adw_preferences_group_new ());
    AdwPreferencesGroup *transparency = ADW_PREFERENCES_GROUP (adw_preferences_group_new ());
    AdwPreferencesGroup *custom = ADW_PREFERENCES_GROUP (adw_preferences_group_new ());
    AdwComboRow *blur_style;
    AdwSwitchRow *menu_blur = ADW_SWITCH_ROW (adw_switch_row_new ());

    adw_dialog_set_title (ADW_DIALOG (dialog), _("Sett Interface"));
    adw_preferences_dialog_set_search_enabled (dialog, FALSE);
    adw_preferences_dialog_add (dialog, page);

    adw_preferences_group_set_title (appearance, _("Appearance"));
    adw_preferences_group_set_description (appearance, _("These settings apply only to Sett."));
    add_choice (appearance, settings, "color-scheme", _("Color Scheme"), schemes);
    adw_preferences_page_add (page, appearance);

    adw_preferences_group_set_title (transparency, _("Transparency and Blur"));
    adw_preferences_group_set_description (transparency,
        _("Blurs the desktop behind the sidebar and the area around the content pane. Desktop blur requires compositor support."));
    blur_style = add_choice (transparency, settings, "blur-style", _("Blur Preset"), blur_styles);
    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (menu_blur), _("Blur Menus"));
    g_settings_bind (settings, "blur-menus", menu_blur, "active", G_SETTINGS_BIND_DEFAULT);
    adw_preferences_group_add (transparency, GTK_WIDGET (menu_blur));
    adw_preferences_page_add (page, transparency);

    adw_preferences_group_set_title (custom, _("Custom Blur"));
    add_number (custom, settings, "blur-opacity", _("Opacity (%)"), 0, 100);
    add_number (custom, settings, "blur-strength", _("Blur Strength"), 0, 40);
    g_object_bind_property_full (blur_style, "selected", custom, "visible", G_BINDING_SYNC_CREATE,
                                 blur_style_is_custom, NULL, NULL, NULL);
    adw_preferences_page_add (page, custom);
    adw_dialog_present (ADW_DIALOG (dialog), parent);
}
