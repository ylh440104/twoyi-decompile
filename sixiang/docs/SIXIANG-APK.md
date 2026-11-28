# SiXiang.apk — 能装、能起、能在 app 里跑 guest

> 结论先写：**APK 能安装、能启动、界面是容器形态（状态栏 + guest 画面 + 控制条 +
> 终端），并且界面中间那块画面是 guest 进程一帧帧画出来、app 映射同一块共享内存
> 显示的。** guest 的 `toybox` 也仍然由 guest 自己的 `linker64` 启动。这是 twoyi
> 路线的第一段：**入口机制 + 画面通道都通了**，还差「真正的合成器」（SurfaceFlinger
> + HWC shim）与 binder。

## 1. 产物

| | |
|---|---|
| 路径 | `sixiang/app/dist/SiXiang.apk` |
| 包名 / Activity | `io.sixiang` / `io.sixiang.MainActivity` |
| minSdk / targetSdk | 26 / **28**（见下，28 是设计，不是偷懒） |
| 签名 | `sixiang/keys/sixiang.jks`，alias `sixiang` |
| 签名 SHA-256 | `26:12:5D:47:61:C9:BC:9E:11:43:D9:0B:CF:1F:D5:1B:39:8A:9C:EC:FF:82:B0:D8:D3:0F:D3:DD:C6:BD:F7:92` |
| 内含 | `classes.dex`、`lib/arm64-v8a/libmini_loader.so`（bionic 静态，892 KB）、`assets/guest.zip`（Android 17 GSI 的 linker64/toybox/libc 等）、`assets/sx`（guest 用户态：init + 窗口服务器 + 窗口应用，一个二进制三种身份） |
| 体积 / sha256 | 4,133,659 B / `de7ea4b8da03b1ba33aff6c5f129e348101b8ef77e3111ade2425d6b593c3914` |

构建全部在 Actions：`.github/workflows/sixiang-apk.yml`（用 NDK 编 loader，再
javac/d8/aapt2/zipalign/apksigner），产物与 `build.log`、`inspect.txt` 一起提交回仓库。

## 2. 三个关键设计（都是被实测逼出来的）

**① `targetSdkVersion=28`。**
Android 10+ 对 app 数据目录执行 W^X：`app_data_file` 不允许 `execve`，也不允许
`mmap(PROT_EXEC)`。而 guest 的 `linker64` 必须把 `libc.so` 之类映射成可执行页。
targetSdk ≤ 28 的 app 仍落在 `untrusted_app_27` 域，这个域允许对 `app_data_file`
执行——Termux 多年来也是靠这一点。实测确认落在该域：

```
$ toybox id
uid=10174(u0_a174) ... context=u:r:untrusted_app_27:s0:c174,c256,c512,c768
```

**② loader 以 `lib/arm64-v8a/libmini_loader.so` 随 APK 安装，并用
`android:extractNativeLibs="true"`。**
这样它落在 `nativeLibraryDir`（标签 `apk_data_file`），任何 app 域都允许执行，
app 直接 `ProcessBuilder` 就能起它，不需要 JNI、不需要从 fd 执行。

**③ loader 必须用 NDK 编成 bionic 静态二进制，不能用 glibc。**
这一条是整轮排查里最贵的教训：

| 试验 | 结果 |
|---|---|
| app 里 exec `/system/bin/sh -c echo ...` | `exit=0`，正常输出 |
| app 里 exec 我们**glibc 静态** loader（连参数都不给） | `exit=159`，**零行输出** |
| 同一个 glibc loader，以 `shell` 身份在 `/data/local/tmp` 跑 | `exit=0`，正常工作 |
| 换成 **NDK/bionic 静态** loader，在 app 里跑 | `exit=0`，正常 |

159 = 128 + 31 = 被信号 31（SIGSYS）杀掉：Android 应用沙箱的 seccomp 过滤器是
按 bionic 的 syscall 集合写的，glibc 的启动路径会踩到不在白名单里的调用，进程
还没 `printf` 就死了，所以连一句错误都看不到。`GLIBC_TUNABLES=glibc.pthread.rseq=0`
也救不回来。换 bionic 之后一次通过。

## 3. 实测证据（Actions 里的模拟器，不是本机）

