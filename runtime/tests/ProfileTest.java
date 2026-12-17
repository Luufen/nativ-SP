package org.projectnativ.app;

import java.io.File;
import java.nio.file.*;
import java.util.*;

public class ProfileTest {
    public static void main(String[] args) throws Exception {
        Profile.Options opts = Profile.forPackage("local.nativ.pcsd00001");
        assert opts.aim && opts.arc && opts.hideMenu;
        assert Profile.forPackage("local.nativ.other") == null;
        File dir = Files.createTempDirectory("nativ-test").toFile();
        assert Profile.stretch(dir) && Profile.selected(dir) == 0;
        for (boolean stretch : new boolean[]{true, false, true, false}) {
            Profile.setStretch(dir, stretch);
            for (int i = 0; i < 3; i++) {
                Profile.select(dir, i);
                assert Profile.selected(dir) == i;
                Path f = dir.toPath().resolve("tier" + i);
                List<String> base = Profile.make(Arrays.asList("gyro_aim = 0", "game_lang = en", "frame_rate = 20"), i);
                assert base.contains("render_scale = " + (i == 2 ? 3 : 2));
                assert base.contains("frame_rate = " + (i == 0 ? 30 : 60));
                assert base.contains("anisotropy = " + (i == 0 ? 2 : 8));
                assert base.contains("gyro_aim = 0");
                List<String> stale = new ArrayList<>(base);
                stale.add("aspect=stretch");
                stale.add("aspect = fill");
                Files.write(f, stale);
                Profile.applyAspect(dir, f.toFile(), opts);
                Profile.applyAspect(dir, f.toFile(), opts);
                base.add("aspect = " + (stretch ? "stretch" : "fit"));
                assert Files.readAllLines(f).equals(base);
                Files.delete(f);
            }
        }
        Files.write(dir.toPath().resolve("hq4-tier"), new byte[]{9});
        assert Profile.selected(dir) == 0;
        Files.delete(dir.toPath().resolve("hq4-tier"));
        Profile.setStretch(dir, true);
        Files.delete(dir.toPath());
        System.out.println("12 profile switches passed");
    }
}
