# SiXiang 现状（一页纸，全部带证据指针）

> 这份文件只写「现在能验证到什么」，不写计划。目标是 twoyi 形态的完整两仪，**尚未达成**；
> 下面把已达成与未达成逐条分开，每条都指向可复现的命令或 CI run。

## 1. 能用的东西

| 能力 | 证据 |
|---|---|
| APK 可装可起，界面是容器形态（状态栏 / guest 画面 / 任务栏 / 最近 / 设置 / 终端 / 键盘） | CI `46190965048`（10/10 verdict，`ui-evidence` 分支 `ui.png` 172 KB） |
| guest 画面由 **guest 自己合成**：`sx wms` 把每个窗口的 memfd surface 贴进宿主给的 buffer | `wms: frame 300 slot=0 windows=1 focus=0` |
| 每个窗口是**独立 guest 进程 + 独立 surface** | `wms: window 0 'CLOCK' 200x120 pid=3880 at 26,50`、`app: window 'CLOCK' 200x120 pid=3880` |
| 窗口可拖动（标题栏）、可切换（任务栏 chip）、可关闭（标题栏 `x` / app「关闭窗口」） | `wms: drag start window 0 'CLOCK'` → `wms: window 0 'CLOCK' moved to 26,152` |
| 输入分发在 guest：命中判定、z 序、焦点、窗口内坐标派发 | `app: CLOCK touch 74,50` |
| guest 有自己的 init：`init.rc` → 属性 → 服务表 → 监督重生 | `init: rc: service wms …` / `init: rc: service sh …` / `init: boot complete (2 services)` |
| 键盘/文本进 guest，由 guest 用自带点阵字库渲染 | `PASS: typed text reached the guest` |
| 原始 binder parcel 能从 guest 交到宿主、由宿主在自己的 binder_proc 里发出，并**到达真实节点** | 假 code → `-74 UNKNOWN_TRANSACTION`（`PASS: a raw guest parcel reached the real servicemanager`） |

进程树：

```
app → sx init → sx wms → sx app N (每个窗口一个进程)
                        → toybox …（图标 3..15 是真的 toybox 进程）
       └──────→ sx sh（第二个被监督的服务）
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

### AOSP 启动栈：被环境挡住

- 用用户提供的 API 37 `init` 实跑（`sixiang/rom/init-probe.sh`）：linker 起来后卡在库闭包，
  缺 `libvendorsupport.so`（本机任何路径都没有，属 API 37 新增）。
- 换设备同源 API 33 `init`：**读不到**——真机 `/system/bin/init` 是 `0600 root:root`，
  app uid 直接 `Permission denied`（本轮用 system shell 身份实测）。
- 因此 `zygote` / `system_server` / `SurfaceFlinger` / `InputFlinger` 仍未启动；容器里跑的是
  我们自己的 init / 窗口服务器 / 输入分发，形状对（进程 + surface + IPC），但不是 AOSP 的那套。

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
