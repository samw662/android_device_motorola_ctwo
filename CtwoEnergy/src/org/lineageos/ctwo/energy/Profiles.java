package org.lineageos.ctwo.energy;

import android.app.*;
import android.content.*;
import android.content.res.Configuration;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.os.*;
import android.provider.Settings;
import android.view.*;
import android.widget.*;

public class Profiles extends Activity {
    private Energy energy;
    private final RadioButton[] buttons = new RadioButton[3];
    private final TextView[] descriptions = new TextView[3];
    private final LinearLayout[] cards = new LinearLayout[3];
    private final Runnable redraw = this::render;
    private TextView note, level, autoText;
    private Switch automatic;
    private boolean dark;
    private int accent, ink, muted;
    private static final String THRESHOLD = Settings.Global.LOW_POWER_MODE_TRIGGER_LEVEL;
    private static final String TRIGGER = Settings.Global.AUTOMATIC_POWER_SAVE_MODE;

    private int dp(int v) {
        return Math.round(v * getResources().getDisplayMetrics().density);
    }

    private TextView text(LinearLayout root, String content, int size, int color) {
        TextView t = new TextView(this);
        t.setText(content);
        t.setTextSize(size);
        t.setTextColor(color);
        t.setPadding(dp(16), dp(8), dp(16), dp(8));
        root.addView(t);
        return t;
    }

