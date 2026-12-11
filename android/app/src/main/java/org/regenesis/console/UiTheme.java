// SPDX-License-Identifier: GPL-2.0-or-later
package org.regenesis.console;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;

/** Player-selectable look: a colour preset and a launcher layout (list or grid). Plain Views, no extra libraries. */
final class UiTheme {
    static final String[] NAMES = {"Retro Night", "Classic Light", "Amber CRT"};
    static final String[] LAYOUTS = {"Carousel", "List"};
    // bg, panel, text, accent
    private static final String[][] COLORS = {
        {"#0B0F1A", "#161D30", "#E8EEFF", "#39E58C"},
        {"#F2F4F8", "#FFFFFF", "#18202E", "#2F6BFF"},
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
        d.setColor(Color.parseColor("#05080A"));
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
}
