# 从「能跑程序」到「起一整台 Android」还缺什么（清单，不是承诺）

> 这份文件是为了让下一步可执行：列出 R6–R9 所需的**具体文件、公开来源、验收方式**。
> 目前仓库里**没有**这些文件，也没有任何一步被标成完成。凡是本文件里写「待做」的，
> 就是没做。

## 0. 结论先写

宿主侧（SiXiang.apk 本体）已经完整：容器 UI、guest 渲染的桌面、设置、最近任务、
socket + `SCM_RIGHTS` 的双缓冲队列、触摸与文本输入。缺的是**guest 侧要跑起真正的
Android 系统服务**，它需要的不是几千行代码，而是**一份打过补丁的 ROM + 一个 binder
改道层**。

## 1. 需要的 ROM 与其公开来源

| 用途 | 具体文件 | 公开来源 |
|---|---|---|
| guest 运行时 | `system/bin/{init,app_process64,linker64,surfaceflinger,servicemanager,installd}` | AOSP GSI（`developer.android.com/topic/generic-system-image/releases` 上的 `aosp_arm64-*.zip`，直链稳定、无需登录）；或 twoyi 仓库 release 里的 ROM 包（`github.com/twoyi/twoyi/releases`） |
| framework | `system/framework/{framework.jar,services.jar,framework-res.apk,ext.jar}` + `system/framework/oat/arm64/*.vdex,*.art` | 同上（AOT 已在 GSI 内，见 `AOT-INVENTORY.md`） |
| 图形 | `system/lib64/{libbinder,libui,libgui,libhwui,libEGL,libGLESv2,libvulkan,libgralloctypes}.so`、`system/bin/{surfaceflinger,bootanim}` | 同上 |
| binder / IPC | `system/lib64/{libbinder,libbinder_ndk,libhidlbase,libutils,libcutils,libbase}.so`、`system/etc/{init.rc,ld.config.txt,vndkcorevariant.libraries.txt}` | 同上 |
| HAL 桩 | `hwcomposer.*.so`、`gralloc.*.so`、`android.hardware.graphics.*` | GSI 自带真实 HAL，需要 **shim** 让它们转发到宿主 `Surface`/`AHardwareBuffer`（twoyi 的做法：`hwcomposer.twoyi.so` + unix socket 递 buffer） |

本仓库现在只带了 15 个文件（linker64、libc、libm、libdl、libc++、libz、libcrypto、
liblog、libselinux、libpackagelistparser、libpcre2、ld-android、toybox、screen、
mini_loader），远不够起 `system_server`。

**为什么没直接下下来**：这些包 1–2 GB，不能进 git；CI 里下载需要固定 URL + 校验和，
而 GSI 的 URL 带日期戳、twoyi 的 ROM 是 release 附件（需要在 workflow 里固化一个
tag + sha256）。这件事可以做，但它是「搬运 + 校验」的工程决定，不是代码问题，需要
先确定用哪个来源，我不想在没有你确认的情况下往仓库里引入 GB 级外部依赖。

## 2. 四件事的顺序、验收方式

### R8 binder 改道（先做，其它三项都依赖它）

*做法*：guest 的 `libbinder` 换成一层 shim——`transact()` 不调 `ioctl(/dev/binder)`，
而是把 parcel 字节流写进一条 unix socket；宿主用**自己进程**的 binder 连接重放这次
事务，再把回复 parcel 发回。

*为什么必须这样*：`untrusted_app` 打不开 `/dev/binder` 之外的域；而 app 进程本身通过
libbinder 有合法连接（每个 app 进程启动时都会 `open("/dev/binder")`）。所以宿主能
替 guest 做 ioctl，guest 不能自己做。

*验收*：guest 里一个程序用改道后的 libbinder 调 `defaultServiceManager()->getService("activity")`
拿到 handle，并把 `getInterfaceDescriptor()` 打出来。

*本轮已做的探针*：app 尝试 `ParcelFileDescriptor.open("/dev/binder")` 并用
`SCM_RIGHTS` 递给 guest，guest 做 `BINDER_VERSION`。结果见 §3。

### R7 init → zygote → system_server

*做法*：用 ROM 的 `init` 在 filesDir 里搭一套最小 rootfs（`/system`、`/data`、`/proc`
都指向真实路径或 bind 等价物），用 `LD_PRELOAD`/改道层接管 `mount`、`property_set`、
`exec`；`zygote` 用 `app_process64` 起，再 fork `system_server`。

*验收*：`dumpsys activity` 能在 guest 里返回 `system_server` 的 pid；宿主里能看到
guest 的 `system_server` 进程存活。

### R6 SurfaceFlinger + HWC shim

*做法*：guest 的 `surfaceflinger` 用 shim 版 `hwcomposer`，把每个 layer 合成到一块
`AHardwareBuffer`/memfd，然后通过我们已有的 socket 把 fd 传给宿主，宿主在
`SurfaceView` 上贴。**这正是 R5 已经打通的机制**（`SCM_RIGHTS` + 双缓冲），只是把
「guest 里的 demo 程序」换成「真正的合成器输出」。

*验收*：guest 启动 `surfaceflinger` 后，宿主画面出现 guest 的状态栏/开机动画，而不是
我们画的桌面。

### R9 InputFlinger 注入

*做法*：把宿主的触摸/按键事件按 guest `InputFlinger` 能接受的格式注入（走改道后的
binder 调 `InputManager`，或直接写 `/dev/input` 不可行时的替代路径）。

*验收*：在 guest 的画面上点一个真实 Android 控件（例如设置里的开关），状态真的变化。

