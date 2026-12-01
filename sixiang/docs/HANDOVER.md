# 交接文档（SiXiang / 两仪复刻）

> 写给接手的人。只写事实和可复核的证据，不写愿望。
> 本文初稿写于 `cbe66e17`；2026-11-29 接手复核后的状态见下面的“接手复核”段。

> **2026-11-29 接手复核（本轮）**
>
> 交接时 `HEAD = cbe66e17` 的 UI job 实际是 **failure**（run `46211802370`），3 条 FAIL：
> `no guest frames arrived` / `the system panel never got data` / `the container shell never attached`。
> 日志定位到三处回归，已修复：
> 1. `sx init` 解析完 `init.rc` 后又把服务表覆盖成单个 `wms`（`nsvc = 1`），`sm`/`sh` 从未启动；
>    改为只在 `nsvc == 0` 时用内置 `wms` 兜底。
> 2. `startScreen` 固定等 3 s 再查帧，而 guest 的 ctl 连接约 3.7 s 才到，明明有帧却记 FAIL；
>    改为首帧到达时在 `blit()` 打印 PASS，15 s 只作失败诊断。
> 3. `boot()` 在 ctl 连接前就发 `svcs`/`props`，系统面板永远收不到；改为 `hello` 握手后发送。
>
> 另修：
> - Activity 被系统 relaunch 时，旧实例的 boot 线程和新实例抢同一个抽象 socket
>   （`Address already in use`，两份 init）。现在 `onDestroy` 总是停容器并置 `alive=false`，
>   `boot`/`startScreen` 在绑定和起进程前检查；同时补 `singleTask` 与更全的 `configChanges`，
>   实测不再重建。
> - shell 之前执行 `toybox sh`；Android toybox 没有 `sh` applet，退出 127，主机每 500 ms 重连。
>   现在 `SIXIANG_SHELL` 指向 guest 的 `/system/bin/sh`（mksh），bundle 已加入该文件，
>   接入后 0 次断开。
> - APK job 与 guest job 并发时，前者会把旧的 `guest/dist` 覆盖回 main；现在 APK job 只 stage
>   `sx-arm64`/`sx-build.log`，不 stage `sixiang-guest.zip`。
>
> 验证：`sixiang-ui` run `46226590782`（11/11 PASS，shell 稳定）；`sixiang-guest` run
> `46227168581`；`sixiang-apk` run `46227577349`。本轮验证的代码/APK 提交为 `67553392`
> （之后只有 docs 提交），APK 4,301,595 B，
> sha256 `8ccdb59aa5dacff6b66edd330d7899fa2e48791811684a138a1d924844f9775e`，
> `assets/guest.zip` 含 `system/bin/sh`。
>
> 核心缺口（未变）：SELinux/root、AOSP `init`/`zygote`/`system_server`/`SurfaceFlinger`、
> 真实 `IServiceManager` AIDL 信封。以上仍不是本轮能补的代码。

