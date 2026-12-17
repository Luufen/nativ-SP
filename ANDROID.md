# Android mobile profiles

[中文](README.zh-CN.md) · [Project and build prerequisites](README.md)

This fork extends [Luufen/nativ-SP](https://github.com/Luufen/nativ-SP) at 93bf363. Only local.nativ.pcsd00001 currently opts in. A profile tunes an already supported game. It cannot add missing runtime support.

## Play

Choose a preset in the Android launcher before starting the game. Green stretches the picture to fill the screen by default. Amber keeps the original proportions and may leave side bars. Changes take effect on the next game launch.

| Preset | Render scale | Target FPS | Anisotropy | Shadow filter |
| --- | --- | --- | --- | --- |
| Low (default, 1080p) | 2× | 30 | 2× | 0 |
| Medium (1080p) | 2× | 60 | 8× | 2 |
| High (2K+) | 3× | 60 | 8× | 2 |

The labels describe scale tiers. A 960×544 target scales to 1920×1088 or 2880×1632. The display, individual render passes and actual FPS can differ. The profile requests 60 Hz and sustained performance where supported. Neither guarantees a frame rate.

Drag to look, tap the aim control to toggle aiming, then tilt to fine-tune. The four face buttons follow a thumb arc in landscape when the right stick is hidden. The invisible menu between Select and Start has no touch target.

Each preset initializes settings-hq4-N.ini once in app files (N = 0, 1, 2). Later launches keep edits and apply the selected aspect. hq4-tier stores the selection and hq4-fit requests original proportions. Existing language settings take priority over the profile default.

## Build and extend

With the upstream Linux or WSL environment, your own game files and a built title, run these commands from the checkout. Rebuild the native runtime after changing input code.

~~~sh
bash runtime/platform/android/setup-toolchain.sh
vitarecomp export-apk PCSD00001 game.apk --abi arm64 --data apart
~~~

Keep game data, generated game code, signing keys and exported packages private. For a new title, add its exact package to [Profile.forPackage](runtime/platform/android/Profile.java). Choose aim, arc, hideMenu, sustained, refresh and language independently. Use 0 for no refresh request and null to leave language unset. Review the tier settings in Profile.make. Keep the PCSD00001 libult launch exception in pipeline/vitarecomp.py scoped to that title.

## Host checks

Run with a JDK 11+, Python 3 and a C compiler. The export test skips APK creation without the upstream Android toolchain. On device, verify native touch prompts, aiming, rotation, saved preferences and frame pacing before enabling another title.

~~~sh
tmp=$(mktemp -d)
javac --release 11 -d "$tmp" runtime/platform/android/Profile.java runtime/tests/ProfileTest.java
java -ea -cp "$tmp" org.projectnativ.app.ProfileTest
cc -std=c99 -Iruntime/ui runtime/tests/mobile_layout_test.c -lm -o "$tmp/layout" && "$tmp/layout"
cc -std=c99 -Iruntime/ui runtime/tests/touch_controls_test.c -lm -o "$tmp/touch" && "$tmp/touch"
python3 dev/test_export_apk.py
~~~