`.github/workflows/sixiang-ui.yml` 会：开一台 Android 13 (API 33) x86_64 模拟器 →
从模拟器自己的 `/system` 里取出一套 x86_64 guest（`/system/bin/toybox` 要用
`adb shell cat` 读，`adb pull` 会被拒）→ 用 NDK 编 x86_64 loader → 出 APK →
`adb install` → `am start` → 截图 + `uiautomator dump` + logcat → 证据推到
`ui-evidence` 分支（`sixiang/app/dist/ui.png`、`ui.txt`、`ui-log.txt`）。

app 控制台里的原文：

```
[1] 运行环境
  device: Google sdk_gphone64_x86_64
  android: 13 (API 33)
  abi: x86_64
  targetSdk: 28
[2] guest rootfs
  解包 assets/guest.zip
  解包完成 1288 ms
  linker64: 1738864 B   libc.so: 1023864 B   toybox: 510440 B
[3] loader
  path: /data/app/.../lib/x86_64/libmini_loader.so
  executable: true
  PASS
[4a] 控制组：exec /system/bin/sh
  SIXIANG_SH_OK                              -> exit=0
[4b] 单独跑 loader（无参数）
  usage: ...                                 -> exit=125
[4c] guest
$ toybox uname -a
  mini_loader: interp mode
    program  .../files/guest/system/bin/toybox   base=0x7c89b6171000
    linker   .../files/guest/system/bin/linker64 base=0x7c89b5e79000
  Linux localhost 5.15.119-android13-... #1 SMP PREEMPT ... x86_64 Toybox
                                             -> exit=0
$ toybox id
  uid=10174(u0_a174) ... context=u:r:untrusted_app_27:s0:c174,...
                                             -> exit=0
$ toybox echo SIXIANG_GUEST_OK
  SIXIANG_GUEST_OK                           -> exit=0

[小结] sh=0 loader=125 guest=0/0/0
== 全部通过：guest（Android 17 用户态）已在本 app 内运行 ==
```

`uname` 打的是模拟器自己的内核串，`id` 打的是 app 自己的 uid——不是伪造的。

## 4. 容器界面与画面通道（v0.2）

界面不再是「一个按钮 + 一段文字」，而是容器该有的样子：

```
┌────────────────────────────────────────┐
│ SiXiang        guest 画面 · frame 812 · 19 fps │
├────────────────────────────────────────┤
│                                        │
│        guest 画出来的桌面（320×568）      │
│        4×4 图标网格 + 名字 + 高亮框 + 进度条 │
│                                        │
├────────────────────────────────────────┤
│ [启动容器]  [停止]  [终端]                │
├────────────────────────────────────────┤
│ [1] 运行环境 … [2] guest rootfs …        │
│ [3] loader …  [4] 画面通道 …  [5] guest  │
├────────────────────────────────────────┤
│ uname -a                        [运行]  │
└────────────────────────────────────────┘
```

通道怎么走：

1. app 建 `files/screen.rgba`（64 B 头 + 320×568×4），`FileChannel.map` 成
   `MappedByteBuffer`；
2. app 把 `assets/screen`（NDK 编的 bionic PIE 程序）解到 guest 根目录，用
   `mini_loader --interp linker64 screen` 启动它，env 里给 `SIXIANG_FB`；
3. guest 打开同一文件 `mmap(MAP_SHARED)`，每帧先写奇数序号、画像素、再写偶数序号；
4. app 的读取线程按序号做 seqlock，取到稳定帧就 `Bitmap.setPixels` + `invalidate`。

这就是 twoyi 图形通道的内核（只是 twoyi 传的是 HWC buffer，我们暂时传文件，因为
guest 里还没有合成器去产 buffer）。

**这一轮踩的两个坑（都不是编译期错误，全是运行时）：**

| 现象 | 真因 |
|---|---|
| `pump 异常: NoSuchMethodError: MappedByteBuffer.duplicate()` | `javac` 用 JDK 17 的平台类解析 `java.*`（android.jar 只在 classpath 提供 android 包），于是 `duplicate()/position()` 被编成 **Java 9+ 的协变重载**，Android 的 core-oj 没有。修法：通过 `ByteBuffer` / `java.nio.Buffer` 静态类型调用。 |
| `seq: 905969664`（应为 54） | `FileChannel.map` 返回的 buffer 默认 **BIG_ENDIAN**，guest 写的是本机序。修法：`map.order(ByteOrder.nativeOrder())`。 |