> **2026-12-01 应用容器（本轮新增）**
>
> 在无 root 的前提下，宿主进程现在能加载并运行**真实 APK 的 Activity**：
> - `GuestAppRuntime` 用 `DexClassLoader` 加载 APK，创建带 APK Resources（`framework-res.apk` + APK）、
>   主题、包名、私有数据目录和 `GuestPackageManager` 的 `ContextThemeWrapper`；
>   实例化 Activity 后把 `android.R.id.content` 嵌进 `MainActivity` 的容器层（有 “SiXiang · 容器”
>   标题栏与返回键），不是另开全屏 Activity。触摸/键盘由普通 View 事件进入 guest。
> - `GuestPackageManager` 覆盖 `PackageManager` 的 94 个抽象方法：包信息、ActivityInfo、
>   launch intent、application label/icon、installed lists、permission、uid、resolved intent
>   按 guest 包回答，其余委托宿主。
> - `GuestApkLibs` 解出 `lib/<abi>/*.so` 并同时交给 `DexClassLoader` 和
>   `ApplicationInfo.nativeLibraryDir`。
> - `GuestApps`/`AppsActivity`：扫描 `files/guestapps`、安装（SAF 或文件路径）、运行、删除。
> - `GuestParent` 拦截 guest 的 `finish()`/3 参与 4 参 `startActivityFromChild`。guest 的
>   `startActivity` 在**同一个容器**里换页：当前 Activity 暂停、内容移除，目标 Activity
>   创建后入栈；`finish()`/返回键弹栈并恢复上一个 Activity。`startActivityForResult`
>   的结果由容器回送（尚未单独断言）。`GuestAppActivity` 也复用 `GuestAppRuntime`，
>   不再带第二份加载器。样张 APK 使用真实 `res/layout` + `R.id` + `strings`。
>
> 验证：`sixiang-ui` run `46566715106` 为 **17/17 PASS**。多 Activity 链路：
> 冷启 `MainActivity`（`--ez sixiang.second true`）→ 样张 `MainActivity.startActivity`
> → `GuestParent.startActivityFromChild` → `GuestAppRuntime` 在容器内创建 `SecondActivity`
> （`guest started: .../SecondActivity`，`ui-second.png`）→ 返回键弹栈并恢复
> `MainActivity`（`guest resumed: .../MainActivity`，`ui-back.png`）；
> `topResumedActivity` 始终是宿主 `io.sixiang/.MainActivity`，没有另开 `GuestAppActivity`。
> `MainActivity` 从 `sixiang.activity` 取要启动的 Activity（缺省取 APK 的第一个），
> 应用管理器的「运行」也改为进入这个嵌入容器。其余 PASS 包括
> `a real APK Activity ran inside the app`、`the guest PackageManager sees its own package`、
> `an APK was installed into the container`。
> 代码提交 `e2d6b220`，APK 提交 `431d9885`，APK 4,334,450 B，sha256
> `0452edef8e717d7032fc8f49931ec213131bc7c006659fb59e8c375c55fdb854`。
>
> 仍未实现：guest 自己重写的 `onBackPressed` 尚未分发（返回键由容器弹栈）；
> Services/Providers/多进程、split APK、完整 AOSP 栈。

---

## 0. 一句话结论

**「完整实现两仪功能」没有完成。**

已完成的是：一个能在本机跑起来、CI 有断言的**容器运行时 + 宿主界面**，
一个在宿主进程内加载**真实 APK Activity** 的应用容器（`GuestAppRuntime`，
无 root/无安装，自有 Resources、PackageManager、native 库路径），
以及一套把 **AOSP 真 `init` 推到 `init.rc` 解析**的探针（但 `init` 起不了子服务）。

未完成的是两仪的**核心**：SELinux 域切换、zygote、system_server、
SurfaceFlinger（HWC/gralloc）、R8 `IServiceManager` 真方法、可启动 AOSP 镜像。

---

## 1. 现在能跑什么（可复现）

| 能力 | 入口 | 证据 |
|---|---|---|
| 容器 pid-1 监督循环，写 `prop/ro.boot.state` | `sixiang/guest/demo/sx.c` 的 `cmd_init` | CI `sixiang-ui` `46211387882` success |
| 容器服务表（name→pid） | `sx sm` | 同上（“the container reported its service table”） |
| 真 toybox shell 作为被监督服务 | `sx sh` | 同上（“container shell service is live”） |
| 独立进程 + 独立 surface 的窗口 | `sx app <kind> <file> <title>` | 同 run：`app: window 'LS' 244x154` |
| 窗口管理：标题栏拖动 / 窗口内滚动 / 点按转发 | `sx wms` | 同 run：`app: TEXT scroll 2/30 … 6/30`、`app: LS touch 74,100 → 74,82` |
| 程序输出窗口化（toybox → 文本窗口） | `sx wms` | 同 run：`wms: started toybox 'ls /'` → `output window 'LS'` |
| 容器属性机制（`setprop` 落盘 + 列表） | `sx` 的 `prop_set` / `props` | 同 run：`wms: properties: 2`、`propitem ro.sixiang.build si-6` |
| 宿主四面板界面：启动 / 停止 / 系统 / 镜像 | `sixiang/app/src/io/sixiang/MainActivity.java` | 同上 |
| 「系统」面板：实时取 guest `svcs`+`props` | 同上 | 同上 |
| 「镜像」面板：列 `files/rom/` 候选、size+mtime 校验、持久化 | 同上 | 同上 |
| 启动状态机 `booting → running` | `sx init` 写属性 + 宿主显示 | CI `sixiang-ui` `46211586391` success |

APK 产物：`sixiang/app/dist/SiXiang.apk`（CI `sixiang-apk` `46210536215` / `46210919408`）。

---

## 2. 代码地图

