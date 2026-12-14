/* SPDX-License-Identifier: GPL-3.0-or-later */

#include <config.h>
#include <glib/gi18n.h>

#include "cc-window-button-layout.h"

#define LAYOUT_KEY "button-layout"

typedef struct {
    const char *name;
    const char *label;
    const char *icon;
} WindowButton;

static const WindowButton window_buttons[] = {
    { "minimize", N_("Minimize"), "window-minimize-symbolic" },
    { "maximize", N_("Maximize"), "window-maximize-symbolic" },
    { "close", N_("Close"), "window-close-symbolic" },
};

typedef struct {
    GSettings *settings;
    GtkBox *corners[2];
    GtkBox *hidden;
    GtkWidget *hidden_row;
} LayoutEditor;

static void
editor_free (gpointer data)
{
    LayoutEditor *editor = data;

    g_object_unref (editor->settings);
    g_free (editor);
}

static GPtrArray *
parse_corner (const char *tokens)
{
    GPtrArray *corner = g_ptr_array_new_null_terminated (0, g_free, TRUE);
    g_auto(GStrv) names = g_strsplit (tokens ? tokens : "", ",", -1);

    for (guint i = 0; names[i] != NULL; i++) {
        if (*names[i])
            g_ptr_array_add (corner, g_strdup (names[i]));
    }

    return corner;
}

static void
edit_layout (GSimpleAction *action, GVariant *parameter, gpointer data)
{
    LayoutEditor *editor = data;
    const char *name;
    const char *operation;
    g_autofree char *current = g_settings_get_string (editor->settings, LAYOUT_KEY);
    g_auto(GStrv) sides = g_strsplit (current, ":", 2);
    g_autoptr(GPtrArray) left = parse_corner (sides[0]);
    g_autoptr(GPtrArray) right = parse_corner (g_strv_length (sides) > 1 ? sides[1] : NULL);
    GPtrArray *source = NULL;
    guint index;
    g_autofree char *new_left = NULL;
    g_autofree char *new_right = NULL;
    g_autofree char *new_layout = NULL;

    g_variant_get (parameter, "(&s&s)", &name, &operation);
    if (g_ptr_array_find_with_equal_func (left, name, g_str_equal, &index))
        source = left;
    else if (g_ptr_array_find_with_equal_func (right, name, g_str_equal, &index))
        source = right;

    if (g_str_equal (operation, "swap-left") && source && index > 0) {
        g_ptr_array_insert (source, index - 1, g_ptr_array_steal_index (source, index));
    } else if (g_str_equal (operation, "swap-right") && source && index + 1 < source->len) {
        g_ptr_array_insert (source, index + 1, g_ptr_array_steal_index (source, index));
    } else if (g_str_equal (operation, "left") || g_str_equal (operation, "right") ||
               g_str_equal (operation, "hide")) {
        if (source)
            g_ptr_array_remove_index (source, index);

        if (g_str_equal (operation, "left"))
            g_ptr_array_add (left, g_strdup (name));
        else if (g_str_equal (operation, "right"))
            g_ptr_array_insert (right, 0, g_strdup (name));
    } else {
        return;
    }

    new_left = left->len ? g_strjoinv (",", (char **) left->pdata) : g_strdup ("");
    new_right = right->len ? g_strjoinv (",", (char **) right->pdata) : g_strdup ("");
    new_layout = g_strconcat (new_left, ":", new_right, NULL);
    g_settings_set_string (editor->settings, LAYOUT_KEY, new_layout);
}

static void
append_operation (GMenu *menu, const char *label, const char *name, const char *operation)
{
    g_autoptr(GMenuItem) item = g_menu_item_new (label, NULL);

    g_menu_item_set_action_and_target (item, "window-layout.edit", "(ss)", name, operation);
    g_menu_append_item (menu, item);
}

static GtkWidget *
create_button (const WindowButton *control, int side, guint index, guint count)
{
    GtkWidget *button = gtk_menu_button_new ();
    g_autoptr(GMenu) menu = g_menu_new ();

    gtk_menu_button_set_icon_name (GTK_MENU_BUTTON (button), control->icon);
    gtk_widget_set_tooltip_text (button, _(control->label));
    gtk_accessible_update_property (GTK_ACCESSIBLE (button), GTK_ACCESSIBLE_PROPERTY_LABEL,
                                    _(control->label), -1);
    gtk_widget_add_css_class (button, "circular");

    if (side >= 0 && index > 0)
        append_operation (menu, _("Move Left"), control->name, "swap-left");
    if (side >= 0 && index + 1 < count)
        append_operation (menu, _("Move Right"), control->name, "swap-right");
    if (side != 0)
        append_operation (menu, _("Move to Left Corner"), control->name, "left");
    if (side != 1)
        append_operation (menu, _("Move to Right Corner"), control->name, "right");
    if (side >= 0)
        append_operation (menu, _("Hide"), control->name, "hide");

    gtk_menu_button_set_menu_model (GTK_MENU_BUTTON (button), G_MENU_MODEL (menu));
    return button;
}