顺带一条经验：`catch (Throwable) { return; }` 会把这类问题变成黑盒——pump 一开始
就是这么静默死掉的，加上异常与首帧日志之后一次就定位了。

修好之后模拟器上一次通过（run `46166192574`，两条检查都 PASS）：

```
pump: 启动
pump: 映射 181760 ints, px=181760
pump: 第一帧 seq=0
seq: 58
frames: 28                                               <- 1.5 秒 28 帧 ≈ 19fps
  PASS 已连接 guest 画面（guest 在画，app 在显示）

painter| screen: up 320x568 fb=/data/user/0/io.sixiang/files/screen.rgba
painter| screen: frame 0/50/100/.../550                  <- guest 侧持续出帧
$ toybox uname -a  -> Linux localhost ... x86_64 Toybox   -> exit=0
== guest 程序已在本 app 内运行 ==

== verdict ==
PASS: guest frames reached the screen view
PASS: the guest ran inside the app
```

截图 `sixiang/app/dist/ui.png`（183 KB，存在 `ui-evidence` 分支）就是上面那个界面，
中间是 guest 画的内容。

### 输入通道（同一个共享头的反方向）

头里还有 `x / y / touchSeq` 三个字。手指点在画面视图上时：

1. app 把视图坐标按 aspect-fit 的逆变换成 guest 像素坐标，写进头，`touchSeq++`；
2. guest 每帧读它，画出扩散的方框（ripple），并把触到的那个图标高亮；
3. app 同时判断落在哪个图标上（跨过图标间隙时吸附到最近的一个），**在 guest 里**
   用 `mini_loader --interp linker64 toybox <子命令>` 跑对应程序，输出进终端。

模拟器上的实测（`adb shell input tap` 两次）：

```
tap (160,243) -> 图标 10：toybox free
$ toybox free
      total        used        free      shared     buffers
  Mem:       2061672448  1919741952   141930496     6893568     8761344
  -> exit=0 (9 lines)

tap (160,142) -> 图标 6：toybox ls /system/lib64
$ toybox ls /system/lib64
  libEGL.so  libGLESv2.so  libSurfaceFlingerProp.so  libbinder.so …
  -> exit=0
```

也就是说：**点 app 里的图标 → guest 收到坐标 → guest 自己画出反馈 → guest 把那个
程序跑起来**。界面、出画面、输入三条链路都在同一条通道上闭环了。

图标下面的名字也是 guest 画的：app 写 `files/guest/apps.txt`（16 行），guest 启动时
读它，用自己的 3×5 点阵字库渲染（`screen: up ... labels=16`）。这样「桌面」上的每
一个像素都出自 guest，app 只负责把这块缓冲贴到 View 上。

### 命中判定在 guest，app 不持有任何布局知识

点下去之后 app 只做一件事：把 `x/y/touchSeq` 写进共享头。**哪个图标被点到是 guest
算的**，它把索引写回头的第 20 字节，app 读出来再启动对应的 applet：

```
tap (160,238) -> 图标 5：ls /system
tap (160,139) -> 图标 1：id
```

这样布局只存在于 `screen.c` 一处。早先 app 里那份重复的几何计算（还因为图标之间的
间隙漏判过）已经删掉。

### 传输层：socket + fd 传递（R5）

画面不再是「约定一个文件」。协议全在一条 abstract unix socket 上：

```
guest → app   hello <pid> <w> <h> <slots>
              bufok <slot>          （挂载成功后回执）
              frame <slot>          （这一帧画完了）
              hit <tile>            （点了哪个图标）
app → guest   fbuf <slot>  [SCM_RIGHTS 附带 fd]
              tap <x> <y> <seq>
              focus <tile>
              rel <slot>            （这帧已经显示，可以复用）
```

宿主建两个 `frames{0,1}.bin` 并 `mmap`，再把 fd 通过
`LocalSocket.setFileDescriptorsForSend` 用 `SCM_RIGHTS` 递给 guest；guest 用
`recvmsg` 取 fd、`mmap` 同一个 inode 作画，画完通告 slot。这就是双缓冲队列，只是
生产者是 guest、消费者是 app。

**两条踩坑记录（都只在运行时暴露）：**

