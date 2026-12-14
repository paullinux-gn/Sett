/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "cc-background-preferences.h"

static gboolean
theme_path_exists (const char *base, const char *name, const char *file, GFileTest test)
{
    g_autofree char *path = g_build_filename (base, name, file, NULL);

    return g_file_test (path, test);
}

static gboolean
is_icon_theme (const char *base, const char *name)
{
    g_autofree char *index = g_build_filename (base, name, "index.theme", NULL);
    g_autoptr(GKeyFile) key_file = g_key_file_new ();

    return g_key_file_load_from_file (key_file, index, G_KEY_FILE_NONE, NULL) &&
           g_key_file_has_key (key_file, "Icon Theme", "Directories", NULL) &&
           !g_key_file_get_boolean (key_file, "Icon Theme", "Hidden", NULL);
}

static void
collect_themes (GPtrArray *themes, const char *base, CcThemeType type)
{
    g_autoptr(GDir) directory = g_dir_open (base, 0, NULL);
    const char *name;

    if (!directory)
        return;

    while ((name = g_dir_read_name (directory))) {
        gboolean is_theme = FALSE;

        if (!g_utf8_validate (name, -1, NULL) || name[0] == '.' ||
            g_ptr_array_find_with_equal_func (themes, name, g_str_equal, NULL))
            continue;

        switch (type) {
        case CC_THEME_CURSOR:
            is_theme = theme_path_exists (base, name, "cursors", G_FILE_TEST_IS_DIR);
            break;
        case CC_THEME_ICON:
            is_theme = is_icon_theme (base, name);
            break;
        case CC_THEME_GTK:
            is_theme = theme_path_exists (base, name, "gtk-3.0/gtk.css", G_FILE_TEST_IS_REGULAR) ||
                       theme_path_exists (base, name, "gtk-4.0/gtk.css", G_FILE_TEST_IS_REGULAR);
            break;
        }

        if (is_theme)
            g_ptr_array_add (themes, g_strdup (name));
    }
}

static gboolean
theme_to_selection (GValue *value, GVariant *variant, gpointer data)
{
    GtkStringList *model = data;
    const char *theme = g_variant_get_string (variant, NULL);
    guint n_items = g_list_model_get_n_items (G_LIST_MODEL (model));

    for (guint i = 0; i < n_items; i++) {
        if (g_str_equal (theme, gtk_string_list_get_string (model, i))) {
            g_value_set_uint (value, i);
            return TRUE;
        }
    }

    /* Keep a custom or externally selected theme visible even if it is not installed. */
    gtk_string_list_append (model, theme);
    g_value_set_uint (value, n_items);
    return TRUE;
}

static GVariant *
selection_to_theme (const GValue *value, const GVariantType *type, gpointer data)
{
    const char *theme = gtk_string_list_get_string (GTK_STRING_LIST (data), g_value_get_uint (value));

    return theme ? g_variant_new_string (theme) : NULL;
}

static int
compare_theme_names (gconstpointer left, gconstpointer right)
{
    return g_utf8_collate (left, right);
}

static void
setup_icon_sample (GtkSignalListItemFactory *factory, GtkListItem *item)
{
    GtkWidget *box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *label = gtk_label_new (NULL);

    gtk_label_set_ellipsize (GTK_LABEL (label), PANGO_ELLIPSIZE_END);
    gtk_label_set_xalign (GTK_LABEL (label), 0);
    gtk_box_append (GTK_BOX (box), gtk_image_new ());
    gtk_box_append (GTK_BOX (box), label);
    gtk_list_item_set_child (item, box);
}

