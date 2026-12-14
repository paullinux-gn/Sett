/* SPDX-License-Identifier: GPL-3.0-or-later */

#include <adwaita.h>

#include "cc-segmented-scale.h"

struct _CcSegmentedScale {
    GtkScale parent_instance;

    gboolean stepped;
};

G_DEFINE_FINAL_TYPE (CcSegmentedScale, cc_segmented_scale, GTK_TYPE_SCALE)

enum {
    PROP_0,
    PROP_STEPPED,
};

static void
snapshot_segments (GtkWidget *widget, GtkSnapshot *snapshot)
{
    CcSegmentedScale *self = CC_SEGMENTED_SCALE (widget);
    guint count = 20;
    const float gap = 2;
    GtkRange *range = GTK_RANGE (widget);
    GtkAdjustment *adjustment = gtk_range_get_adjustment (range);
    AdwStyleManager *style = adw_style_manager_get_default ();
    g_autoptr(GdkRGBA) accent = adw_style_manager_get_accent_color_rgba (style);
    GdkRectangle track;
    GdkRGBA empty;
    gboolean reversed = gtk_range_get_inverted (range);
    double min = gtk_adjustment_get_lower (adjustment);
    double max = gtk_adjustment_get_upper (adjustment) - gtk_adjustment_get_page_size (adjustment);
    float fraction = max > min ? CLAMP ((gtk_range_get_value (range) - min) / (max - min), 0.0, 1.0) : 0;
    float segment_width;
    float fill_width;
    guint selected = 0;
    double step = gtk_adjustment_get_step_increment (adjustment);

    if (self->stepped && max > min && step > 0) {
        count = (guint) CLAMP ((max - min) / step + 1.5, 2, 100);
        selected = (guint) (fraction * (count - 1) + 0.5f);
    }

    if (gtk_range_get_flippable (range) && gtk_widget_get_direction (widget) == GTK_TEXT_DIR_RTL)
        reversed = !reversed;

    gtk_range_get_range_rect (range, &track);
    segment_width = (track.width - (count - 1) * gap) / count;
    if (segment_width <= 0 || track.height <= 0)
        return;

    gtk_widget_get_color (widget, &empty);
    empty.alpha = adw_style_manager_get_high_contrast (style) ? 0.32 : 0.16;
    fill_width = track.width * fraction;

    for (guint i = 0; i < count; i++) {
        float offset = i * (segment_width + gap);
        float x = reversed ? track.x + track.width - offset - segment_width : track.x + offset;
        float active_width = self->stepped ? (i <= selected ? segment_width : 0) :
                                             MIN (segment_width, fill_width - offset);
        float shade = (float) i / (count - 1);
        float white_mix = 0.50f * (1.0f - shade);
        float accent_mix = 0.50f + 0.20f * shade;
        GdkRGBA color = {
            .red = white_mix + accent_mix * accent->red,
            .green = white_mix + accent_mix * accent->green,
            .blue = white_mix + accent_mix * accent->blue,
            .alpha = 1.0f,
        };
        graphene_rect_t segment = GRAPHENE_RECT_INIT (x, track.y, segment_width, track.height);
        GskRoundedRect border;

        gtk_snapshot_push_rounded_clip (snapshot, gsk_rounded_rect_init_from_rect (&border, &segment, 2));
        if (active_width < segment_width)
            gtk_snapshot_append_color (snapshot, &empty, &segment);
        if (active_width > 0) {
            graphene_rect_t filled = GRAPHENE_RECT_INIT (reversed ? x + segment_width - active_width : x,
                                                        track.y, active_width, track.height);
            gtk_snapshot_append_color (snapshot, &color, &filled);
        }
        gtk_snapshot_pop (snapshot);
    }
}

static void
cc_segmented_scale_snapshot (GtkWidget *widget, GtkSnapshot *snapshot)
{
    snapshot_segments (widget, snapshot);
    GTK_WIDGET_CLASS (cc_segmented_scale_parent_class)->snapshot (widget, snapshot);
}

static void
cc_segmented_scale_get_property (GObject *object, guint prop_id, GValue *value, GParamSpec *pspec)
{
    CcSegmentedScale *self = CC_SEGMENTED_SCALE (object);

    if (prop_id == PROP_STEPPED)
        g_value_set_boolean (value, self->stepped);
    else
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
}

static void
cc_segmented_scale_set_property (GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec)
{
    CcSegmentedScale *self = CC_SEGMENTED_SCALE (object);

    if (prop_id == PROP_STEPPED) {
        self->stepped = g_value_get_boolean (value);
        gtk_widget_queue_draw (GTK_WIDGET (self));
    } else {
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
cc_segmented_scale_class_init (CcSegmentedScaleClass *klass)
{
    GObjectClass *object_class = G_OBJECT_CLASS (klass);

    object_class->get_property = cc_segmented_scale_get_property;
    object_class->set_property = cc_segmented_scale_set_property;
    g_object_class_install_property (
        object_class, PROP_STEPPED,
        g_param_spec_boolean ("stepped", NULL, NULL, FALSE,
                              G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS));

    GTK_WIDGET_CLASS (klass)->snapshot = cc_segmented_scale_snapshot;
}

static void
on_style_changed (AdwStyleManager *style, GParamSpec *pspec, GtkWidget *widget)
{
    gtk_widget_queue_draw (widget);
}

static void
cc_segmented_scale_init (CcSegmentedScale *self)
{
    AdwStyleManager *style = adw_style_manager_get_default ();
    GtkWidget *widget = GTK_WIDGET (self);

    gtk_widget_add_css_class (widget, "sett-segmented-scale");
    gtk_scale_set_has_origin (GTK_SCALE (self), FALSE);
    g_signal_connect_object (style, "notify::accent-color", G_CALLBACK (on_style_changed), widget, 0);
    g_signal_connect_object (style, "notify::high-contrast", G_CALLBACK (on_style_changed), widget, 0);
}