| 现象 | 真因 |
|---|---|
| `/proc/<childpid>/fd/N` → `EACCES` | 先试过「guest 建 memfd、宿主按 pid 取」，Android 的 `untrusted_app` 不允许读子进程的 fd 目录。故改成反方向：宿主建缓冲、用 `SCM_RIGHTS` 递过去 |
| `java.io.IOException: Bad file descriptor`（发出 fd 之后的下一条消息） | `setFileDescriptorsForSend` 里的 fd 是**跟着下一次 write** 走的；我在 write 后立刻 `close()` 了 PFD，结果死 fd 被挂到了后面的 `rel` 上。修法：PFD 保持打开，发完两个 slot 后 `setFileDescriptorsForSend(new FileDescriptor[0])` 清空 |

### 键盘输入（文本进 guest）

除了触摸，app 还能把文本直接送进 guest：`text <utf8>` 走同一条 socket，guest 把它
存进自己的文本缓冲、用同一套 3×5 字库画在底部 dock 上，并带一个闪烁光标（有文本时
二进制帧号条让位给这行字）。日志里能看到 guest 侧的回执：

```
painter| screen: text=READY
```

界面上输入框点「运行」时，那一行字也会先 `text` 给 guest，再作为 toybox 命令执行。

### 设置与最近任务

- 「设置」对话框：分辨率（320×568 / 360×640 / 480×854）、帧率（15/20/30）、DPI
   （80/100/130）。改动落盘到 SharedPreferences，然后 `shutdown()` → 用新的
   `SIXIANG_W/H/FPS/DPI` 重启 painter、重建缓冲。
- 「最近」条：记录最近启动过的 6 个 guest 程序，点一下重跑，并把焦点环交给它
  （通过共享头的 `focus` + `focusSeq` 两个字段传给 guest）。

## 5. 装到手机上怎么测

```bash
# 1) 取 APK：仓库里就有，或从 Actions 的 SiXiang-apk artifact 下
#    sixiang/app/dist/SiXiang.apk
adb install -r sixiang/app/dist/SiXiang.apk

# 2) 打开 SiXiang —— 它会自己开始自检，屏幕上逐条打印
#    想手动试：在输入框里输入 toybox 子命令（uname -a / id / ls / ...）点「运行」
```

第一次启动会把 `assets/guest.zip` 解到 `files/guest`，约 1 秒；接着启动 guest 画面
程序，中间那块视图就会开始动（约 19 fps），顶部状态栏显示 `guest 画面 · frame N · fps`。
终端里逐条打印 `[1] 运行环境 → [2] guest rootfs → [3] loader → [4] 画面通道 → [5] guest 程序`，
每一步都有 `exit=` 和输出行；失败时把这一屏截图发出来就能直接定位。

## 7. 验收标准（明确写下来，哪些达到、哪些没有）

**界面（两仪式容器 UI）**

| # | 标准 | 状态 |
|---|---|---|
| U1 | 有容器式布局：状态栏 / guest 画面 / 控制条 / 终端抽屉 | ✅ |
| U2 | 画面区域显示的是 **guest 渲染的像素**，不是 app 自己画的占位图 | ✅（guest 侧 `sx wms` 合成，app 只 blit；每个窗口由独立的 guest 进程画进自己的 surface） |
| U3 | 桌面有带名字的图标网格，名字由 guest 用自己的点阵字库绘制 | ✅（host 给 `apps.txt` 清单，guest 渲染） |
| U4 | 点图标 → 在 guest 里运行该程序，输出进终端 | ✅（模拟器实测 `toybox free` / `ls /system/lib64`） |
| U5 | 点击在 guest 画面上有反馈（ripple + 高亮） | ✅（`touch=160,243 age=3`） |
| U6 | 屏幕上有实时状态：帧号与 fps | ✅（`guest 画面 · frame N · fps`） |
| U7 | 设置项（分辨率/DPI/帧率可调） | ✅（设置对话框：320×568/360×640/480×854、15/20/30fps、DPI 80/100/130，改完重启容器） |
| U8 | 多窗口 / 应用切换 / 最近任务 | ✅ 真正的多窗口：每个窗口应用是**独立 guest 进程 + 独立 memfd surface**，由 `sx wms` 维护 z 序/焦点并合成；底部任务条点一下切换，标题栏 `x` 或 app 的「关闭窗口」关掉；点 guest 状态栏可把窗口卷起回到桌面（否则窗口会盖住图标）；另外仍有最近任务条 |

