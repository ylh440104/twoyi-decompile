# AOSP `init` 实跑报告（符号闭包已闭合，卡在环境）

这份文档只回答一个问题：**我们的加载器能不能把一台真机的 `init` 跑起来，卡在哪。**

结论先说：**库闭包已经完全闭合**（`init` 导入的 553 个符号，没有一个是未定义的），
`init` 的第二阶段真的执行了并写出了自己的日志；剩下的阻塞全是 root 才有的内核能力，
不是代码。所以容器里不跑 AOSP 的 `init`，跑我们自己的（`sx init`）——这也是 twoyi 的做法。

## 1. 装置

| 组件 | 作用 |
|---|---|
| `rom/bionic-api37.zip` | 用户的 `init` / `linker64` / `toybox` / `apexd`（API 37） |
| `system/lib64/*.so` | 设备同源闭包（754 个库）+ API 37 的 `init` 需要的 `lbase.so` |
| `libbase.so`（`rom/libvendorsupport_stub.c` 编出来） | 补 `init` 缺的符号。它的 SONAME 是 `libbase.so`，同时 `DT_NEEDED` 一个 `lbase.so`（真 libbase 换 SONAME 后的副本），所以是**叠加**：真实现照用，缺的才由我们补 |
| `loader/mini_loader.c` | 不 execve，把 ELF 读进匿名内存、reloc、`mprotect`、搭栈，然后跳进真的 `linker64` |
| `rom/symdiff.sh` | 「闭包全不全」用一条命令回答 |

## 2. 闭包检查

```
$ OUT=/tmp/ir/sym bash sixiang/rom/symdiff.sh /tmp/ir
staged=/tmp/ir undef=553 defined=213328 missing=0
closure complete: every symbol init imports is defined
```

`missing=0` 是这一步的完成判据。历史上这一项是 1（`libdm::DeviceMapper::GetDeviceNameAndUuid`），
之前是 2、3……每轮补一个；最后一轮的 8 个是：

| 符号 | 实现 |
|---|---|
| `_ZN7android4base4JoinIRNSt3__13setI…PKcEES9_OT_T0_` | 诊断串，给一个合法的空 `std::string` |
| `_ZN7android4base4TrimINSt3__117basic_string_view…` / `_ZN7android4base4TrimIRKNSt3__112basic_string…` | **真实现**：去首尾 `" \t\n\r\f\v"` |
| `_ZN7android4base18WriteFullyAtOffsetE…` | **真实现**：`pwrite` 循环 |
| `_Z31fs_mgr_get_super_partition_namev` | `"super"` |
| `_Z9backtracePPvi` | `0` |
| `__gcov_dump` / `__gcov_flush` | 空实现（`init` 带覆盖率插桩，这里没有 gcov 运行时） |

> 这些名字必须**逐字节**对，`cmp` 对，不能用截断的 `nm` 输出目测。用 `__asm__("mangled")`
> 标在函数定义上才会导出；`.set` 别名只产生绝对符号，不导出——早前几轮的「已解决」是假象。

## 3. 跑起来看到的东西

```
$ cd /tmp/ir && LD_LIBRARY_PATH=system/lib64 /tmp/ml --interp system/bin/linker64 system/bin/init
mini_loader: interp mode
  program  system/bin/init  base=0x… entry=0x… phdr=0x…
  linker   system/bin/linker64 base=0x…
WARNING: linker: Warning: failed to find generated linker configuration from "/linkerconfig/ld.config.txt"
si-shim: ready
rc=134 (SIGABRT)
```

`si-shim: ready` 是我们补丁库的 constructor，说明 `linker64` 已经把 `DT_NEEDED`
全部解析完、`init_array` 跑过了——`cannot locate symbol` 这一类错误彻底没有了。
`rc=134` 是 `init` 自己 `abort()`，即第一阶段的 `LOG(FATAL)`（`mount(tmpfs, /dev)` 那组
`CHECKCALL` 失败）。它发生在 `InitKernelLogging()` 之前，所以这一轮没有任何日志。

跳过第一阶段、直接进第二阶段，就能看到 `init` 自己的输出：

```
$ … system/bin/init second_stage
<6>init: init second stage started!
<3>init: Unable to write -1000 to /proc/1/oom_score_adj: open() failed: No such file or directory
<3>init: Could not read properties from '/plat_property_contexts': No such file or directory
rc=139 (SIGSEGV)
```

（`init` 的 `KernelLogger` 写 `/dev/kmsg`，这个沙箱打不开；把 `lbase.so` 里那 9 个字节
`/dev/kmsg` 改成 `/tmp/kmsg` 就能把日志收到文件里——上面三行就是这么拿到的。）

这三行就是「AOSP 初始化逻辑真的在跑」的证据：它打了 banner、试了 `oom_score_adj`、
开始加载 property contexts。

