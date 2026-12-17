# Project Nativ 安卓增强版

[English](ANDROID.md) · [项目介绍和编译前提](README.md)

基于 [Luufen/nativ-SP](https://github.com/Luufen/nativ-SP) 的 93bf363 提交。首个启用预设的游戏是《神秘海域：黄金深渊》PCSD00001。其他包名默认沿用原启动页。添加配置只会调整已有的运行能力，无法补齐游戏缺少的系统接口。

## 使用方法

启动游戏前，在安卓启动页选择画质。绿色表示默认拉伸铺满，黄色表示保持原比例，屏幕两侧可能留黑边。下次启动游戏时生效。

| 档位 | 渲染倍率 | 目标帧率 | 各向异性过滤 | 阴影过滤参数 |
| --- | --- | --- | --- | --- |
| 低档（默认，1080p） | 2× | 30 | 2× | 0 |
| 中档（1080p） | 2× | 60 | 8× | 2 |
| 高档（2K+） | 3× | 60 | 8× | 2 |

档位名称表示渲染倍率。以 960×544 为例，两档倍率对应 1920×1088 和 2880×1632。实际屏幕输出和各渲染阶段的分辨率可能不同。程序向系统请求 60 Hz，并在设备支持时启用持续性能模式。实际帧率取决于游戏和设备。

滑动转动视角，轻点瞄准键切换瞄准状态，瞄准时可用陀螺仪微调。宽屏横向且右摇杆隐藏时，右侧四键按拇指弧线排列。Select 和 Start 之间的菜单键隐藏后不占用触摸区域。

每档首次使用时在应用文件目录生成 settings-hq4-N.ini，N 为 0、1、2。后续保留各档修改并更新画面比例。hq4-tier 记录档位，hq4-fit 表示保持原比例。已有游戏语言设置优先。

## 构建及接入其他游戏

按上游说明准备 Linux 或 WSL 环境，使用自己的游戏文件完成游戏编译。在仓库根目录执行以下命令。改动触控代码后需重新编译原生运行时。

~~~sh
bash runtime/platform/android/setup-toolchain.sh
vitarecomp export-apk PCSD00001 game.apk --abi arm64 --data apart
~~~

游戏数据、生成的游戏代码、签名密钥和导出包仅供个人保管。接入新游戏时，在 [Profile.forPackage](runtime/platform/android/Profile.java) 中匹配完整包名，按需设置瞄准、弧形布局、隐藏菜单、持续性能、刷新率和语言。刷新率填 0 表示不指定，语言填 null 表示不设置。检查 Profile.make 中的画质参数。pipeline/vitarecomp.py 对 libult 的启动处理仅用于 PCSD00001。

## 本地验证

需要 JDK 11 以上、Python 3 和 C 编译器。缺少上游安卓工具链时，导出测试会跳过 APK 构建。新增游戏还需在真机验证原生触控提示、瞄准、旋转、设置保存和帧率稳定性。

~~~sh
tmp=$(mktemp -d)
javac --release 11 -d "$tmp" runtime/platform/android/Profile.java runtime/tests/ProfileTest.java
java -ea -cp "$tmp" org.projectnativ.app.ProfileTest
cc -std=c99 -Iruntime/ui runtime/tests/mobile_layout_test.c -lm -o "$tmp/layout" && "$tmp/layout"
cc -std=c99 -Iruntime/ui runtime/tests/touch_controls_test.c -lm -o "$tmp/touch" && "$tmp/touch"
python3 dev/test_export_apk.py
~~~