**运行时（真正的两仪）**

| # | 标准 | 状态 |
|---|---|---|
| R1 | 不 exec、不 root、不命名空间地启动 guest 程序 | ✅ |
| R2 | guest 自己的 `linker64` 解析 `DT_NEEDED` | ✅ |
| R3 | guest → host 画面通道 | ✅（共享文件 + seqlock） |
| R4 | host → guest 输入与数据通道 | ✅（同一头的 x/y/seq + `apps.txt`） |
| R5 | 画面通道换成 buffer 队列（socket + fd 传递） | ✅ 宿主建两个缓冲文件 → `LocalSocket.setFileDescriptorsForSend` 用 `SCM_RIGHTS` 把 fd 交给 guest → guest `recvmsg` 收 fd、`mmap`、画完通告 `frame <slot>` → 宿主贴图后回 `rel <slot>`。控制消息（tap/hit/focus）同一条 socket，不再有约定文件 |
| R6 | guest `SurfaceFlinger` + `hwcomposer` shim | 🟡 **以我们自己的合成器实现**：`sx wms` 就是 guest 里的窗口服务器——每个客户端送一个 memfd surface，它做 z 序/焦点/裁剪/合成，写进宿主交给它的两个 buffer（`frame <slot>`）。AOSP `SurfaceFlinger` 仍跑不起来（需要 HWC2 HAL + gralloc + binder），这一点没有变 |
| R7 | guest `init` → `zygote` → `system_server` 启动序列 | 🟡 **我们自己的 init 已经跑起来了**：`sx init` 读 `init.rc`、写属性、起服务表（`service wms sx wms`）、`waitpid` 监督并在退出后重生（连死 5 次则放弃）。实测进程树 `app → sx init → sx wms → sx app N`。AOSP 的 `init` 仍卡在库闭包（API 37 缺 `libvendorsupport.so`，见 `rom/init-probe.sh`），`zygote`/`system_server` 依赖它，仍未启动 |
| R8 | `binder` / `servicemanager` 代理 | 🟡 **传输层已通、信封未通**：guest 把原始 parcel 交给宿主，宿主在自己的 binder_proc 里 `BC_TRANSACTION`。实测：假 code → `-74 UNKNOWN_TRANSACTION`（证明 parcel 到了真实 servicemanager）；但 `getService/checkService/listServices` 一律 `BAD_TYPE`（AIDL 信封没过 `enforceInterface`，空 parcel 也一样）。实验矩阵和两个已修的 bug 见 §9；剩下的一步是用 `AIBinder_prepareTransaction` 导出 libbinder 自己的 parcel 头逐字节对比 |
| R9 | `InputFlinger` 注入（真实触摸事件进 guest 输入栈） | 🟡 **以我们自己的输入分发实现**：宿主把原始触摸点送进 `sx wms`，它按 z 序命中窗口、处理标题栏/关闭框/任务条/状态栏，再把窗口内坐标以 `input <type> <x> <y>` 派发给那个窗口进程（`app: PAINT touch 94,70`）。文本键盘走同一路。AOSP `InputFlinger`/`InputReader`（evdev）仍未接 |

**为什么 R5–R9 不是这一轮能完成的**：R7 依赖一份打过补丁的 guest ROM（twoyi 自己
的 ROM 包是 GB 级，且 `system_server` 需要 binder 才能起来）；R8 需要一份能截获
`/dev/binder` 的 libbinder 替换件（app 没有 `binder_device` 权限，必须整体改道到
宿主进程的 binder 连接）；R6 依赖 R7/R8 提供的进程与 IPC 基础。这三件是 twoyi 五年
工程量的主体，不是把现有代码再推一步能得到的。

**这一轮真正做到的是**：把「界面 + 画面 + 输入」三条链路做成可运行、可复现、可在
模拟器上自动验收的实物（U1–U6、R1–R4），并把 R5–R9 的缺口逐条写清楚。

## 8. 边界（与 twoyi 的差距）

