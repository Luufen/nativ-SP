package org.projectnativ.app;
import android.app.Activity;
import android.os.PowerManager;
import android.system.Os;
import android.util.Log;
import android.view.*;
import android.widget.*;
import android.app.AlertDialog;
import android.view.WindowManager;
import java.io.*;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

final class MobileOptions {
    private static final String TAG="NativMobile";
    private static boolean chinese() {
        return "zh".equals(Locale.getDefault().getLanguage());
    }
    static void prepare(Activity a) {
        Profile.Options options = Profile.forPackage(a.getPackageName());
        if (options == null) return;
        try {
            if(options.aim) Os.setenv("NATIV_MOBILE_AIM","1",true);
            if(options.arc) Os.setenv("NATIV_MOBILE_ARC","1",true);
            if(options.hideMenu) Os.setenv("NATIV_HIDE_MENU","1",true);
            File ext=a.getExternalFilesDir(null);
            if(ext==null) ext=a.getFilesDir();
            int tier=Profile.selected(ext);
            File hq=new File(ext,"settings-hq4-"+tier+".ini");
            if(!hq.exists()){
                List<String> lines=new ArrayList<>();
                for(String rel:new String[]{"settings.ini","Nativ/settings.ini","ProjectNativ/Nativ/settings.ini"}){
                    File f=new File(a.getFilesDir(),rel);
                    if(f.isFile()) lines.addAll(Files.readAllLines(f.toPath(),StandardCharsets.UTF_8));
                }
                File original=new File(ext,"settings.ini");
                if(original.isFile()) lines.addAll(Files.readAllLines(original.toPath(),StandardCharsets.UTF_8));
                File previous=new File(ext,tier==2?"settings-hq3.ini":"settings-hq2.ini");
                if(previous.isFile())lines.addAll(Files.readAllLines(previous.toPath(),StandardCharsets.UTF_8));
                File temp=new File(ext,hq.getName()+".tmp");
                Files.write(temp.toPath(),Profile.make(lines,tier),StandardCharsets.UTF_8);
                Files.move(temp.toPath(),hq.toPath());
            }
            Os.setenv("RECOMP_SETTINGS",hq.getAbsolutePath(),true);
            Log.i(TAG,"HQ profile ready "+hq.getName());
            try{
                Profile.applyAspect(ext,hq,options);
                Log.i(TAG,"aspect="+(Profile.stretch(ext)?"stretch":"fit"));
            }catch(IOException e){Log.w(TAG,"Keeping profile aspect",e);}
        } catch(Exception e){ Log.w(TAG,"Keeping normal settings",e); }
    }
    private static void paintMode(Switch control){
        boolean on=control.isChecked();
        float dp=control.getResources().getDisplayMetrics().density;
        android.graphics.drawable.GradientDrawable bg=new android.graphics.drawable.GradientDrawable();
        bg.setColor(on ? 0xff007452 : 0xffffc247);
        bg.setCornerRadius(10*dp);
        control.setBackground(new android.graphics.drawable.RippleDrawable(
            android.content.res.ColorStateList.valueOf(0x40000000),bg,null));
        control.setTextColor(on ? 0xffffffff : 0xff241600);
        control.setTypeface(android.graphics.Typeface.DEFAULT_BOLD);
        control.setText(!chinese() ? (on?"Fullscreen on · Stretch":"Fullscreen off · Original aspect") : on?"全屏已开启 · 拉伸铺满":"全屏已关闭 · 原比例不拉伸");
        control.setShowText(false);
        control.setThumbTintList(android.content.res.ColorStateList.valueOf(on?0xffffffff:0xff241600));
        control.setTrackTintList(android.content.res.ColorStateList.valueOf(on?0xff003629:0xffffefc3));
        control.setPadding((int)(16*dp),(int)(6*dp),(int)(16*dp),(int)(6*dp));
    }
    static void attach(Activity a, LinearLayout box, Button play) {
        if (Profile.forPackage(a.getPackageName()) == null) return;
        File dir=a.getExternalFilesDir(null);
        final File folder=dir==null?a.getFilesDir():dir;
        final Button quality=new Button(a);
        quality.setTag("hqPicker");
        final String[] labels= !chinese() ? new String[]{"Low · 1080p / 30 FPS","Medium · 1080p / 60 FPS","High · 2K+ / 60 FPS"} : new String[]{"低档 · 1080p / 30 FPS","中档 · 1080p / 60 FPS","高档 · 2K+ / 60 FPS"};
        quality.setText((chinese()?"画质预设  ":"Quality  ")+labels[Profile.selected(folder)]);
        quality.setOnClickListener(v -> new AlertDialog.Builder(a)
            .setTitle(chinese()?"画质与目标帧率 · 下次启动游戏生效":"Quality and target FPS on next start")
            .setSingleChoiceItems(!chinese()?labels:new String[]{"低档   1080p · 30 FPS · 2× 过滤","中档   1080p · 60 FPS · 8× 过滤","高档   2K+ · 60 FPS · 8× 过滤"},Profile.selected(folder),(dialog,index)->{
                try{
                    Profile.select(folder,index);
                    quality.setText((chinese()?"画质预设  ":"Quality  ")+labels[index]);
                }catch(Exception e){Toast.makeText(a,chinese()?"无法保存画质设置":"Could not save quality",Toast.LENGTH_LONG).show();}
                dialog.dismiss();
            }).setNegativeButton(chinese()?"取消":"Cancel",null).show());
        box.addView(quality,box.indexOfChild(play)+1);
        final Switch full=new Switch(a);
        full.setTag("hqFullscreen");
        full.setSwitchPadding((int)(16*a.getResources().getDisplayMetrics().density));
        full.setMinHeight((int)(48*a.getResources().getDisplayMetrics().density));
        full.setChecked(Profile.stretch(folder));
        paintMode(full);
        full.setOnClickListener(v->{
            try{Profile.setStretch(folder,full.isChecked());}
            catch(Exception e){
                full.setChecked(Profile.stretch(folder));
                Toast.makeText(a,chinese()?"无法保存显示设置":"Could not save display mode",Toast.LENGTH_LONG).show();
            }
            paintMode(full);
        });
        box.addView(full,box.indexOfChild(quality)+1);
    }
    static void applyDisplay(Activity a){
        Profile.Options options=Profile.forPackage(a.getPackageName());
        if (options==null) return;
        try {
            Window w=a.getWindow();
            WindowManager.LayoutParams p=w.getAttributes();
            if(p.preferredDisplayModeId==0 && options.refresh>0 && p.preferredRefreshRate!=options.refresh){
                p.preferredRefreshRate=options.refresh;
                w.setAttributes(p);
            }
            PowerManager pm=a.getSystemService(PowerManager.class);
            boolean sustained=options.sustained && pm!=null && pm.isSustainedPerformanceModeSupported();
            if(sustained)w.setSustainedPerformanceMode(true);
            Log.i(TAG,"requested Hz="+p.preferredRefreshRate+" sustained="+sustained);
        } catch(RuntimeException e){Log.w(TAG,"Display preference unavailable",e);}
    }
}