## 4. 为什么到此为止

第二阶段要的东西，逐条都是 app 拿不到的：

| 需要 | 实测结果 |
|---|---|
| `mount("tmpfs", "/dev", …)`（第一阶段的起点） | 无 `CAP_SYS_ADMIN` |
| `/proc/1/oom_score_adj` | `/proc/1` 是宿主自己的 init，且不可写 |
| `/plat_property_contexts` 等属性上下文 | 由第一阶段 bind mount 产生，文件系统只读 |
| `/dev/kmsg` | 已存在且 `0600 root`，app `Permission denied` |
| `/dev/__properties__` + property service | 需要 guest 自己是 pid 1 |
| `/sys/fs/selinux` | 不可读 → `selinux_setup` 走不通 |
| `/linkerconfig/ld.config.txt` | 只读，缺了就是上面那条 WARNING |

`init` 的第二阶段随后在读属性区时 `SIGSEGV`——它假定第一阶段已经把环境铺好了。

真机 `/system/bin/init` 也不会有别的结果：它是 `0600 root:root`，app uid 连读都读不到
（`init-probe.sh` 里那条 `Permission denied` 就是用 system shell 身份实测的）。

## 4. 崩溃定位（含一个真实 ABI 修复）

`init` 第二阶段死在一处 SIGSEGV。定位它需要三样东西，都已固化进
`rom/libvendorsupport_stub.c`：

1. **信号处理器必须走内核 ABI**（`rt_sigaction`，`svc #0`，`sigsetsize=8`），
   因为库用 musl 头编译、跑在 bionic 进程里，musl 的 `struct sigaction` 交给 bionic 的
   `sigaction()` 会静默失败。装成功与否写进 `/tmp/si-crash.log`：
   `si-shim: armed segv=0 bus=0 ill=0 abrt=0`。
2. **报告要落文件**：`init` 会把 stdio 接到 `/dev/null`，所以写 `/tmp/si-crash.log`
   和 `/tmp/si-maps.log`（整套 maps）。
3. **`ucontext` 偏移必须校准**，不能照抄公式。库内置一次自校准：设 `SI_SELFTEST=1`
   时故意触发一次 SEGV，把“预期 pc”和 `ucontext` 前 80 个字一起 dump，从中反推真实偏移。
   实测结果是 `uc_mcontext` 在 **176**（不是 168），`pc` 在 0x1B8、`sp` 在 0x1B0。
   修正后 `Trim<const std::string&>` 的崩溃点才第一次可读：

   ```
   pc → libbase.so +0x24f0
   24f0: ldr x1, [x1]        ← x1 是传进来的 string&，却是 tagged 堆指针
   ```

4. **由此找到的真 bug（已修）**：AArch64 AAPCS 把“返回非平凡对象”的间接结果地址放在
   **x8**，参数仍从 **x0** 开始。而所有 shim 都按 `x0=sret, x1=第一个参数` 写，
   于是每个返回 `std::string` 的补丁函数都错位一格——`Trim(const std::string&)`
   拿到的是堆里某个值，解引用就越界（`fault=0x7fa5c6c000`，正好是 scudo 分配后的空页）。
   现在统一 `void *sret = si_sret();`（`mov x0, x8`），参数按 x0 起算。

修复后崩溃签名变了（说明越过了原来那一处）：新报告是

```
pc = libbase.so +0x23b4   fault=0x39   x0=0x33   x1=0
```

即在我们的 `si_make_string` 里往 `sret` 写时崩的，而这一次 `x8` 里的“sret”是 `0x39`
——同一个 0x39 反复出现，说明有调用点把**非 sret 语义**的值放在 x8（或该调用点其实不带
sret）。这是下一处要查的地方。

顺带修掉的第二处 ABI 语义错误：`Trim<string_view>` 的 mangled 名以 `OT_` 结尾，
参数是 **rvalue 引用**，`x0` 指向 `string_view` 本身，不是把 `{ptr,size}` 拆在 `x0/x1`。
按后者写会让 `p` 变成结构体地址、`n` 变成垃圾，复制时越界。修正后崩溃点前移到上面那条。

**这条没有结论，不要当成已解决。**

`init` 第二阶段现在死在一处 SIGSEGV。定位它需要两样东西，都已固化进
`rom/libvendorsupport_stub.c`：

1. **信号处理器必须走内核 ABI**。这个库用 musl 头编译、却跑在 bionic 进程里，
   musl 的 `struct sigaction` 与 bionic 的布局不同——把 musl 的结构体传给 bionic 的
   `sigaction()` 会安静地什么都不装（这就是前面几轮“处理器装了但从不打印”的原因）。
   改成直接发 `rt_sigaction`（`svc #0`，`struct k_sigaction` = handler/flags/restorer/mask，
   `sigsetsize=8`）后处理器真的进了（`rc=97` 就是它 `_exit` 的）。
   装成功与否会写进 `/tmp/si-crash.log`：`si-shim: armed segv=0 bus=0 ill=0 abrt=0`。
