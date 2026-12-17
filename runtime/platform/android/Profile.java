package org.projectnativ.app;
import java.util.*;
import java.io.*;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
final class Profile {
    static final class Options {
        final boolean aim, arc, hideMenu, sustained;
        final int refresh;
        final String language;
        Options(boolean aim, boolean arc, boolean hideMenu, boolean sustained, int refresh, String language) {
            this.aim=aim;
            this.arc=arc;
            this.hideMenu=hideMenu;
            this.sustained=sustained;
            this.refresh=refresh;
            this.language=language;
        }
    }
    static Options forPackage(String name) {
        if ("local.nativ.pcsd00001".equals(name))
            return new Options(true, true, true, true, 60, "zh_hant");
        return null;
    }

    static boolean stretch(File dir){
        return !new File(dir,"hq4-fit").isFile();
    }
    static void setStretch(File dir,boolean on)throws IOException{
        File flag=new File(dir,"hq4-fit");
        if(on)Files.deleteIfExists(flag.toPath());else flag.createNewFile();
        if(stretch(dir)!=on)throw new IOException("aspect preference");
    }
    static void applyAspect(File dir,File profile,Options options)throws IOException{
        List<String> src=Files.readAllLines(profile.toPath(),StandardCharsets.UTF_8);
        List<String> dst=new ArrayList<>();
        for(String line:src){
            int sep=line.indexOf('=');
            if(sep<0 || !"aspect".equals(line.substring(0,sep).trim()))dst.add(line);
        }
        if (options.language != null && src.stream().noneMatch(line -> line.trim().matches("game_lang\\s*=.*")))
            dst.add("game_lang = "+options.language);
        dst.add("aspect = "+(stretch(dir)?"stretch":"fit"));
        if(src.equals(dst))return;
        Path temp=new File(dir,profile.getName()+".aspect.tmp").toPath();
        Files.write(temp,dst,StandardCharsets.UTF_8);
        Files.move(temp,profile.toPath(),StandardCopyOption.REPLACE_EXISTING);
    }
    static int selected(java.io.File dir) {
        try {
            byte[] b=java.nio.file.Files.readAllBytes(new java.io.File(dir,"hq4-tier").toPath());
            if(b.length==1 && b[0]>=0 && b[0]<=2)return b[0];
        } catch(java.io.IOException ignored){}
        return 0;
    }
    static void select(java.io.File dir,int index) throws java.io.IOException {
        if(index<0 || index>2)throw new IllegalArgumentException();
        java.nio.file.Path temp=new java.io.File(dir,"hq4-tier.tmp").toPath();
        java.nio.file.Files.write(temp,new byte[]{(byte)index});
        java.nio.file.Files.move(temp,new java.io.File(dir,"hq4-tier").toPath(),java.nio.file.StandardCopyOption.REPLACE_EXISTING);
    }
    static List<String> make(List<String> lines, int tier) {
        Map<String,String> values=new LinkedHashMap<>();
        for(String l:lines){
            int i=l.indexOf('=');
            if(i<1 || l.trim().startsWith("#"))continue;
            values.put(l.substring(0,i).trim(),l.substring(i+1).trim());
        }
        values.put("render_scale",tier==2?"3":"2");
        values.put("full_res_world","1");
        values.put("anisotropy",tier==0?"2":"8");
        values.put("shadow_filter",tier==0?"0":"2");
        values.put("frame_rate",tier==0?"30":"60");
        values.put("post_aa","1");
        values.put("fsr","0");
        values.put("sharpen","0.35");
        values.put("present_mode","vsync");
        List<String> result=new ArrayList<>();
        for(Map.Entry<String,String> e:values.entrySet()) result.add(e.getKey()+" = "+e.getValue());
        return result;
    }
}