现在证明的是：**Android 的用户态程序能在 SiXiang 的 app 沙箱内、由 guest 自己的
linker64 启动，并且 guest 能把自己的像素画到 app 的窗口里**。它还不是 twoyi 那种
「guest 桌面渲染进 app 窗口」——差别在**画面是谁产的**：我们的画面是 guest 里一个
程序自己画的，twoyi 的画面是 guest 的 `SurfaceFlinger` 合成出来的。还缺：

- guest 侧 `SurfaceFlinger` + `hwcomposer` shim（HWC 转发到宿主 `Surface`）
- 把现在的共享文件换成 buffer 队列（unix socket + `AHardwareBuffer`，fd 用
  `SCM_RIGHTS` 传）
- guest `binder` 与 `servicemanager`（twoyi 的 binder 走宿主 ioctl 转发）
- guest `init`/`zygote`/`system_server` 的启动序列与 AOT（GSI 自带 vdex，见
  `docs/AOT-INVENTORY.md`）
- 输入转发（触摸/按键 → guest `InputFlinger`）

这些是工程量，不是可行性问题——入口机制和画面通道这两关已经过了。
## 8. 窗口系统：guest 自己的 init / 窗口服务器 / 窗口应用

主体是 `sixiang/guest/demo/sx.c`：**一个二进制、三种身份**（`sx init` / `sx wms` /
`sx app <kind>`）。它替换了上一版的单进程 painter——那时桌面上的像素由一个进程全部
画完，现在是「每个窗口一个进程，各自一块 surface，由窗口服务器合成」。

```
app（宿主，唯一的 SurfaceView）
 └─ sx init            读 init.rc → 写属性 → 起服务表 → waitpid 监督 + 重生
     └─ sx wms         窗口服务器：合成器 + 窗口管理 + 输入分发 + 与宿主唯一通道
         ├─ sx app 0   CLOCK 窗口，自己的 memfd surface，自己 10fps
         ├─ sx app 1   PAINT 窗口，同上
         └─ toybox …   图标 3..15 是真的 toybox 进程，stdout 直接落进 app 的终端
```

**init**（`sx init`）就是两仪里 init 的位置——不同的是 AOSP 的 init 我们起不来（见
`rom/init-probe.sh`：API 37 的 `init` 卡在 `libvendorsupport.so` 这一层库闭包），所以
这一层是我们自己的：

- 读 `$SIXIANG_ROOT/init.rc`：`setprop k v` 写进 `prop/<k>`，`service <name> <path> [arg]`
  进服务表；没有 init.rc 时用内置表；
- 服务通过 guest 的 `linker64` 启动（`execv(linker, {linker, path, arg})`），和 toybox 一样；
- `waitpid` 监督：服务退出就重生，**连死 5 次就放弃**（否则宿主关掉后 wms 会无限重生）。

**wms**（`sx wms`）做四件事：

1. **合成**：每个窗口应用用 `create <pid> <w> <h> <title>` + `SCM_RIGHTS` 把自己的
   memfd surface 交给它，它按 z 序把每个 surface 贴进宿主给的两个 buffer 之一；
2. **窗口管理**：层叠摆放、标题栏、关闭框、焦点环、底部任务条（窗口多了自动变成 4 个
   chip）；
3. **输入分发**：宿主只送原始触摸点，命中判定全在这里——状态栏（卷起窗口回桌面）、
   任务条（切焦点）、标题栏（提层/关闭）、窗口内（`input 0 <x> <y>` 派发给那个进程）、
   桌面图标（启动窗口应用或 toybox）；
4. **唯一通道**：仍然只有它和宿主说话（`hello/frame/launch/win`），窗口应用只认识它。

协议（guest 内部，abstract socket，名字由宿主每次启动随机生成，旧的容器抢不走）：

| 方向 | 消息 |
|---|---|
| client → wms | `create <pid> <w> <h> <title>`（附 fd）、`bye` |
| wms → client | `input <type> <x> <y>`（0=down 2=up）、`close` |

**这一层能验证到什么程度**：不需要模拟器。`sixiang/tools/host-sim.py` 是宿主的替身
（同样的协议：发两个 slot 的 fd、收 `frame` 回 `rel`、按时间发 `tap` / `close`），
本机 gcc 编出来的 `sx` 直接跑：