static void
reload_editor (GSettings *settings, const char *key, GtkWidget *widget)
{
    LayoutEditor *editor = g_object_get_data (G_OBJECT (widget), "layout-editor");
    g_autofree char *layout = g_settings_get_string (settings, LAYOUT_KEY);
    g_auto(GStrv) sides = g_strsplit (layout, ":", 2);
    g_autoptr(GPtrArray) left = parse_corner (sides[0]);
    g_autoptr(GPtrArray) right = parse_corner (g_strv_length (sides) > 1 ? sides[1] : NULL);
    GPtrArray *corners[] = { left, right };
    gboolean visible[G_N_ELEMENTS (window_buttons)] = { FALSE };
    GtkWidget *child;

    for (guint side = 0; side < G_N_ELEMENTS (corners); side++) {
        while ((child = gtk_widget_get_first_child (GTK_WIDGET (editor->corners[side]))))
            gtk_box_remove (editor->corners[side], child);

        for (guint i = 0; i < corners[side]->len; i++) {
            const char *name = g_ptr_array_index (corners[side], i);

            for (guint j = 0; j < G_N_ELEMENTS (window_buttons); j++) {
                if (g_str_equal (window_buttons[j].name, name)) {
                    gtk_box_append (editor->corners[side], create_button (&window_buttons[j], side, i, corners[side]->len));
                    visible[j] = TRUE;
                    break;
                }
            }
        }
    }

    while ((child = gtk_widget_get_first_child (GTK_WIDGET (editor->hidden))))
        gtk_box_remove (editor->hidden, child);
    for (guint j = 0; j < G_N_ELEMENTS (window_buttons); j++) {
        if (!visible[j])
            gtk_box_append (editor->hidden, create_button (&window_buttons[j], -1, 0, 0));
    }
    gtk_widget_set_visible (editor->hidden_row, gtk_widget_get_first_child (GTK_WIDGET (editor->hidden)) != NULL);
}

static void
reset_layout (GSimpleAction *action, GVariant *parameter, gpointer data)
{
    LayoutEditor *editor = data;

    g_settings_reset (editor->settings, LAYOUT_KEY);
}

void
cc_window_button_layout_add (AdwPreferencesGroup *group, GSettings *settings)
{
    static const GActionEntry entries[] = {
        { .name = "edit", .activate = edit_layout, .parameter_type = "(ss)" },
        { .name = "reset", .activate = reset_layout },
    };
    g_autoptr(GSimpleActionGroup) actions = g_simple_action_group_new ();
    LayoutEditor *editor = g_new0 (LayoutEditor, 1);
    GtkWidget *row = adw_preferences_row_new ();
    GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 12);
    GtkWidget *preview = gtk_center_box_new ();
    GtkWidget *title = gtk_label_new (_("Header Bar"));
    GtkWidget *hidden_label = gtk_label_new (_("Hidden Buttons"));
    GtkWidget *reset = gtk_button_new_from_icon_name ("edit-undo-symbolic");

    editor->settings = g_object_ref (settings);
    editor->hidden_row = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 12);
    editor->hidden = GTK_BOX (gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 6));
    editor->corners[0] = GTK_BOX (gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 6));
    editor->corners[1] = GTK_BOX (gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 6));
    g_object_set_data_full (G_OBJECT (row), "layout-editor", editor, editor_free);

    gtk_widget_add_css_class (preview, "sett-window-layout-preview");
    gtk_widget_set_direction (preview, GTK_TEXT_DIR_LTR);
    gtk_widget_add_css_class (title, "heading");
    gtk_label_set_ellipsize (GTK_LABEL (title), PANGO_ELLIPSIZE_END);
    gtk_center_box_set_start_widget (GTK_CENTER_BOX (preview), GTK_WIDGET (editor->corners[0]));
    gtk_center_box_set_center_widget (GTK_CENTER_BOX (preview), title);
    gtk_center_box_set_end_widget (GTK_CENTER_BOX (preview), GTK_WIDGET (editor->corners[1]));

    gtk_box_append (GTK_BOX (editor->hidden_row), hidden_label);
    gtk_box_append (GTK_BOX (editor->hidden_row), GTK_WIDGET (editor->hidden));
    gtk_box_append (GTK_BOX (box), preview);
    gtk_box_append (GTK_BOX (box), editor->hidden_row);
    gtk_widget_set_margin_top (box, 12);
    gtk_widget_set_margin_bottom (box, 12);
    gtk_widget_set_margin_start (box, 12);
    gtk_widget_set_margin_end (box, 12);
    gtk_list_box_row_set_child (GTK_LIST_BOX_ROW (row), box);
    gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (row), FALSE);
    gtk_widget_set_focusable (row, FALSE);
    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), _("Header Bar Button Layout"));

    gtk_widget_add_css_class (reset, "flat");
    gtk_widget_set_tooltip_text (reset, _("Reset Header Bar Button Layout"));
    gtk_actionable_set_action_name (GTK_ACTIONABLE (reset), "window-layout.reset");
    adw_preferences_group_set_header_suffix (group, reset);
    g_action_map_add_action_entries (G_ACTION_MAP (actions), entries, G_N_ELEMENTS (entries), editor);
    gtk_widget_insert_action_group (GTK_WIDGET (group), "window-layout", G_ACTION_GROUP (actions));
    g_settings_bind_writable (settings, LAYOUT_KEY, row, "sensitive", FALSE);
    g_settings_bind_writable (settings, LAYOUT_KEY, reset, "sensitive", FALSE);
    g_signal_connect_object (settings, "changed::" LAYOUT_KEY, G_CALLBACK (reload_editor), row, 0);
    reload_editor (settings, LAYOUT_KEY, row);
    adw_preferences_group_add (group, row);
}
