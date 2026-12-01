# SiXiang 现状（一页纸，全部带证据指针）

> 这份文件只写「现在能验证到什么」，不写计划。目标是 twoyi 形态的完整两仪，**尚未达成**；
> 下面把已达成与未达成逐条分开，每条都指向可复现的命令或 CI run。
>
> 2026-11-29 接手复核：`cbe66e17` 的 UI job 实际是 failure；三处回归已修，
> `sixiang-ui` run `46226590782` 为 11/11 PASS（含稳定 shell）。当前 APK 4,301,595 B，
> sha256 `8ccdb59aa5dacff6b66edd330d7899fa2e48791811684a138a1d924844f9775e`（代码提交 `67553392`）。
>
> 2026-12-01 应用容器：真实 APK Activity 已能内嵌运行（`GuestAppRuntime`，
> 自有 Resources/PackageManager/native 库路径），guest 的 `startActivity` 在同一个容器里
> 换页并保留返回栈。`sixiang-ui` run `46566715106` 为 17/17 PASS；代码提交 `e2d6b220`，
> APK 提交 `431d9885`，4,334,450 B，sha256
> `0452edef8e717d7032fc8f49931ec213131bc7c006659fb59e8c375c55fdb854`。

## 1. 能用的东西

| 能力 | 证据 |
|---|---|
| APK 可装可起，界面是容器形态（状态栏 / guest 画面 / 任务栏 / 最近 / 设置 / 终端 / 键盘） | CI `46226590782`（11/11 verdict，`ui-evidence` 分支 `ui.png`） |
| 真实 APK 的 Activity 在容器内嵌窗口运行（DexClassLoader、APK Resources/Theme、`GuestPackageManager`、native lib 路径） | `sixiang-ui` `46566715106`：`PASS: a real APK Activity ran inside the app`、`PASS: the guest PackageManager sees its own package`；`ui-guest.png` |
| 应用管理器：扫描/安装/运行/删除 `files/guestapps` 内的 APK；“运行”进入嵌入容器（`sixiang.activity` 缺省取 APK 第一个 Activity） | 同 run：`PASS: the guest APK manager found an installed app`、`PASS: an APK was installed into the container` |
| 第二个 guest Activity（真实 `res/layout` + `R.id`）在**同一容器内**换页，返回键回到上一个 Activity | `sixiang-ui` `46566715106`：`PASS: a second guest Activity started in the same container`、`PASS: back returned to the previous guest Activity`；logcat `guest started: .../SecondActivity` → `guest resumed: .../MainActivity`，`topResumedActivity=io.sixiang/.MainActivity`，`ui-second.png` / `ui-back.png` |
| guest 画面由 **guest 自己合成**：`sx wms` 把每个窗口的 memfd surface 贴进宿主给的 buffer | `wms: frame 300 slot=0 windows=1 focus=0` |
| 每个窗口是**独立 guest 进程 + 独立 surface** | `wms: window 0 'CLOCK' 200x120 pid=3880 at 26,50`、`app: window 'CLOCK' 200x120 pid=3880` |
| 窗口可拖动（标题栏）、可切换（任务栏 chip）、可关闭（标题栏 `x` / app「关闭窗口」） | `wms: drag start window 0 'CLOCK'` → `wms: window 0 'CLOCK' moved to 26,152` |
| 输入分发在 guest：命中判定、z 序、焦点、窗口内坐标派发 | `app: CLOCK touch 74,50` |
| guest 有自己的 init：`init.rc` → 属性 → 服务表 → 监督重生 | `init: rc: service wms …` / `init: rc: service sm …` / `init: rc: service sh …` / `init: boot complete (3 services)` |
| 键盘/文本进 guest，由 guest 用自带点阵字库渲染 | `PASS: typed text reached the guest` |
| 原始 binder parcel 能从 guest 交到宿主、由宿主在自己的 binder_proc 里发出，并**到达真实节点** | 假 code → `-74 UNKNOWN_TRANSACTION`（`PASS: a raw guest parcel reached the real servicemanager`） |
| 被监督的第二个服务 `sx sh` 是**真的 `/system/bin/sh`（mksh）**：两个 pipe 接到它的 stdin/stdout，app 的「终端」通过 abstract socket `<wm>-sh` 直连 | CI `46226590782`（11/11 PASS，`PASS: the container shell service is live and attached`；接入 1 次，断开 0 次） |
| 图标里的每个程序（toybox applet）**在自己的窗口里跑**：wms 把它的 stdout/stderr 重定向到文件，再起 `sx app 3 <file>` 用 guest 点阵字库把输出画进一个独立 surface；窗口体内上下拖动可滚动（带滚动条） | 本机整栈（真 wms + host-sim）实测：`wms: started toybox 'ls /'` → `wms: output window 'LS'` → `app: window 'LS' 244x154`；导出 ppm 采样窗口区 = 底色 `08 0c 10` 15097 px + 文字 `c8 f0 d0` 303 px；宿主收到 `win 1 0 LS`；拖动（30 行输出）→ `app: TEXT scroll 2/30 … 6/30` |
| 窗口体内的手势**转发给窗口进程**（以前只处理标题栏拖动，体内动作被丢弃） | `wms: input_drag` → `input 0/1/2 <窗口内坐标>`，实测 `app: LS touch 74,100` → `74,82` → `74,65` |
| 界面上有「系统」面板：点一下向 guest 要服务表（`svcs`）与属性表（`props`），面板列出**名称 + pid** 与 **键 = 值**，数据来自 `sx sm` 与 `init` 写下的 `prop/` 而不是写死 | 本机整栈实测：`host: svcs` → `guest| svc 1` / `svcitem wms 17172` / `svcend`；`guest| prop 2` / `propitem ro.sixiang.build si-6` / `propend`；guest 日志 `wms: service table: 1 entries`、`wms: properties: 2` |

