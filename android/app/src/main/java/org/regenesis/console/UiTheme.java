// SPDX-License-Identifier: GPL-2.0-or-later
package org.regenesis.console;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.ColorFilter;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.PixelFormat;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.GradientDrawable;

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
    private float density = 1f;

    private UiTheme(int preset, int layout) {
        this.preset = preset; this.layout = layout;
        String[] c = COLORS[preset];
        bg = Color.parseColor(c[0]); panel = Color.parseColor(c[1]); fg = Color.parseColor(c[2]); accent = Color.parseColor(c[3]);
    }
    private static SharedPreferences prefs(Context c) { return c.getSharedPreferences("ui", Context.MODE_PRIVATE); }
    static UiTheme load(Context c) {
        SharedPreferences p = prefs(c);
        int t = p.getInt("preset", 0), l = p.getInt("layout", 0);
        UiTheme u = new UiTheme(t >= 0 && t < NAMES.length ? t : 0, l == 1 ? 1 : 0);
        u.density = c.getResources().getDisplayMetrics().density;
        return u;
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
    /** Frosted-glass surface without a blur pass: one fill gradient (the highlight lives inside it) and one diagonal rim on the same path. strokePx is in dp. */
    Drawable glass(int radiusPx, int strokePx) {
        return light()
            ? new Glass(radiusPx, strokePx * density, 0xF2FFFFFF, 0xDCFFFFFF, 0xB8FFFFFF, 0x40000000, 0x14000000, 0x2E000000, 0x30000000)
            : new Glass(radiusPx, strokePx * density, 0x38FFFFFF, 0x14FFFFFF, 0x0AFFFFFF, 0x99FFFFFF, 0x1AFFFFFF, 0x59FFFFFF, 0x40000000);
    }
    /** Round or pill glass tinted with a colour (game buttons, the selected dock entry); rgb has no alpha. */
    Drawable tinted(int rgb, int radiusPx, int strokePx) {
        rgb &= 0xFFFFFF;
        return new Glass(radiusPx, strokePx * density, 0xF2000000 | lift(rgb), 0xE6000000 | rgb, 0xF2000000 | dim(rgb), 0xB3FFFFFF, 0x40FFFFFF, 0x66FFFFFF, 0x40000000);
    }
    /** Softer variant of tinted(): a coloured pane, used where a solid button would shout. */
    Drawable tintedSoft(int rgb, int radiusPx, int strokePx) {
        rgb &= 0xFFFFFF;
        return new Glass(radiusPx, strokePx * density, 0x66000000 | rgb, 0x33000000 | rgb, 0x1F000000 | rgb, 0x99000000 | rgb, 0x33000000 | rgb, 0x66000000 | rgb, 0x40000000);
    }
    private static int lift(int rgb) { return mix(rgb, 0xFFFFFF, .22f); }
    private static int dim(int rgb) { return mix(rgb, 0x000000, .28f); }
    private static int mix(int a, int b, float f) {
        int r = (int) (((a >> 16) & 255) * (1 - f) + ((b >> 16) & 255) * f), g = (int) (((a >> 8) & 255) * (1 - f) + ((b >> 8) & 255) * f), bl = (int) ((a & 255) * (1 - f) + (b & 255) * f);
        return (r << 16) | (g << 8) | bl;
    }

    /** One rounded surface: top-lit fill gradient, a bright-to-dim diagonal rim, and a dark overlay while pressed. radius below 0 means fully round. */
    static final class Glass extends Drawable {
        private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG), rim = new Paint(Paint.ANTI_ALIAS_FLAG), over = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final RectF r = new RectF();
        private final float radius, stroke;
        private final int[] fillColors, rimColors;
        private boolean pressed;
        Glass(float radius, float stroke, int top, int mid, int bottom, int rimA, int rimB, int rimC, int press) {
            this.radius = radius; this.stroke = Math.max(1f, stroke);
            fillColors = new int[]{top, mid, bottom}; rimColors = new int[]{rimA, rimB, rimC};
            rim.setStyle(Paint.Style.STROKE); rim.setStrokeWidth(this.stroke); over.setColor(press);
        }
        @Override protected void onBoundsChange(Rect b) {
            float h = stroke / 2;
            r.set(b.left + h, b.top + h, b.right - h, b.bottom - h);
            fill.setShader(new LinearGradient(0, b.top, 0, b.bottom, fillColors, new float[]{0f, .5f, 1f}, Shader.TileMode.CLAMP));
            rim.setShader(new LinearGradient(b.left, b.top, b.right, b.bottom, rimColors, new float[]{0f, .5f, 1f}, Shader.TileMode.CLAMP));
        }
        @Override public void draw(Canvas c) {
            float rad = radius < 0 ? Math.min(r.width(), r.height()) / 2 : Math.min(radius, Math.min(r.width(), r.height()) / 2);
            c.drawRoundRect(r, rad, rad, fill);
            c.drawRoundRect(r, rad, rad, rim);
            if (pressed) c.drawRoundRect(r, rad, rad, over);
        }
        @Override public boolean isStateful() { return true; }
        @Override protected boolean onStateChange(int[] s) {
            boolean p = false;
            for (int a : s) if (a == android.R.attr.state_pressed) p = true;
            if (p == pressed) return false;
            pressed = p; invalidateSelf(); return true;
        }
        @Override public void setAlpha(int a) { }
        @Override public void setColorFilter(ColorFilter f) { }
        @Override public int getOpacity() { return PixelFormat.TRANSLUCENT; }
    }
}
