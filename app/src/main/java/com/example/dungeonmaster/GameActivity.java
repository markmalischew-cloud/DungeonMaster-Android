package com.example.dungeonmaster;

import android.app.Activity;
import android.app.AlertDialog;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.atomic.AtomicReference;

public class GameActivity extends Activity {
    static { System.loadLibrary("dungeonmaster"); }
    private static native void nativeStart(GameActivity activity);

    private LinearLayout root, log;
    private ScrollView scroll;
    private TextView status;
    private Button openActionsBtn;
    private AlertDialog currentChoiceDialog;

    private volatile boolean finished = false;
    private volatile boolean hasPendingChoice = false;
    private String pendingKind = "";
    private String[] pendingLabels = new String[0];
    private String[] pendingTags = new String[0];
    private boolean[] pendingEnabled = new boolean[0];
    private CountDownLatch pendingLatch;
    private AtomicReference<String> pendingResult;

    private final int bg = Color.rgb(13, 12, 17);
    private final int panel = Color.rgb(29, 25, 34);
    private final int gold = Color.rgb(211, 165, 82);
    private final int text = Color.rgb(230, 222, 207);

    @Override
    public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().setStatusBarColor(bg);
        getWindow().setNavigationBarColor(bg);

        root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(bg);

        status = new TextView(this);
        status.setText("DUNGEON MASTER\nПодземелье ждёт тебя");
        status.setTextColor(gold);
        status.setTextSize(18);
        status.setLetterSpacing(0.08f);
        status.setGravity(Gravity.CENTER);
        status.setTypeface(Typeface.SERIF, Typeface.BOLD);
        status.setPadding(16, 18, 16, 14);
        root.addView(status, new LinearLayout.LayoutParams(-1, -2));

        scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        log = new LinearLayout(this);
        log.setOrientation(LinearLayout.VERTICAL);
        log.setPadding(16, 12, 16, 20);
        scroll.addView(log);
        root.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1f));

        // Панель с кнопкой открытия действий ниже журнала
        LinearLayout actionBar = new LinearLayout(this);
        actionBar.setOrientation(LinearLayout.HORIZONTAL);
        actionBar.setGravity(Gravity.CENTER);
        actionBar.setPadding(16, 6, 16, 8);

        openActionsBtn = new Button(this);
        openActionsBtn.setText("Действия");
        openActionsBtn.setAllCaps(false);
        openActionsBtn.setTextSize(15);
        openActionsBtn.setTypeface(Typeface.SERIF, Typeface.BOLD);
        setActionButtonState(false);
        openActionsBtn.setOnClickListener(v -> {
            if (hasPendingChoice) {
                showPendingChoiceDialog();
            }
        });
        actionBar.addView(openActionsBtn, new LinearLayout.LayoutParams(-1, -2));
        root.addView(actionBar, new LinearLayout.LayoutParams(-1, -2));

        TextView footer = new TextView(this);
        footer.setText("DARK FANTASY  •  OFFLINE RPG");
        footer.setTextColor(0xff766b60);
        footer.setGravity(Gravity.CENTER);
        footer.setPadding(8, 4, 8, 12);
        footer.setTextSize(10);
        root.addView(footer);

        setContentView(root);

        appendText("Третью зиму идёт война. Деревни пустеют, реки несут пепел.\n\nТвоя история начинается...");
        new Thread(() -> {
            nativeStart(this);
            runOnUiThread(() -> {
                finished = true;
                hasPendingChoice = false;
                setActionButtonState(false);
                appendText("\nИгра завершена.");
            });
        }, "DungeonGame").start();
    }

    private void setActionButtonState(boolean active) {
        openActionsBtn.setEnabled(active);
        openActionsBtn.setText(active ? "Действия (доступен выбор)" : "Действия");
        openActionsBtn.setTextColor(active ? gold : 0xff77716b);
        openActionsBtn.setBackground(rounded(active ? 0xff3b2f3d : 0xff1e1b22));
    }

    private GradientDrawable rounded(int color) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(color);
        d.setCornerRadius(18);
        d.setStroke(1, 0xff51443a);
        return d;
    }

    public void appendText(String value) {
        runOnUiThread(() -> {
            TextView line = new TextView(this);
            line.setText(value);
            line.setTextColor(text);
            line.setTextSize(15);
            line.setTypeface(Typeface.SERIF);
            line.setLineSpacing(3, 1f);
            line.setPadding(14, 10, 14, 10);
            line.setBackground(rounded(panel));
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1, -2);
            lp.bottomMargin = 8;
            log.addView(line, lp);
            scroll.post(() -> scroll.fullScroll(View.FOCUS_DOWN));
        });
    }

    public void clearText() {
        runOnUiThread(() -> log.removeAllViews());
    }

    public String readLine(String prompt) {
        AtomicReference<String> result = new AtomicReference<>("Безымянный");
        CountDownLatch latch = new CountDownLatch(1);
        runOnUiThread(() -> {
            EditText input = new EditText(this);
            input.setSingleLine(true);
            input.setTextColor(text);
            input.setHintTextColor(0xff9b9085);
            input.setHint("Имя героя");
            new AlertDialog.Builder(this)
                    .setTitle(prompt)
                    .setView(input)
                    .setCancelable(false)
                    .setPositiveButton("Начать путь", (d, w) -> {
                        String s = input.getText().toString().trim();
                        result.set(s.isEmpty() ? "Безымянный" : s);
                        latch.countDown();
                    })
                    .show();
        });
        await(latch);
        return result.get();
    }

    public String choose(String kind, String[] labels, String[] tags, boolean[] enabled) {
        AtomicReference<String> result = new AtomicReference<>(tags.length > 0 ? tags[0] : "");
        CountDownLatch latch = new CountDownLatch(1);
        runOnUiThread(() -> {
            pendingKind = kind;
            pendingLabels = labels;
            pendingTags = tags;
            pendingEnabled = enabled;
            pendingLatch = latch;
            pendingResult = result;
            hasPendingChoice = true;
            setActionButtonState(true);
        });
        await(latch);
        return result.get();
    }

    private void showPendingChoiceDialog() {
        if (!hasPendingChoice || pendingLatch == null || pendingResult == null) return;
        if (currentChoiceDialog != null && currentChoiceDialog.isShowing()) {
            currentChoiceDialog.dismiss();
        }

        LinearLayout choices = new LinearLayout(this);
        choices.setOrientation(LinearLayout.VERTICAL);
        choices.setPadding(12, 8, 12, 8);

        AlertDialog dialog = new AlertDialog.Builder(this)
                .setTitle(titleFor(pendingKind))
                .setView(choices)
                .setCancelable(true)
                .setNegativeButton("Закрыть", (d, w) -> d.dismiss())
                .create();

        for (int i = 0; i < pendingLabels.length; i++) {
            final int index = i;
            boolean isEnabled = i < pendingEnabled.length ? pendingEnabled[i] : true;
            Button b = new Button(this);
            b.setText(pendingLabels[i]);
            b.setTextColor(isEnabled ? text : 0xff77716b);
            b.setAllCaps(false);
            b.setTextSize(14);
            b.setGravity(Gravity.CENTER_VERTICAL);
            b.setBackground(rounded(isEnabled ? 0xff332b35 : 0xff211e24));
            b.setEnabled(isEnabled);

            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1, -2);
            lp.bottomMargin = 7;
            choices.addView(b, lp);

            b.setOnClickListener(v -> {
                if (index < pendingTags.length) {
                    pendingResult.set(pendingTags[index]);
                }
                hasPendingChoice = false;
                setActionButtonState(false);
                dialog.dismiss();
                pendingLatch.countDown();
            });
        }

        currentChoiceDialog = dialog;
        dialog.show();
    }

    private String titleFor(String kind) {
        switch (kind) {
            case "class": return "Выбери свой путь";
            case "mode": return "Сложность";
            case "door": return "Куда отправимся?";
            case "battle": return "Твой ход";
            case "shop": return "Торговец";
            default: return "Выбор действия";
        }
    }

    public void pauseGame() {
        CountDownLatch latch = new CountDownLatch(1);
        runOnUiThread(() -> new AlertDialog.Builder(this)
                .setMessage("Осмотреться и продолжить?")
                .setPositiveButton("Дальше", (d, w) -> latch.countDown())
                .setCancelable(false)
                .show());
        await(latch);
    }

    private void await(CountDownLatch latch) {
        try {
            latch.await();
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }
    }

    @Override
    protected void onDestroy() {
        if (currentChoiceDialog != null && currentChoiceDialog.isShowing()) {
            currentChoiceDialog.dismiss();
        }
        super.onDestroy();
    }
}
