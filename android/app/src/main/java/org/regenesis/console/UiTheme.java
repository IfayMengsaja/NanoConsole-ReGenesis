// SPDX-License-Identifier: GPL-2.0-or-later
package org.regenesis.console;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.LayerDrawable;
import android.view.Gravity;

/** Player-selectable look: a colour preset and a launcher layout (list or grid). Plain Views, no extra libraries. */
final class UiTheme {
    static final String[] NAMES = {"Retro Night", "Classic Light", "Amber CRT"};
    static final String[] LAYOUTS = {"Carousel", "List"};
    // bg, panel, text, accent
    private static final String[][] COLORS = {
        {"#0B0F1A", "#161D30", "#E8EEFF", "#39E58C"},
        {"#F2F4F8", "#FFFFFF", "#18202E", "#1F4FD6"},
        {"#140E05", "#241909", "#FFD58A", "#FFA21F"}};
    final int bg, panel, fg, accent, preset, layout;

    private UiTheme(int preset, int layout) {
        this.preset = preset; this.layout = layout;
        String[] c = COLORS[preset];
        bg = Color.parseColor(c[0]); panel = Color.parseColor(c[1]); fg = Color.parseColor(c[2]); accent = Color.parseColor(c[3]);
    }
    private static SharedPreferences prefs(Context c) { return c.getSharedPreferences("ui", Context.MODE_PRIVATE); }
    static UiTheme load(Context c) {
        SharedPreferences p = prefs(c);
        int t = p.getInt("preset", 0), l = p.getInt("layout", 0);
        return new UiTheme(t >= 0 && t < NAMES.length ? t : 0, l == 1 ? 1 : 0);
    }
    static void save(Context c, int preset, int layout) { prefs(c).edit().putInt("preset", preset).putInt("layout", layout).apply(); }

    GradientDrawable card(boolean accented) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(panel); d.setCornerRadius(14);
        d.setStroke(accented ? 3 : 1, accented ? accent : (fg & 0x00FFFFFF) | 0x33000000);
        return d;
    }

    /** Vertical two-stop cover for a game card; one gradient, no images, so it costs no decoded bitmap memory. */
    GradientDrawable cover(int top, int bottom, boolean focused) {
        GradientDrawable d = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, new int[]{top, bottom});
        d.setCornerRadius(24);
        if (focused) d.setStroke(5, accent);
        return d;
    }
    /** Outlined touch button like the reference pads: dark fill, coloured ring. */
    GradientDrawable ring(int color, boolean round) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(0xB005080A);
        d.setStroke(4, color);
        if (round) d.setShape(GradientDrawable.OVAL); else d.setCornerRadius(999);
        return d;
    }
    /** Soft diagonal backdrop: the panel colour fades into the background, so it works for every preset. */
    GradientDrawable backdrop() {
        return new GradientDrawable(GradientDrawable.Orientation.TL_BR, new int[]{bg, panel});
    }
    GradientDrawable focusRing(int radiusPx, int strokePx) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(Color.TRANSPARENT); d.setStroke(strokePx, accent); d.setCornerRadius(radiusPx);
        return d;
    }

    /** Secondary text: stronger on light backgrounds so it stays above 4.5:1. */
    int muted() { return (fg & 0x00FFFFFF) | ((light() ? 0xD0 : 0x99) << 24); }
    boolean light() { return Color.luminance(bg) > 0.5f; }
    /** Frosted-glass surface without a blur pass: a top-lit translucent fill, a hairline edge and a faint specular band. */
    Drawable glass(int radiusPx, int strokePx) {
        boolean l = light();
        GradientDrawable fill = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
            new int[]{l ? 0xE6FFFFFF : 0x30FFFFFF, l ? 0xB3FFFFFF : 0x0DFFFFFF});
        fill.setCornerRadius(radiusPx);
        fill.setStroke(Math.max(1, strokePx), l ? 0x2A000000 : 0x38FFFFFF);
        GradientDrawable sheen = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, new int[]{l ? 0x66FFFFFF : 0x2EFFFFFF, 0});
        sheen.setCornerRadius(radiusPx);
        LayerDrawable d = new LayerDrawable(new Drawable[]{fill, sheen});
        d.setLayerGravity(1, Gravity.TOP);
        d.setLayerHeight(1, Math.max(radiusPx * 2, 4));
        d.setLayerInset(1, radiusPx / 2, 1, radiusPx / 2, 0);
        return d;
    }
}