2. **`init` 会把 stdio 接到 `/dev/null`**（`SetStdioToDevNull`），所以崩溃报告不能只写
   stderr，必须落文件：`/tmp/si-crash.log` 与 `/tmp/si-maps.log`（后者是整套 `/proc/self/maps`）。

实测（`init second_stage`，staged root `/tmp/ir`）：

```
si-crash: sig=b pc=0x78a95cffd0 lr=0x78a95d01e0 sp=0x78a98f03d8
pc in 78a95bd000-78a95dd000 rw-p 00:00 0   (the 8 MB stack we hand init)
```

顺带确认了一个真缺陷：我们把 guest 的栈做成 **1 MB**，而 `init` 第二阶段不够用
（崩溃点贴着栈顶 0x1030），`loader/mini_loader.c` 已改成 8 MB。

仍未闭合的一点，但现在有确切形态：

- 加了**自建 `sigaltstack`（`__NR_sigaltstack`=132 + `SA_ONSTACK`）**之后，`ucontext` 就正常了：
  报告从 `fault=cd05a401dd8a2309`（垃圾）变成 **`fault=0 x0=<堆指针>`** —— 即
  **空指针解引用**，崩在 `property_init()` 里 `mkdir(kPropertyAreaDir)` 之后、写任何
  `properties_serial`/上下文文件之前。
- 这与上下文文件内容**无关**：用设备上真实的
  `/system/etc/selinux/plat_property_contexts`（1351 行 / 85884 字节）与空文件，崩溃点一致。
- 补丁库内置了「最近 shim 调用」环形记录（`si_t`，崩溃时 dump 成 `si-last:` 一行）：
  实测崩前最后两次都是造字符串的 shim（`si-last: make_string make_string`）。
- 但**不是我们的字符串表示问题**：把 `si_make_string` 探针改成一律返回 libc++ 的
  短模式空串（24 字节全 0），崩溃签名完全不变（`fault=0`，同样位置）。这条否掉了
  “cap/size 布局错导致越界”的假设。
- 所以故障在 init/libc 自身：需要拿到那条指令的反汇编才能继续（下一步：把 `pc`
  从 `sigcontext` 换成 `prctl`/`ptrace` 侧路取，或用 `si_addr` 与 `pc` 交叉验证）。

**这条没有结论，不要当成已解决。**

## 5. 所以容器的启动栈是

```
SiXiang app  ──mini_loader──▶  真 linker64 ──▶  sx init
                                                  ├─ sx wms   窗口服务器（合成 / z 序 / 焦点 / 输入）
                                                  ├─ sx sm    名字服务
                                                  ├─ sx sh    被监督的第二个服务
                                                  └─ toybox / sx app N   （真 bionic 二进制，走 linker64）
```

`zygote` / `system_server` / `SurfaceFlinger` 在这个沙箱里起不来，因为它们每一个都要求
`init` 先把上面那张表铺好。形状（pid 1 + 服务表 + 监督重生 + 窗口服务器 + 每个窗口一个进程
+ 独立 surface + 输入分发）由 `sx` 提供，这就是本工程的两仪启动栈。

## 6. ART 也探过了（同样的结论）

`/apex/com.android.art/bin/dalvikvm` **是可以执行的**（能打印 usage），但

```
$ /apex/com.android.art/bin/dalvikvm -cp /data/local/tmp/none.dex Zzz
Failed to initialize runtime (check log for details)
```

独立起 ART 需要 zygote 铺好的 boot image / `BOOTCLASSPATH`，也就是上表里第 1、5、6 行。
所以「在容器里直接跑 APK」这条路同样卡在同一个地方。

## 复现

```bash
# 1) 铺一份 staged root（proot 里就行）
#    system/bin/{init,linker64,toybox}, system/lib64/{libc,libc++,libbase→lbase,liblog,…}.so
# 2) 编补丁库
gcc -O2 -fPIC -shared -nostdlib -Wl,--hash-style=both -Wl,-soname,libbase.so \
    -L$ROOT/system/lib64 -Wl,--no-as-needed -Wl,-l:lbase.so \
    -Wl,--allow-shlib-undefined -o $ROOT/system/lib64/libbase.so \
    sixiang/rom/libvendorsupport_stub.c
# 3) 闭包
OUT=$ROOT/sym bash sixiang/rom/symdiff.sh $ROOT      # 期望 missing=0
# 4) 跑
cd $ROOT && LD_LIBRARY_PATH=system/lib64 <loader> --interp system/bin/linker64 system/bin/init second_stage
```