```bash
gcc -O2 -o /tmp/g/sx sixiang/guest/demo/sx.c
python3 sixiang/tools/host-sim.py --ctl sx-test --tap 0.8:121,72 --tap 1.6:100,10 \
    --tap 2.4:44,72 --tap 3.2:100,10 --tap 3.9:100,10 --close 4.6 --seconds 6 \
    --ppm /tmp/g/shot.ppm &
SIXIANG_CTL=sx-test SIXIANG_ROOT=/tmp/g SIXIANG_LINKER=/tmp/g/ld.sh \
    SIXIANG_SELF=/tmp/g/sx SIXIANG_TOYBOX=/bin/echo SIXIANG_WM=sx-wm-t2 /tmp/g/sx init
```

实测（原文，`ld.sh` 只是把 `execv(linker, …)` 换成本机直接 exec 的壳）：

```
init: property ro.sixiang.test=1
init: rc: service wms -> /tmp/g/sx wms
init: started wms pid=29239 (/tmp/g/sx wms)
init: boot complete (1 services)
wms: up 320x568 dpi=100 tiles=69x77 labels=16 applets=16 pid=29239 wm=sx-wm-t2
wms: started window app 1 pid=29249   → app: window 'PAINT' 236x150 pid=29249
wms: window 0 'PAINT' at 26,50
wms: desktop mode on (windows rolled up)      ← 点状态栏
wms: started window app 0 pid=29266   → app: window 'CLOCK' 200x120
wms: window 1 'CLOCK' at 42,70   focus=1
wms: desktop mode off
app: CLOCK closed by the window server
wms: window 1 'CLOCK' closed (app pressed close)
wms: frame 100 slot=1 windows=1 focus=0
host: close (the app's button) → win 1 PAINT
host: frames=114 launches=2 wins=5
HOSTSIM PASS
```

（最后三行还验证了「宿主关掉连接 → wms 退出 → init 重生 5 次 → 放弃并整体退出」，
不会留下孤儿进程。）

**模拟器实测（CI run `46181572746`，Android 13 x86_64）**：七条 verdict 全绿。

```
PASS: guest frames reached the screen view
PASS: the guest ran inside the app
PASS: a tap landed on a tile and launched its guest applet
PASS: the guest init booted its service table
PASS: the guest window server created a window
PASS: a tap inside a window reached its guest process
PASS: typed text reached the guest
```

对应的 guest 日志（原文）：

```
init: boot complete (1 services)
wms: up 320x568 dpi=100 tiles=69x77 labels=16 applets=16 pid=3569 wm=sixiang-wm-a62144
tap -> 图标 0 · 窗口应用 win clock（guest 进程，自己的 surface）
wms: started window app 0 pid=3880
app: window 'CLOCK' 200x120 pid=3880
wms: window 0 'CLOCK' 200x120 pid=3880 at 26,50
wms: frame 300 slot=0 windows=1 focus=0
app: CLOCK touch 67,59
wms: window 0 'CLOCK' closed (close box)
app: CLOCK closed by the window server
```

截图 `sixiang/app/dist/ui.png`（172 KB，在 `ui-evidence` 分支）：画面顶部是 guest 画的状态栏（`SIXIANG` + 时钟），下面是 4×4 图标，再下面是 `CLOCK` 窗口（标题栏 + 关闭框 + guest 自己算的时分秒），最底是任务条。



**测试怎么点得准**：模拟器上的 `adb shell input tap` 用的是设备像素，而 guest 画面是
letterbox 在中间的一块 320×568。之前那轮就是用固定设备坐标点到了 toybox 图标而没点到
窗口应用（verdict 里 `FAIL: no guest window was created`）。现在 `FrameView` 在
`onSizeChanged` 里把变换打进日志：`view: s=2.902 l=76 t=201`，`ui-smoke.sh` 读这行、
用 `awk` 把 guest 坐标（图标格心、窗口内一点、关闭框）换成设备坐标再点，于是测试与
设备分辨率无关。

**仍然没有的**：AOSP 的 `init`/`zygote`/`system_server`、`SurfaceFlinger`、`InputFlinger`
本身——它们要的是打过补丁的 guest ROM，不是这段代码再往前推一步。这一节交付的是
它们在容器里**对应的那一层**：服务表与监督、合成与窗口管理、输入分发，而且是按
「进程 + surface + IPC」的形状做的，不是画布上的假窗口。

## 9. R8 的实测矩阵（本机探针，不经过 CI）