进程树：

```
app → sx init → sx wms → sx app N (每个窗口一个进程)
                        → toybox …（图标 3..15 是真的 toybox 进程）
       └──────→ sx sh → /system/bin/sh (mksh)   （第二个被监督的服务，真 shell）
```

## 2. 没达成的两处（硬缺口）

### R8 真实方法调用：仍 `BAD_TYPE`

- 现状：`getService / checkService / listServices` 一律回 4 字节 `0x80000001`（`BAD_TYPE`），
  空 parcel 也一样。传输层没问题（假 code 能拿到 `-74`）。
- 已排除的三条取证路径（都是实测，不是推测）：
  1. `AIBinder_prepareTransaction(真实服务)` → `-38`，`BpBinder` 没有 interface descriptor；
  2. `AParcel_marshal`（缓冲区给 72，或按 `getDataSize` 精确给）→ `-22`；
  3. `dlopen("libbinder.so")` → 应用无权限（`dlopen:` 后 `dlerror()` 为空，说明被命名空间拒绝）。
- 要做完这一步，需要一份「libbinder 真实写出的 token 字节」作参照，而它在 app 进程内取不到；
  可行方向：系统侧（shell uid）取参照、或在 guest 里截获 `/dev/binder` 的写缓冲。

### AOSP 启动栈：符号闭包已闭合，卡在 root 能力

- **闭包这一项已经完成，可复现判定**：

  ```
  $ OUT=/tmp/ir/sym bash sixiang/rom/symdiff.sh /tmp/ir
  staged=/tmp/ir undef=553 defined=213328 missing=0
  closure complete: every symbol init imports is defined
  ```

  `init` 导入的 553 个符号全部有定义（不是「补到不报错」，是扫描后 0 条未定义）。
  做法是**叠加式** `libbase.so`：真 libbase 换 SONAME 成 `lbase.so` 由我们的库 `DT_NEEDED`，
  我们的库只补缺的那些（`libvendorsupport`、`libdm`、`libprocessgroup` 的几个入口、
  `Trim` / `WriteFullyAtOffset` / `Join(set)`、`__gcov_*`）。详见 `docs/ROM-PROBE.md`。

- **跑起来的结果**：`mini_loader --interp linker64 init` 现在跳过整个符号墙、跑到
  `init` 自己的代码（`si-shim: ready` 后 `rc=134`，即第一阶段 `mount(tmpfs,/dev)` 失败后的
  `LOG(FATAL)`）。直接进第二阶段能看到它自己的日志：

  ```
  <6>init: init second stage started!
  <3>init: Unable to write -1000 to /proc/1/oom_score_adj: open() failed: No such file or directory
  <3>init: Could not read properties from '/plat_property_contexts': No such file or directory
  ```

- **剩下的阻塞不是代码**：`mount` 要 `CAP_SYS_ADMIN`、`/proc/1` 是宿主的 init、
  `/dev/kmsg` 是 `0600 root`、属性上下文来自第一阶段的 bind mount、`/sys/fs/selinux` 不可读。
  真机 `/system/bin/init` 本身是 `0600 root:root`，app uid 读都读不到。
- `dalvikvm` 也探了：`/apex/com.android.art/bin/dalvikvm` 能执行，但
  `Failed to initialize runtime`——独立起 ART 同样要 zygote 铺好的 boot image。
- 因此 `zygote` / `system_server` / `SurfaceFlinger` 在这个沙箱里起不来；容器里跑的是
  我们自己的 init / 窗口服务器 / 输入分发，形状对（pid 1 + 服务表 + 监督重生 + 进程 + surface + IPC），
  不是 AOSP 的那套。`docs/ROM-PROBE.md` 第 4 节把每一条缺失都列了实测结果。

## 3. 怎么自己验一遍

```bash
# 手机
adb install -r sixiang/app/dist/SiXiang.apk && adb shell am start -n io.sixiang/.MainActivity
# 自动启动容器；点 CLOCK/PAINT/METER 开窗口，拖标题栏移动，点任务栏 chip 切窗口，
# 终端里看 init/wms/app/binder 的日志

# 本机（不用模拟器）验 guest 侧
gcc -O2 -o /tmp/g/sx sixiang/guest/demo/sx.c
python3 sixiang/tools/host-sim.py --ctl sx-test --tap 0.8:44,72 --drag 3.0:30,40:30,150 &
SIXIANG_CTL=sx-test SIXIANG_ROOT=/tmp/g SIXIANG_LINKER=/tmp/g/ld.sh \
  SIXIANG_SELF=/tmp/g/sx SIXIANG_TOYBOX=/bin/echo SIXIANG_WM=sx-wm-t /tmp/g/sx init
```

`sixiang/docs/SIXIANG-APK.md` 里有更细的验收表（U1–U8 / R1–R9）、§9 的 R8 实验矩阵，
以及每一轮 CI run 的原文摘录。