```
sixiang/
  guest/demo/sx.c        2260 行  容器运行时（init/sm/sh/app/wms + 属性 + 画布）
  app/src/io/sixiang/
    MainActivity.java    1487 行  宿主界面（四面板 + 触摸转发 + 画面显示）
    BinderBridge.java      79 行  宿主导通 guest 的 binder 尝试（未打通，见 §3）
  rom/
    init-probe.sh                 把设备 /system 的 init + linker64 + lib64 舞台化并跑起来
    symdiff.sh                    符号闭包判据（undef / defined / missing）
    libvendorsupport_stub.c       缺失符号的 shim + 崩溃定位器 + kmsg 日志
    libbase_shim.cpp              libbase 侧 shim
    fetch.sh / bionic-api37.zip   取 bionic 头/库
  rootfs/  apex/  apexd/  loader/  kwall/  aot/  tools/   其余子系统（CI 中构建）
  docs/                         见 §7 索引
```

---

## 3. 卡点（每一条都有实测，不是推测）

### 3.1 SELinux 子上下文：**当前硬阻塞**

`init` 在 app 域（`untrusted_app`）跑，走到 `vendor_init` 子上下文时死循环：

```
<2>init: Could not set execcon for 'u:r:vendor_init:s0': Permission denied
```

已做过的四轮否证（详见 `docs/ROM-PROBE.md` §4）：

1. 在 shim 里定义**无版本** `setexeccon` → 不生效：`init` 导入的是
   `setexeccon@LIBSELINUX_R`（版本化符号），未版本化定义覆盖不到。
2. 按 vaddr 直接改 ELF → 偏移算成 0，打坏 ELF 头（已从 `libs33` 恢复，`177 E L F` 校验）。
3. 按 `PT_LOAD` 正确换算（`file_off=0x14530`）→ 仍 `execcon_err=5034`。
4. 把 `abort` 拦截器从 `_exit(96)` 改成 `return` → `Starting service|zygote` 命中 0，一个服务都没起。

第五轮（本轮新增，纠正了上面的误判）：

- `init` 的 x 位曾丢失（`-rw-------`），这是某些 run 里 `Permission denied` 的真因，不是 SELinux。
  修法：`chmod +x system/bin/*`。
- 用符号表精确算出 `libselinux.so` 的入口并补丁为 `mov w0,#0; ret`：

  ```
  setexeccon          vaddr/file = 0x14530   (prologue: sub sp,sp,#0x30; stp x29,x30)
  is_selinux_enabled  vaddr/file = 0x113f0
  security_getenforce vaddr/file = 0x11750
  ```

  `objdump` 复核落位正确 → **仍然没有** `Starting service`，kmsg 里 12 条都是
  `sixiang: setexeccon intercepted`。
- 结论：`init` 走的是**我们自己的 shim** 里的拦截函数，不是 `libselinux.so` 的实现。
  但该字样在 `libvendorsupport.so`（`.text` 仅 356 B）、`lbase.so`（`.text` 173 KB，
  dynsym 无 `setexeccon`）、`libselinux.so`、`libc.so`、`libc++.so`、`liblog.so`、
  `libcutils.so`、`libbase.so`、`bin/init`、`bin/linker64` 里**都搜不到** ——
  说明这行 kmsg 是拼接输出（`"sixiang: "` + 函数名 + `" intercepted"` 分开存放），
  **按字符串反查调用点这条路走不通**。这一条没有结论，不要当成已解决。

### 3.2 就算打通 `setexeccon`，后面还有三道门

- **zygote** 需要 execmem（JIT 可执行内存），app 域被 deny。
- **system_server** 需要 binder 服务注册权限；`BinderBridge` 目前拿到 `BAD_TYPE`，
  因为 `IServiceManager` 需要系统侧 uid。
- **SurfaceFlinger** 需要 gralloc + HWC HAL，且要 binder 能连上 servicemanager。

所以「再打一个补丁就成」是错误预期。

### 3.3 素材现实（本轮实测）

| 位置 | 内容 | 缺什么 |
|---|---|---|
| `libs33/` (298 MB, 754 个 .so) | 设备 `/system/lib64` 的库集合，含 `libbinder.so`、`libandroid_runtime.so` | 无 `libsurfaceflinger.so`；无 `zygote64`/`system_server`/`init` 可执行体 |
| `sixiang/guest/out/system/bin` | 只有 `linker64`、`toybox` | 无 framework 可执行体 |
| 工作区全局 | 无 `*.img`/`*.tar*`/`*.qcow2`，无 >30 MB 单文件 | 无可启动镜像 |