static void
bind_icon_sample (GtkSignalListItemFactory *factory, GtkListItem *item)
{
    GtkWidget *box = gtk_list_item_get_child (item);
    const char *name = gtk_string_object_get_string (GTK_STRING_OBJECT (gtk_list_item_get_item (item)));
    g_autoptr(GtkIconTheme) theme = gtk_icon_theme_new ();
    g_autoptr(GtkIconPaintable) icon = NULL;

    gtk_icon_theme_set_theme_name (theme, g_str_equal (name, "default") ? NULL : name);
    icon = gtk_icon_theme_lookup_icon (theme, "folder", NULL, 16, gtk_widget_get_scale_factor (box),
                                      gtk_widget_get_direction (box), 0);
    gtk_image_set_from_paintable (GTK_IMAGE (gtk_widget_get_first_child (box)), GDK_PAINTABLE (icon));
    gtk_label_set_label (GTK_LABEL (gtk_widget_get_last_child (box)), name);
}

void
cc_background_bind_theme (AdwComboRow *row, GSettings *settings, const char *key, CcThemeType type)
{
    const char *directory = type == CC_THEME_GTK ? "themes" : "icons";
    const char *legacy_directory = type == CC_THEME_GTK ? ".themes" : ".icons";
    const char * const *system_dirs = g_get_system_data_dirs ();
    g_autoptr(GPtrArray) names = g_ptr_array_new_null_terminated (0, g_free, TRUE);
    g_autofree char *legacy_path = g_build_filename (g_get_home_dir (), legacy_directory, NULL);
    g_autofree char *user_path = g_build_filename (g_get_user_data_dir (), directory, NULL);
    g_autofree char *default_theme = NULL;
    g_autoptr(GVariant) default_value = g_settings_get_default_value (settings, key);
    GtkStringList *model;

    default_theme = g_variant_dup_string (default_value, NULL);
    g_ptr_array_add (names, g_steal_pointer (&default_theme));
    if (type == CC_THEME_GTK && !g_ptr_array_find_with_equal_func (names, "Adwaita", g_str_equal, NULL))
        g_ptr_array_add (names, g_strdup ("Adwaita"));

    collect_themes (names, legacy_path, type);
    collect_themes (names, user_path, type);
    for (guint i = 0; system_dirs[i] != NULL; i++) {
        g_autofree char *path = g_build_filename (system_dirs[i], directory, NULL);
        collect_themes (names, path, type);
    }

    g_ptr_array_sort_values (names, compare_theme_names);
    model = gtk_string_list_new ((const char * const *) names->pdata);
    if (type == CC_THEME_ICON) {
        g_autoptr(GtkListItemFactory) factory = gtk_signal_list_item_factory_new ();

        g_signal_connect (factory, "setup", G_CALLBACK (setup_icon_sample), NULL);
        g_signal_connect (factory, "bind", G_CALLBACK (bind_icon_sample), NULL);
        adw_combo_row_set_factory (row, factory);
    }
    adw_combo_row_set_model (row, G_LIST_MODEL (model));
    g_settings_bind_with_mapping (settings, key, row, "selected", G_SETTINGS_BIND_DEFAULT,
                                  theme_to_selection, selection_to_theme, model, g_object_unref);
}

static gboolean
setting_to_font (GValue *value, GVariant *variant, gpointer data)
{
    g_value_take_boxed (value, pango_font_description_from_string (g_variant_get_string (variant, NULL)));
    return TRUE;
}

static GVariant *
font_to_setting (const GValue *value, const GVariantType *type, gpointer data)
{
    const PangoFontDescription *font = g_value_get_boxed (value);

    return font ? g_variant_new_take_string (pango_font_description_to_string (font)) : NULL;
}

void
cc_background_bind_font (GtkFontDialogButton *button, GSettings *settings, const char *key)
{
    g_autoptr(GtkFontDialog) dialog = gtk_font_dialog_new ();

    gtk_font_dialog_button_set_dialog (button, dialog);
    gtk_font_dialog_button_set_use_font (button, TRUE);
    g_settings_bind_with_mapping (settings, key, button, "font-desc", G_SETTINGS_BIND_DEFAULT,
                                  setting_to_font, font_to_setting, NULL, NULL);
}
