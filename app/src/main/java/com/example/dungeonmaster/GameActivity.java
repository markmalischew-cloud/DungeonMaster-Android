package com.example.dungeonmaster;

import android.app.Activity;
import android.app.AlertDialog;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Bundle;
import android.text.InputType;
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
    private volatile boolean finished = false;
    private final int bg = Color.rgb(13, 12, 17), panel = Color.rgb(29, 25, 34), gold = Color.rgb(211, 165, 82), text = Color.rgb(230, 222, 207);

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().setStatusBarColor(bg); getWindow().setNavigationBarColor(bg);
        root = new LinearLayout(this); root.setOrientation(LinearLayout.VERTICAL); root.setBackgroundColor(bg);
        status = new TextView(this); status.setText("D U N G E O N   M A S T E R\nПодземелье ждёт тебя"); status.setTextColor(gold); status.setTextSize(18); status.setGravity(Gravity.CENTER); status.setTypeface(Typeface.SERIF, Typeface.BOLD); status.setPadding(12,18,12,18);
        root.addView(status, new LinearLayout.LayoutParams(-1,-2));
        scroll = new ScrollView(this); scroll.setFillViewport(true);
        log = new LinearLayout(this); log.setOrientation(LinearLayout.VERTICAL); log.setPadding(16,12,16,24); scroll.addView(log);
        root.addView(scroll, new LinearLayout.LayoutParams(-1,0,1));
        TextView footer = new TextView(this); footer.setText("DARK FANTASY  •  OFFLINE RPG"); footer.setTextColor(0xff766b60); footer.setGravity(Gravity.CENTER); footer.setPadding(8,10,8,14); footer.setTextSize(10); root.addView(footer);
        setContentView(root);
        appendText("Третью зиму идёт война. Деревни пустеют, реки несут пепел.\n\nТвоя история начинается...");
        new Thread(() -> { nativeStart(this); runOnUiThread(() -> { finished=true; appendText("\nИгра завершена."); }); }, "DungeonGame").start();
    }

    private GradientDrawable rounded(int color) { GradientDrawable d=new GradientDrawable(); d.setColor(color); d.setCornerRadius(18); d.setStroke(1,0xff51443a); return d; }
    public void appendText(String value) {
        runOnUiThread(() -> {
            TextView line=new TextView(this); line.setText(value); line.setTextColor(text); line.setTextSize(15); line.setTypeface(Typeface.SERIF); line.setLineSpacing(3,1f); line.setPadding(14,10,14,10); line.setBackground(rounded(panel));
            LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2); lp.bottomMargin=8; log.addView(line,lp); scroll.post(() -> scroll.fullScroll(View.FOCUS_DOWN));
        });
    }
    public void clearText() { runOnUiThread(() -> log.removeAllViews()); }
    public String readLine(String prompt) {
        AtomicReference<String> result=new AtomicReference<>("Безымянный"); CountDownLatch latch=new CountDownLatch(1);
        runOnUiThread(() -> { EditText input=new EditText(this); input.setSingleLine(true); input.setTextColor(text); input.setHintTextColor(0xff9b9085); input.setHint("Имя героя");
            new AlertDialog.Builder(this).setTitle(prompt).setView(input).setCancelable(false).setPositiveButton("Начать путь",(d,w)->{String s=input.getText().toString().trim(); result.set(s.isEmpty()?"Безымянный":s); latch.countDown();}).show(); });
        await(latch); return result.get();
    }
    public String choose(String kind,String[] labels,String[] tags,boolean[] enabled) {
        AtomicReference<String> result=new AtomicReference<>(tags.length>0?tags[0]:""); CountDownLatch latch=new CountDownLatch(1);
        runOnUiThread(() -> {
            LinearLayout choices=new LinearLayout(this); choices.setOrientation(LinearLayout.VERTICAL); choices.setPadding(12,4,12,8);
            AlertDialog dialog=new AlertDialog.Builder(this).setTitle(titleFor(kind)).setView(choices).setCancelable(false).create();
            for(int i=0;i<labels.length;i++){ final int index=i; Button b=new Button(this); b.setText(labels[i]); b.setTextColor(enabled[i]?text:0xff77716b); b.setAllCaps(false); b.setTextSize(14); b.setGravity(Gravity.CENTER_VERTICAL); b.setBackground(rounded(enabled[i]?0xff332b35:0xff211e24)); b.setEnabled(enabled[i]); LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2); lp.bottomMargin=7; choices.addView(b,lp); b.setOnClickListener(v->{result.set(tags[index]); dialog.dismiss(); latch.countDown();}); }
            dialog.show();
        });
        await(latch); return result.get();
    }
    private String titleFor(String kind) { switch(kind){case "class":return "Выбери свой путь";case "mode":return "Сложность";case "door":return "Куда отправимся?";case "battle":return "Твой ход";case "shop":return "Торговец";default:return "Выбор действия";} }
    public void pauseGame() { CountDownLatch latch=new CountDownLatch(1); runOnUiThread(()->new AlertDialog.Builder(this).setMessage("Осмотреться и продолжить?").setPositiveButton("Дальше",(d,w)->latch.countDown()).setCancelable(false).show()); await(latch); }
    private void await(CountDownLatch latch) { try { latch.await(); } catch(InterruptedException e) { Thread.currentThread().interrupt(); } }
}
