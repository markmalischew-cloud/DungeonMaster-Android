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
    private TextView headerTitle, headerSubtitle, stateBadge;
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
    private final int panel = Color.rgb(26, 22, 31);
    private final int headerBg = Color.rgb(21, 18, 26);
    private final int gold = Color.rgb(214, 168, 86);
    private final int goldSoft = Color.rgb(156, 126, 74);
    private final int text = Color.rgb(232, 224, 210);
    private final int muted = Color.rgb(142, 132, 122);

    @Override
    public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().setStatusBarColor(bg);
        getWindow().setNavigationBarColor(bg);

        root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(bg);

        // Шапка с нормальным заголовком и статусом
        LinearLayout headerCard = new LinearLayout(this);
        headerCard.setOrientation(LinearLayout.VERTICAL);
        headerCard.setGravity(Gravity.CENTER);
        headerCard.setBackground(cardDrawable(headerBg, 0xff6e5632, 22, 2));
        headerCard.setPadding(16, 14, 16, 14);

        headerTitle = new TextView(this);
        headerTitle.setText("DUNGEON MASTER");
        headerTitle.setTextColor(gold);
        headerTitle.setTextSize(20);
        headerTitle.setLetterSpacing(0.06f);
        headerTitle.setGravity(Gravity.CENTER);
        headerTitle.setTypeface(Typeface.SERIF, Typeface.BOLD);

        headerSubtitle = new TextView(this);
        headerSubtitle.setText("Хроники мрачного подземелья");
        headerSubtitle.setTextColor(muted);
        headerSubtitle.setTextSize(12);
        headerSubtitle.setGravity(Gravity.CENTER);
        headerSubtitle.setTypeface(Typeface.SERIF, Typeface.ITALIC);
        headerSubtitle.setPadding(0, 2, 0, 8);

        stateBadge = new TextView(this);
        stateBadge.setText("Подготовка экспедиции...");
        stateBadge.setTextColor(goldSoft);
        stateBadge.setTextSize(12);
        stateBadge.setGravity(Gravity.CENTER);
        stateBadge.setTypeface(Typeface.SANS_SERIF, Typeface.BOLD);
        stateBadge.setBackground(cardDrawable(0xff2b2433, 0xff4a3d2d, 999, 1));
        stateBadge.setPadding(14, 4, 14, 4);

        headerCard.addView(headerTitle);
        headerCard.addView(headerSubtitle);
        headerCard.addView(stateBadge);

        LinearLayout.LayoutParams headerLp = new LinearLayout.LayoutParams(-1, -2);
        headerLp.setMargins(14, 12, 14, 6);
        root.addView(headerCard, headerLp);

        // Журнал событий
        scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.setVerticalScrollBarEnabled(false);

        log = new LinearLayout(this);
        log.setOrientation(LinearLayout.VERTICAL);
        log.setPadding(14, 8, 14, 18);
        scroll.addView(log);

        root.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1f));

        // Панель управления ниже журнала
        LinearLayout actionBar = new LinearLayout(this);
        actionBar.setOrientation(LinearLayout.HORIZONTAL);
        actionBar.setGravity(Gravity.CENTER);
        actionBar.setPadding(14, 6, 14, 6);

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

        // Нижняя строка
        TextView footer = new TextView(this);
        footer.setText("DARK FANTASY  •  OFFLINE RPG");
        footer.setTextColor(0xff6b6056);
        footer.setGravity(Gravity.CENTER);
        footer.setPadding(8, 2, 8, 12);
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
                stateBadge.setText("Путь завершён");
                appendText("\nИгра завершена.");
            });
        }, "DungeonGame").start();
    }

    private GradientDrawable cardDrawable(int fillColor, int strokeColor, float radius, int strokeWidth) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(fillColor);
        d.setCornerRadius(radius);
        d.setStroke(strokeWidth, strokeColor);
        return d;
    }

    private void setActionButtonState(boolean active) {
        openActionsBtn.setEnabled(active);
        if (active) {
            openActionsBtn.setText("Открыть меню действий (" + pendingLabels.length + ")");
            openActionsBtn.setTextColor(gold);
            openActionsBtn.setBackground(cardDrawable(0xff3b2d3e, gold, 18, 2));
            stateBadge.setText("Требуется выбор: " + titleFor(pendingKind));
            stateBadge.setTextColor(gold);
        } else {
            openActionsBtn.setText("Действия");
            openActionsBtn.setTextColor(0xff77716b);
            openActionsBtn.setBackground(cardDrawable(0xff1c1921, 0xff3a3340, 18, 1));
            if (!finished) {
                stateBadge.setText("В подземелье...");
                stateBadge.setTextColor(goldSoft);
            }
        }
    }

    public void appendText(String value) {
        runOnUiThread(() -> {
            String clean = value == null ? "" : value.trim();
            if (clean.isEmpty()) return;

            boolean isTitle = clean.startsWith("◆") || clean.contains("===");
            TextView line = new TextView(this);
            line.setText(clean);
            line.setTextColor(isTitle ? gold : text);
            line.setTextSize(isTitle ? 16 : 15);
            line.setTypeface(Typeface.SERIF, isTitle ? Typeface.BOLD : Typeface.NORMAL);
            line.setGravity(isTitle ? Gravity.CENTER : Gravity.START);
            line.setLineSpacing(4, 1.05f);
            line.setPadding(16, isTitle ? 12 : 11, 16, isTitle ? 12 : 11);
            line.setBackground(cardDrawable(
                    isTitle ? 0xff29212e : panel,
                    isTitle ? 0xff7a5d32 : 0xff463b33,
                    16,
                    1
            ));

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
            stateBadge.setText("Ввод имени героя");
            EditText input = new EditText(this);
            input.setSingleLine(true);
            input.setTextColor(text);
            input.setHintTextColor(0xff9b9085);
            input.setHint("Например: Аларик");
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
        choices.setPadding(14, 10, 14, 8);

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
            b.setBackground(cardDrawable(
                    isEnabled ? 0xff332938 : 0xff201d24,
                    isEnabled ? 0xff6b5538 : 0xff342f3a,
                    16,
                    1
            ));
            b.setEnabled(isEnabled);

            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1, -2);
            lp.bottomMargin = 8;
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
            case "mode": return "Уровень сложности";
            case "door": return "Куда отправимся?";
            case "battle": return "Твой ход в бою";
            case "shop": return "Лавка торговца";
            default: return "Выбор действия";
        }
    }

    public void pauseGame() {
        CountDownLatch latch = new CountDownLatch(1);
        runOnUiThread(() -> {
            stateBadge.setText("Пауза");
            new AlertDialog.Builder(this)
                    .setMessage("Осмотреться и продолжить?")
                    .setPositiveButton("Дальше", (d, w) -> latch.countDown())
                    .setCancelable(false)
                    .show();
        });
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