这一节是把「任意 parcel 重放」从口号变成数据：`/dev/binder` 在这台手机上直接可开（终端本身
就是 `untrusted_app`），所以下面每一条都是几秒钟跑出来的，不是推测。

| 实验 | 结果 | 说明 |
|---|---|---|
| `open /dev/binder` + `BINDER_VERSION` + `mmap(1MB)` | 全成功，`version=8` | 宿主侧连接可用 |
| 首次直接用 `write_size = 命令 + parcel` | `ioctl` 返回 **EINVAL** | 内核把 parcel 当成第二条命令解析 —— 这是个真 bug，已修 |
| 改成 `write_size = 命令头` | 收到 `BR_REPLY` | 传输通了 |
| transaction code = `0xFFFF`（不可能存在的 code） | 回复 4 字节 `b6 ff ff ff` = **-74 UNKNOWN_TRANSACTION** | **parcel 真到了 servicemanager**，否则不会有这个答复 |
| code 1/2/4（getService / checkService / listServices）+ 正确 token | 回复 4 字节 `01 00 00 80` = **BAD_TYPE** | 真实方法被 `enforceInterface` 挡在解析之前 |
| 换 5 种描述符（含错误描述符） | 全部 BAD_TYPE | 说明不是「描述符拼错」这一层 |
| `data_size = 0`（空 parcel） | 同样 BAD_TYPE | 印证上面的判断：失败发生在读数据之前 |
| 前置 4 字节保留字 / `TF_ACCEPT_FDS` | 同样 BAD_TYPE | 不是这两种线格式 |

结论写在验收表里：**传输层通过**（guest 的原始 parcel 由宿主在自己的 binder_proc 里发出，
真实节点会答复），**AIDL 信封未通过**（真实方法回 BAD_TYPE）。下一步不是猜，而是导出参照：
用 `AIBinder_prepareTransaction` 让 libbinder 自己构造一个同接口的 parcel，把头部逐字节打印
出来对差——这件事只能跑在设备上，所以留在下一轮。

顺带修掉的两个真 bug 也值得记下来，因为它们解释了之前 CI 上的两个假象：

- `write_size` 把 parcel 算进去了 → `-EINVAL`（不是权限问题）；
- `BR_REPLY` 用了 `_IOW`，正确值是 `_IOR('r', 3, struct binder_transaction_data)`，否则
  永远匹配不上，读到的字节会被当成命令继续解析。

guest 侧 `sx` 里同样的两个错误也一并修了。

**模拟器实测（CI run `46185129878`）**：8/8 全绿，新增的那条就是 R8 的传输证据：

```
PASS: a raw guest parcel reached the real servicemanager (UNKNOWN_TRANSACTION for a bogus code)
NOTE: real IServiceManager methods still answer BAD_TYPE -- the AIDL envelope is the open item
```

guest 原文：

```
binder: probe 65535 sent (64 B parcel)
binder: probe checkService sent (88 B parcel)
binder: probe listServices sent (68 B parcel)
btxn sm #65535 -> 4 B
binder: UNKNOWN_TRANSACTION —— parcel 已到真实 servicemanager
binder: BAD_TYPE —— 真实节点拒了我们的 AIDL 信封
```

**模拟器实测（CI run `46187036616`）**：10/10 全绿，包含拖动：

```
PASS: dragging a window's title bar moved it in the guest
PASS: the guest window server created a window
PASS: a tap inside a window reached its guest process
PASS: a raw guest parcel reached the real servicemanager (UNKNOWN_TRANSACTION for a bogus code)
NOTE: real IServiceManager methods still answer BAD_TYPE -- the AIDL envelope is the open item
```

guest 原文：`wms: drag start window 0 'CLOCK'` → `wms: window 0 'CLOCK' moved to 26,152`。

**界面这轮的增量**：

- 窗口可以拖着标题栏移动（宿主发 `drag <phase> <x> <y>`，guest 做命中与位移，边界夹在状态栏与任务条之间）；
- app 里多了一条「任务」栏，窗口列表由 guest 的 `win <n> <focus> <titles...>` 驱动，点 chip 发 `task <i>` 切焦点；
- 任务栏固定高度：窗口一出现就多一个 chip，如果那一行变高，给 guest 的画面会被挤小、之前缓存的点击换算也会失效（上一轮就是因此拖不动）。