探针用的真 `init` 是**直接读设备 `/system/bin/init`**（配 `libs33` 里的库），仓库里没有镜像。

> 注意：CI 侧曾产出过 `rootfs.tar.zst`（911 MB，run `46135232612`），
> 那是**产物**不是工作区素材；本地工作区里没有。

---

## 4. 环境限制（决定了很多事做不了）

- 未 root 的 app 沙箱；SELinux enforcing，域切换不可用。
- 无 Android SDK / 无 gradle：**Java 改动本地无法编译验证**，只能靠 CI。
- proot 内是 aarch64 **musl** gcc；可跑 `readelf`/`nm`/`objdump`/`python3`；**没有 curl**。
- `/tmp` 是易失的：探针装置（`/tmp/ir` 舞台、补丁后的 `init`、`lbase.so` 等）
  重启就没了，必须用 `rom/init-probe.sh` 重建。

---

## 5. 交接动作清单（按优先级）

### 路径 A：换环境（最可能真正走通）

1. 取一台 **有 root** 的设备或 Android 模拟器（userdebug）。
2. 目标是能 `setcon`/`setexeccon`，进而 `start zygote`。
3. 现在这套探针（`rom/init-probe.sh` + `rom/libvendorsupport_stub.c`）可以直接搬过去复用。

### 路径 B：不依赖 SELinux 的 twoyi 式路线（不需 root，但工作量大）

真两仪不是靠 `init → zygote → system_server` 这条链，而是把框架层跑在
**宿主进程内**（自绘 surface + 共享内存），只把 app 的 dex/native 放进容器。

1. 先做**一个 Activity 的最小闭环**：宿主进程内 `PathClassLoader` 加载
   容器里的 APK + 用 `SurfaceView` 当它的窗口 + 输入注入。
2. 成了再往上堆 `PackageManager` 替身 → `ActivityManager` 替身 → 自绘通知栏。
3. 这条路上**不要**再去碰 `setexeccon`。

### 路径 C：把已有产品面做厚（不碰系统层）

- 容器内安装 APK 的入口（目前只有 toybox 程序图标）。
- 分辨率 / DPI 切换并持久化。
- 截图、崩溃日志面板。

---

## 6. 工程操作须知（踩过的坑）

1. **git 在 FUSE 上直接 `git add` 会失败**（`unable to write .git/objects/xx/...`）。必须：
   ```sh
   export GIT_OBJECT_DIRECTORY=/tmp/objs
   export GIT_ALTERNATE_OBJECT_DIRECTORIES=$PWD/.git/objects
   # read-tree → add → write-tree → commit-tree -p origin/main → update-ref → push
   ```
2. **回滚不能用 `origin/main~1`**：CI 会自己往远端提交 APK/证据，父提交会变。
   必须 `git show <显式提交>:<path>` 取文件，并核对 `diff_lines=0`。
3. **CI 等待-判定竞态**：早期 `sixiang-ui` 会一边 `FAIL: no guest frames arrived`
   一边 `PASS: a tap inside a window …`。修法是在 dump logcat 前轮询等
   `已连接 guest 画面` 与 `系统: ` 两个标记（`de671526`）。**看到 verdict 自相矛盾
   先怀疑竞态，别怀疑功能**。

---

## 7. 证据索引

| 文档 | 内容 |
|---|---|
| `STATUS.md` | 一页纸状态 |
| `ROM-PROBE.md` | 符号闭包、崩溃定位器、SELinux 五轮否证 |
| `WHY-NO-ROOT.md` | 为什么无特权环境起不了 AOSP |
| `TASKS.md` | 任务清单与判据 |
| `SIXIANG-APK.md` | APK 构建与界面说明 |
| `M2-how-to-build.md` | rootfs 构建方法 |
| `M4-apex-unpack-done.md` | APEX 38/38 展开 |

关键提交：`9a689a5c`（绿色界面内容）、`78d79a56`（sret 越界守卫）、
`9a14a5a3`（`si_make_string` 钳位）、`de671526`（冒烟竞态修复）、
`cbe66e17`（状态机，CI 绿）。

CI run：`sixiang-ui` `46210536240` / `46211387882` / `46211586391`（均 success）；
`sixiang-apk` `46210536215` / `46210919408`（success）。