    private LinearLayout card(LinearLayout parent) {
        LinearLayout c = new LinearLayout(this);
        c.setOrientation(LinearLayout.VERTICAL);
        c.setPadding(dp(4), dp(5), dp(4), dp(9));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1, -2);
        lp.bottomMargin = dp(9);
        parent.addView(c, lp);
        paint(c, false);
        return c;
    }

    private void paint(View c, boolean selected) {
        GradientDrawable g = new GradientDrawable();
        g.setCornerRadius(dp(22));
        g.setColor(selected ? (dark ? 0xff173e41 : 0xffccf0ee) : (dark ? 0xff212426 : 0xffeef1f2));
        if (selected) g.setStroke(dp(2), accent);
        c.setBackground(g);
    }

    @Override
    public void onCreate(Bundle state) {
        super.onCreate(state);
        if (UserHandle.myUserId() != 0) {
            finish();
            return;
        }
        energy = (Energy) getApplication();
        if (getActionBar() != null) getActionBar().hide();
        dark =
                (getResources().getConfiguration().uiMode & Configuration.UI_MODE_NIGHT_MASK)
                        == Configuration.UI_MODE_NIGHT_YES;
        accent = dark ? 0xff89dbd5 : 0xff006b67;
        ink = dark ? 0xfff0f3f5 : 0xff192023;
        muted = dark ? 0xffbdcacc : 0xff455557;
        ScrollView scroll = new ScrollView(this);
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(dp(16), dp(12), dp(16), dp(46));
        scroll.addView(root);
        scroll.setOnApplyWindowInsetsListener(
                (v, i) -> {
                    android.graphics.Insets in =
                            i.getInsets(
                                    WindowInsets.Type.systemBars()
                                            | WindowInsets.Type.displayCutout());
                    v.setPadding(in.left, in.top, in.right, in.bottom);
                    return i;
                });
        LinearLayout title = new LinearLayout(this);
        title.setGravity(Gravity.CENTER_VERTICAL);
        root.addView(title);
        TextView back = text(title, "‹", 36, ink);
        back.setGravity(Gravity.CENTER);
        back.setMinWidth(dp(48));
        back.setContentDescription(getString(R.string.back));
        back.setOnClickListener(v -> finish());
        TextView heading = text(title, getString(R.string.profile), 24, ink);
        heading.setAccessibilityHeading(true);
        note = text(root, "", 15, muted);
        note.setPadding(dp(10), dp(8), dp(10), dp(18));
        for (int n = 0; n < 3; n++) {
            final int id = n;
            LinearLayout c = cards[n] = card(root);
            RadioButton b = buttons[n] = new RadioButton(this);
            b.setText(Energy.NAMES[n]);
            b.setTextSize(19);
            b.setTextColor(ink);
            b.setPadding(dp(6), 0, 0, 0);
            b.setMinHeight(dp(48));
            b.setButtonTintList(android.content.res.ColorStateList.valueOf(accent));
            b.setClickable(false);
            b.setFocusable(false);
            b.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
            c.addView(b);
            descriptions[n] = text(c, "", 15, muted);
            descriptions[n].setPadding(dp(44), 0, dp(14), dp(8));
            descriptions[n].setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
            c.setFocusable(true);
            c.setOnClickListener(v -> energy.choose(id));
        }
        if (energy.hasFmax) {
            LinearLayout rest = card(root);
            Switch restCpu = new Switch(this);
            restCpu.setText(getString(R.string.rest_cpu));
            restCpu.setTextSize(17);
            restCpu.setTextColor(ink);
            restCpu.setMinHeight(dp(52));
            restCpu.setChecked(energy.prefs.getBoolean(Energy.REST, true));
            restCpu.setOnCheckedChangeListener((button, enabled) -> energy.setRestEnabled(enabled));
            rest.addView(restCpu);
            text(rest, getString(R.string.rest_detail), 14, muted);
        }
        text(root, getString(R.string.schedule), 16, accent);
        LinearLayout schedule = card(root);
        automatic = new Switch(this);
        automatic.setText(getString(R.string.battery));
        automatic.setTextSize(17);
        automatic.setTextColor(ink);
        automatic.setPadding(dp(16), 0, dp(16), 0);
        automatic.setMinHeight(dp(52));
        schedule.addView(automatic);
        automatic.setOnClickListener(
                v -> setThreshold(automatic.isChecked() ? energy.prefs.getInt("percent", 20) : 0));
        level = text(schedule, "", 17, accent);
        level.setMinHeight(dp(48));
        level.setGravity(Gravity.CENTER_VERTICAL);
        level.setOnClickListener(
                v -> {
                    int[] opts = {5, 10, 15, 20, 25, 30, 40, 50, 60, 70, 80, 90};
                    String[] names = new String[opts.length];
                    int selected = -1;
                    for (int i = 0; i < opts.length; i++) {
                        names[i] = opts[i] + " %";
                        if (opts[i] == threshold()) selected = i;
                    }
                    new AlertDialog.Builder(this)
                            .setTitle(getString(R.string.threshold))
                            .setSingleChoiceItems(
                                    names,
                                    selected,
                                    (dialog, i) -> {
                                        setThreshold(opts[i]);
                                        dialog.dismiss();
                                    })
                            .setNegativeButton(android.R.string.cancel, null)
                            .show();
                });
        autoText = text(schedule, "", 14, muted);
        text(root, getString(R.string.tile_help), 14, muted);
        setContentView(scroll);
    }

    private int threshold() {
        return Settings.Global.getInt(getContentResolver(), TRIGGER, 0) == 0
                ? Settings.Global.getInt(getContentResolver(), THRESHOLD, 0)
                : 0;
    }

    private void setThreshold(int value) {
        if (value > 0) energy.prefs.edit().putInt("percent", value).apply();
        Settings.Global.putInt(getContentResolver(), THRESHOLD, value);
        Settings.Global.putInt(getContentResolver(), TRIGGER, 0);
        render();
    }

    private void render() {
        note.setText(
                energy.plugged
                        ? R.string.plugged
                        : (energy.hasFmax ? R.string.on_battery : R.string.on_battery_display));
        String[] details = {
            getString((energy.hasFmax ? R.string.normal_detail : R.string.normal_detail_display)),
            getString((energy.hasFmax ? R.string.smart_detail : R.string.smart_detail_display)),
            getString((energy.hasFmax ? R.string.extreme_detail : R.string.extreme_detail_display))
        };
        for (int i = 0; i < 3; i++) {
            boolean selected = energy.active == i;
            buttons[i].setChecked(selected);
            paint(cards[i], selected);
            descriptions[i].setText(details[i]);
            cards[i].setSelected(selected);
            cards[i].setContentDescription(getString(Energy.NAMES[i]) + ". " + details[i]);
        }
        int value = threshold();
        automatic.setChecked(value > 0);
        level.setText(getString(R.string.at_level, value));
        level.setVisibility(value > 0 ? View.VISIBLE : View.GONE);
        int last = energy.prefs.getInt("level", 1) == 2 ? 2 : 1;
        autoText.setText(
                value > 0
                        ? getString(R.string.schedule_detail, getString(Energy.NAMES[last]))
                        : getString(R.string.schedule_off));
    }

    @Override
    public void onResume() {
        super.onResume();
        if (energy != null) {
            energy.listeners.add(redraw);
            energy.sync();
        }
    }

    @Override
    public void onPause() {
        if (energy != null) energy.listeners.remove(redraw);
        super.onPause();
    }

    @Override
    public boolean onNavigateUp() {
        finish();
        return true;
    }
}