## 3. 探针结果（实际跑出来的，不是推测）

CI run `46175023959`（模拟器 Android 13 x86_64），guest 侧 `screen` 程序输出：

```
binder: 打开 /dev/binder 成功（probe）              ← app 侧
painter| screen: binder fd=4 ioctl rc=0 errno=0 version=8
painter| screen: binder txn rc=0 errno=0 w=68/68 r=12
painter| screen: binder reply failed cmd=0x7205
```

逐条读：

1. `ParcelFileDescriptor.open("/dev/binder")` 在 app 里**成功** —— `untrusted_app` 允许
   打开 binder 设备（这正是 libbinder 自己做的事）。
2. fd 经 `SCM_RIGHTS` 递给 guest 后，guest 的 `ioctl(BINDER_VERSION)` 返回
   `rc=0, version=8` —— **外部进程可以驱动这个连接**，驱动不检查调用者是不是开 fd 的那个 task。
3. guest 发 `BC_TRANSACTION` 给 handle 0（servicemanager，code=1 GET_SERVICE）：
   写缓冲 `68/68` 全部被消费，说明事务被解析接受了；但读回来的是
   `BR_DEAD_REPLY (0x7205)`。

`BR_DEAD_REPLY` 的含义是「目标节点不存在」。也就是说：**handle 0 在这个连接上看不到
`servicemanager` 的 context manager 节点**。`BINDER_VERSION` 能过而事务不成，说明驱动
允许我们借用连接，但不认为我们有 servicemanager 的引用。

**结论与下一步**：R8 不能走「guest 直接借 fd 发事务」这条捷径。要走的是我原先说的
改道方案——**guest 把 parcel 字节流和 code/handle 用我们的 socket 发给宿主，宿主在
自己的 task 上下文里用 libbinder 重放这次 `transact()`**，再把回复 parcel 发回。
这样 SELinux/驱动的绑定关系仍然属于 app 进程本身，guest 只是提供字节。

这也解释了为什么 twoyi 必须改 libbinder：绕不过「谁是调用者」这件事。

**这一步没做**：宿主侧重放需要 `IBinder::transact` 的 native 入口（JNI 或 NDK 编译的
小库），而当前设计是「无 JNI」。要么接受引入一个小 JNI 层（几十行，只做 transact），
要么把这层做成独立 native 可执行文件（走同样的 socket），后者与现有架构一致。

### 3.1 已经做了：宿主侧 relay（JNI + libbinder_ndk）

在 `sixiang/jni/binder_bridge.c` 里用 NDK 的 `libbinder_ndk` 实现了宿主侧调用，
`BinderBridge.canGetService(name)` 由 app 在自己的 task 上下文里执行。模拟器实测：

```
binder: 打开 /dev/binder 成功（probe）
screen: binder fd=4 ioctl rc=0 errno=0 version=8      ← guest 借用连接 OK
screen: binder txn rc=0 w=68/68 r=12
screen: binder reply failed cmd=0x7205                 ← guest 自己发：DEAD_REPLY
relay: getService("activity") -> 有句柄                 ← 宿主代做：成功
```

结论：**「谁是调用者」这件事确实不能绕过**，但「guest 发起 + 宿主执行」这条路是通的。
这一步的产物：APK 里多一个 `lib/<abi>/libsixiang_binder.so`（约 6.8 KB）。

**还没做的**：让 guest 能发**任意** parcel 的 `transact()`（比如 `system_server` 的
服务调用）。差的是把 `AParcel` 的原始字节搬进搬出——NDK 的 AParcel 接口是类型化的
（`AParcel_writeInt32/String/...`），要搬运任意字节得自己写一层按类型分发的编解码，
或者改用私有 `libbinder`（app 链接不到）。这是 R8 剩下的那一半。

### 3.2 NDK 的一个坑

CI 上的 NDK 30.0.16248370 的 sysroot 里**没有** `android/binder_manager.h`（只有
`binder_ibinder.h` / `binder_parcel.h` 等）。`AServiceManager_getService` 的符号在
`libbinder_ndk.so` 里，所以我们自己声明原型、直接 `-lbinder_ndk` 链接。构建脚本已
按「有头文件就编、没有就跳过」处理，不会因此把 APK 构建搞挂。

---

**一句话**：R6–R9 是「搬 ROM + 写 binder 改道 + 写 HWC shim」三件事，前两件是几周
量级的活，第三件依赖前两件。宿主侧这一半已经可用，管道（socket + fd 传递）已打通，
binder 的路由边界也已经用实测划清楚了。
---

## 6. 现状（本轮更新）

| 项 | 现在是什么 |
|---|---|
| R6 | 以 `sx wms` 实现：客户端送 memfd surface，它做 z 序/裁剪/合成，写进宿主的双 buffer。AOSP `SurfaceFlinger` 仍不可运行（HWC2 HAL + gralloc + binder） |
| R7 | 以 `sx init` 实现：`init.rc` → 属性 → 服务表 → `waitpid` 监督重生。AOSP `init` 仍卡在 API 37 库闭包（本目录 `init-probe.sh`），`zygote`/`system_server` 因此仍不启动 |
| R8 | 宿主侧 relay 已实测（`AServiceManager_getService` 拿到句柄）；任意 parcel 的 `transact()` 重放仍未接 |
| R9 | 以 `sx wms` 的输入分发实现：原始触摸点 → 命中判定 → `input <type> <x> <y>` 派发给窗口进程。AOSP `InputFlinger`/`InputReader`（evdev）仍未接 |

进程树、协议与本机可复现的实测记录见 `SIXIANG-APK.md` §8。
