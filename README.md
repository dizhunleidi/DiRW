# diRW

**Android 进程内存读写库（多后端架构）**

diRW 是一个 C++17 编写的 Android 进程内存读写库。通过统一的抽象接口提供了 **7 种后端实现**，切换后端无需改动业务代码。

---

## 更新日志

版本变更记录见 [CHANGELOG.md](CHANGELOG.md)。
3.0版本将原来单独的配套搜索功能合并，详细见 [README_memtool.md](README_memtool.md)。

---

## 特性

- **统一 API** — 所有后端继承自 `baseRW`，提供相同的 `readv` / `writev` 接口
- **7 种后端** — syscall、memcpy、QX11 驱动、RT 驱动、TGod 内核模块、TwT 驱动、polaris 驱动
- **连接状态** — 所有后端统一维护 `connected` 标志，对接失败不退出进程，用 `isConnected()` 查询
- **线程安全标志** — 全局 PID 与 TGod 读模式均为 `std::atomic`，多线程切换立即可见
- **PID 模式** — 全局模式（共享 PID）和私有模式（各自独立 PID）
- **读模式作用域** — `TGodRW` 的有缓存/无缓存读模式同样支持 Global/Private 双作用域
- **指针链** — 多级指针偏移追踪 `jumpPoint()`
- **丰富的数据读取** — Dword、Float、Bool、Ptr32、Ptr64、UTF-8 字符串
- **模块基址** — 解析目标进程共享库加载地址 `get_module_base()`
- **Header-Only** — 直接 `#include` 即可使用，无需单独编译
- **易扩展** — 实现三个虚函数即可接入自定义后端

---

## 环境要求

- Android NDK r17+（推荐 r20 或更高）
- 目标 API：**Android 8.0+ (API 26)**
- ABI：`arm64-v8a`
- Root 权限：跨进程读写其他应用时，`syscallRW` 与驱动后端（`Qx11RW`、`RtRW`、`TGodRW`、`TwTRW`、`PolarisRW`）都需要 root；仅 `copyRW`（同进程）完全免 root

---

## 后端对比

| 后端 | Root | 内核驱动 | 作用范围 | 速度 | 说明 |
|------|:----:|:--------:|:--------:|:----:|------|
| **syscallRW** | 跨进程需要 | 不需要 | 跨进程/同进程 | 快 | 使用 `process_vm_readv`/`writev` 系统调用。同 UID 进程免 root，跨 UID（读其他应用）需要 root |
| **copyRW** | 不需要 | 不需要 | 同进程 | 最快 | 直接 `memcpy`，不能访问其他进程 |
| **Qx11RW** | 需要 | QX11 驱动 | 跨进程/同进程 | 快 | 通过 `ioctl` 与 QX11 内核驱动通信 |
| **RtRW** | 需要 | Rt 驱动 | 跨进程/同进程 | 快 | 通过 `ioctl` 与 RT 内核驱动通信 |
| **TGodRW** | 需要 | TGod 模块 (KPM) | 跨进程/同进程 | 快/中等 | 通过 inet socket 的 `ioctl` 与内核模块通信；支持无缓存读取 |
| **TwTRW** | 需要 | TwT 驱动 | 跨进程/同进程 | 快 | fd 由驱动的 reboot 魔数分支下发（anon_inode），`ioctl` 通信；附带触摸/陀螺仪/硬件断点 |
| **PolarisRW** | 需要 | polaris 驱动 | 跨进程/同进程 | 快 | 无状态客户端，`ioctl(-1)` 通信；附带断点/陀螺仪/触摸/调试会话。**只提供读，无系统级写命令** |

**推荐：** `syscallRW` 是最通用的后端，但跨 UID 读其他应用在 Android 4.5+ 同样需要 root；
读不到时换内核驱动后端（TGodRW/Qx11RW/RtRW/TwTRW/PolarisRW）。

---

## 编译

### 方式一：ndk-build（默认）

```bash
# 在仓库根目录执行（仓库内已无 jni/ 嵌套，需显式指定构建脚本）
ndk-build NDK_PROJECT_PATH=. NDK_APPLICATION_MK=Application.mk APP_BUILD_SCRIPT=Android.mk
```

编译产物：`libs/arm64-v8a/diRW_test`

### 方式二：CMake（可选，与 ndk-build 等价）

```bash
# 在仓库根目录执行，$NDK 换成你的 NDK 路径
cmake -B build \
  -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-26 \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

编译产物：`build/diRW_test`

Android Studio 项目里引用（`build.gradle` 模块级）：

```groovy
android {
    externalNativeBuild {
        cmake {
            path "jni/CMakeLists.txt"
            version "3.22.1"
        }
    }
    defaultConfig {
        ndk { abiFilters "arm64-v8a" }
        externalNativeBuild {
            cmake { arguments "-DANDROID_PLATFORM=android-26" }
        }
    }
}
```

---

## 使用示例

### 1. 导入头文件

```cpp
#include "syscallRW.hpp"   // 系统调用方式（免root）
// #include "copyRW.hpp"    // 同进程 memcpy
// #include "Qx11RW.hpp"    // QX11 内核驱动
// #include "RtRW.hpp"      // Rt 内核驱动
// #include "TGodRW.hpp"    // TGod 内核模块（KPM）
// #include "TwTRW.hpp"     // TwT 内核驱动
// #include "PolarisRW.hpp" // polaris 驱动（内含协议定义、PolarisRW 与 PolarisDebug）

using namespace diRW;
```

### 2. 创建实例与连接检查

```cpp
// 私有模式 — 每个实例独立 PID
auto* rw = new syscallRW(baseRW::PidMode::Private, getPID("com.example.app"));

// 驱动后端对接失败时构造函数不会退出进程，用 isConnected() 检查
if (!rw->isConnected()) {
    // 换备用后端，或提示用户加载驱动
}
```

### 3. 读写内存

```cpp
// 读取
int val       = rw->getDword(0x12345678);          // 4 字节整数
float f       = rw->getFloat(0x12345678);           // 4 字节浮点数
bool b        = rw->getBool(0x12345678);            // 1 字节布尔
uintptr_t p64 = rw->getPtr64(0x12345678);           // 8 字节指针（64位）
uintptr_t p32 = rw->getPtr32(0x12345678);           // 4 字节指针（32位）
char* str     = rw->getUTF8(0x12345678);            // UTF-16 → UTF-8 字符串（最多14字符）

// 写入
rw->writeFloat(0x12345678, 3.14f);

// 原始读写（自定义结构体/数组）
int buf[4];
rw->readv(0x12345678, buf, sizeof(buf));
rw->writev(0x12345678, buf, sizeof(buf));
```

### 4. 指针链

```cpp
// 多级指针追踪：
//   [base + offset0] → ptr1 → [ptr1 + offset1] → ptr2 → ... + finalOffset
// 等价于: *(*(*(base + 0x1A4) + 0x2B8) + 0x3C0) + 0x10
uintptr_t result = rw->jumpPoint(baseAddr, 0x1A4, 0x2B8, 0x3C0) + 0x10;
```

### 5. 获取模块基址

```cpp
uintptr_t base = rw->get_module_base("libil2cpp.so");
if (base != 0) {
    // 目标地址 = base + 偏移
    int value = rw->getDword(base + 0x123456);
}
```

### 6. PID 模式说明

```cpp
// 私有模式：实例之间 PID 互不干扰
auto* a = new syscallRW(baseRW::PidMode::Private, getPID("app1"));
auto* b = new syscallRW(baseRW::PidMode::Private, getPID("app2"));

// 全局模式：所有实例共享一个 PID
baseRW::setGlobalPid(getPID("app1"));
// 所有全局模式实例现在都读写 "app1"
baseRW::setGlobalPid(getPID("app2"));
// 所有全局模式实例自动切换到 "app2"
```

### 7. TGodRW 读模式（有缓存/无缓存）

```cpp
// 读模式的作用域与 pid 共用同一个 mode
auto* rw = new TGodRW(baseRW::PidMode::Private, getPID("com.example.app"));

// Private 实例：只影响自身；Global 实例：对所有 Global 实例生效
rw->setMod(TGodRW::ReadMode::NO_CACHE);
rw->setMod(TGodRW::ReadMode::NORMAL);

// 显式操作全局标志
TGodRW::setGlobalMod(TGodRW::ReadMode::NO_CACHE);
TGodRW::ReadMode m = TGodRW::getGlobalMod();

// 多线程场景：每线程一个 Private 实例，互不干扰
auto* rw2 = new TGodRW(baseRW::PidMode::Private, pid);
rw2->setMod(TGodRW::ReadMode::NO_CACHE);   // 只影响 rw2
```

无缓存读取由内核模块走页表 + `vmap` 实现，绕过 CPU cache，适合读取易变数据，但比普通读取慢。

### 8. TwTRW 驱动附带功能

```cpp
// TwT 驱动的 fd 由 reboot 系统调用魔数分支自动下发，构造即完成对接
// 第 4/5 个参数可独立启用陀螺仪和触摸（-1 不启用，默认）：
//   gyro_mode: 0=tracepoint 1=uprobe    touch_mode: 0/1
// 第 3 个参数是读模式作用域（独立于 pid 的 mode，默认 Global）
auto* rw = new TwTRW(baseRW::PidMode::Private, getPID("com.example.app"), baseRW::PidMode::Global, 0, 1);
if (!rw->isConnected()) { /* 驱动未加载或无 root */ }

// 也可以构造后单独初始化（与构造参数互不影响，各自独立）
rw->gyro_init(0);
rw->touch_init(1);

// 读模式（作用域独立于 pid，复用 Global/Private 语义，由构造第三个参数决定）：
//   MOD1（默认）走 READ_MEM；MOD2 走 READ_MEM_V2 —— 驱动的两条读取通道
rw->setMod(TwTRW::ReadMode::MOD2);       // Global 实例改全局，Private 实例只改自己
rw->setMod(TwTRW::ReadMode::MOD1);

// 读写与其他后端一致（readv/writev/getDword/getFloat/...）
int v = 0;
rw->readv(addr, &v, sizeof(v));

// 驱动侧能力
pid_t pid = rw->get_pid_by_name("com.example.app");  // 按进程名取 PID
uintptr_t bss = rw->get_module_bss("libil2cpp.so");  // 模块 .bss 基址

// 触摸注入（模式 0/1，先 init）
rw->touch_init(0);
rw->touch_down(0, 500, 800);
rw->touch_up(0);

// 陀螺仪（0=tracepoint 1=uprobe，先 init）
rw->gyro_init(0);
rw->gyro_modify(1.5f, -0.5f);

// 硬件断点：命中时读寄存器快照
rw->bp_init_driver();
uint64_t handle = rw->bp_inst(pid, addr, TWT_BP_LEN_4, TWT_BP_RW);
auto hits = rw->bp_get_hits(handle);                 // std::vector<TwtHitItem>
for (auto& h : hits) {
    uint64_t x0 = TwTRW::get_xregs(h, 0);            // X0 寄存器
    float s0 = TwTRW::get_vregs_float(h, 0);         // V0 浮点寄存器
}
rw->bp_uninst(handle);
```

断点还支持命中瞬间自动修改寄存器（`bp_inst` 传 `TwtRegBatch`，或事后 `bp_set_reg`/`bp_set_pc`/`bp_set_vreg_float` 等），详见 `TwTRW.hpp`。

### 9. PolarisRW — polaris 驱动（只提供读）

polaris 驱动是无状态客户端，通过 `ioctl(-1)` 通信，不需要设备节点和 fd。需要 root + 驱动已加载。

```cpp
#include "PolarisRW.hpp"
using namespace diRW;

auto* rw = new PolarisRW(baseRW::PidMode::Private, getPID("com.example.app"));
if (!rw->isConnected()) { /* 驱动未加载或无 root */ }

// 读 / 取模块基址（与其他后端一致）
uintptr_t base = rw->get_module_base("libc.so");
int value = rw->getDword(base + 0x1234);

// 写：polaris 驱动没有系统级写命令，writev 恒返回 false
bool ok = rw->writeFloat(addr, 1.0f);   // 永远 false

// 按完整 cmdline 精确匹配取 PID（不是按包名）
pid_t pid = rw->get_pid_by_cmdline("com.example.app");

// 断点：Polaris 类型与其他后端一样位于 diRW 命名空间
rw->bp_install(PolarisBackend::Hardware, addr, PolarisBreakpointType::ReadWrite, 4);
rw->bp_remove_all(PolarisBackend::Hardware);

// 陀螺仪 / 触摸
rw->gyro_set(true, 1.0f, 0.0f, 0.0f);
PolarisTouchScreen screen;
rw->touch_display(screen);
rw->touch_bind(screen);
rw->touch_down(0, 500, 800);
rw->touch_up(0);
```

调试会话单独成类 `PolarisDebug`，与 `PolarisRW` 在同一个头文件里，会话 fd 由本类管理。其方法沿用驱动协议的 int 返回值语义（0 成功、负数 errno、`-EOVERFLOW` 表示事件丢失），不继承 `baseRW`：

```cpp
PolarisDebug dbg;
PolarisDebugCapabilities caps;
if (PolarisDebug::snapshot_capabilities(PolarisBackend::Hardware, caps) == 0) {
    dbg.open(pid);
    PolarisDebugEvent event;
    if (dbg.wait_event(event) == 0) {
        PolarisRegisters regs;
        dbg.get_registers(event, regs);
        dbg.continue_event(event);
    }
    dbg.close();
}
```

**从 3.01 升级到 3.02：** Polaris 类型、协议结构和常量统一放在 `diRW` 命名空间，并加上 `Polaris` 前缀。旧的 `polaris` / `polaris::protocol` 以及 `diRW::proto` 命名空间不再提供；使用旧名称的代码需要修改后重新编译。以下是常用公开类型的对应关系（未使用 `using namespace diRW;` 时，新名称需加 `diRW::` 前缀）：

| 3.01 类型 | 3.02 类型 |
|------|------|
| `polaris::Backend` | `diRW::PolarisBackend` |
| `polaris::BreakpointType` | `diRW::PolarisBreakpointType` |
| `polaris::Registers` | `diRW::PolarisRegisters` |
| `polaris::VectorRegisters` | `diRW::PolarisVectorRegisters` |
| `polaris::GeneralWrite` / `polaris::VectorWrite` | `diRW::PolarisGeneralWrite` / `diRW::PolarisVectorWrite` |
| `polaris::DebugEvent` / `polaris::DebugCapabilities` | `diRW::PolarisDebugEvent` / `diRW::PolarisDebugCapabilities` |
| `polaris::DebugSessionOptions` | `diRW::PolarisDebugSessionOptions` |
| `polaris::TouchScreen` / `polaris::TouchAttributes` / `polaris::TouchStatus` | `diRW::PolarisTouchScreen` / `diRW::PolarisTouchAttributes` / `diRW::PolarisTouchStatus` |

协议常量同样加前缀，例如 `polaris::protocol::OP_CMD_READ_MEM` 改为 `diRW::Polaris_OP_CMD_READ_MEM`，`polaris::DBG_GP_X(0)` 改为 `diRW::Polaris_DBG_GP_X(0)`；协议结构如 `polaris::protocol::COPY_MEMORY` 改为 `diRW::PolarisCopyMemory`。完整名称见 `PolarisRW.hpp`。命令值、协议字段布局和方法行为保持不变。

### 10. 工具函数（tool.h）

```cpp
int pid = getPID("com.example.app");                    // 包名 → PID
uintptr_t base = get_module_base(pid, "libc.so");       // PID + 模块名 → 基址
```

---

## 添加自定义后端

新后端参考 `diRW/TGodRW.hpp` 的组织方式，继承 `baseRW`，保留驱动实际协议，并向调用方提供统一的读写接口。下面的规则用于后续新增后端；具体通信方式、命令号和成功条件仍以所对接的驱动为准。

### 1. 文件、命名空间和命名

- 在 `diRW/` 下创建 `<驱动名>RW.hpp`，使用唯一的头文件保护宏，例如 `DIRW_MYDRIVERRW_H`。显式包含 `baseRW.hpp` 和本文件用到的系统头文件。
- 后端类、协议结构体、常量、枚举及辅助函数统一放在 `namespace diRW` 内，参考 `TGodRW.hpp`；不要为单个驱动再创建独立的全局或嵌套命名空间，也不要在头文件使用 `using namespace`。
- 给驱动专属名称加前缀，避免多个后端同时包含时冲突。例如 `TGodCopyMemory`、`TGodGetBASE`、`TGod_READ_MEM`，或者 `PolarisCopyMemory`、`PolarisBackend`、`Polaris_OP_CMD_READ_MEM`；不要直接使用 `CopyMemory`、`Backend`、`READ_MEM` 等通用名称。
- 类声明放在前面，类外实现放在同一个头文件中并标记 `inline`；类内定义的方法本身为 inline。头文件中的共享变量、常量和辅助函数也要满足 C++17 多翻译单元的定义规则，可按用途使用 `inline`、`inline constexpr` 或 `inline static`。
- 命名与格式尽量和 `TGodRW.hpp` 一致：后端类命名为 `<驱动名>RW`，采用四空格缩进、大括号另起一行，并在协议定义处注明对应的驱动协议来源。

### 2. 必须实现的接口

构造函数接收 `PidMode mode, int tpid = 0`，并透传给 `baseRW(mode, tpid)`。实现下面三个纯虚函数，签名需与基类一致：

| 方法 | 返回 | 要求 |
|------|------|------|
| `readv(uintptr_t addr, void *buffer, size_t size)` | `bool` | 按驱动协议从目标地址读取到调用方缓冲区 |
| `writev(uintptr_t addr, void *buffer, size_t size)` | `bool` | 按驱动协议将调用方缓冲区写入目标地址 |
| `get_module_base(const char *name)` | `uintptr_t` | 返回模块基址，失败或不支持时返回 `0` |

`readv` 和 `writev` 的成功条件必须依据驱动协议判断：有的驱动以 `0` 表示成功，有的返回实际传输字节数。对部分传输，应按驱动约定处理并在文档中说明；新后端建议只有请求完整完成时才返回 `true`。驱动没有写入能力时，`writev` 应明确返回 `false`，并在 README 中说明，参考 `PolarisRW`。

`baseRW` 提供的部分类型读取方法不向调用方返回 `readv` 的成功状态；需要区分读取失败和实际数值时，应直接检查 `readv` 的返回值。`get_module_base` 可使用驱动提供的查询接口；驱动不支持时，可自行解析 `/proc/<pid>/maps`，或明确返回 `0`。`TGodRW::get_module_base` 使用的是驱动接口。

### 3. PID、连接状态和资源

- **PID 作用域**：后端每次执行目标进程操作时通过 protected 方法 `getPid()` 获取 PID，不要另外缓存一份 PID。`Private` 使用实例自己的 PID；`Global` 使用所有全局模式后端共享的 PID，可通过 `baseRW::setGlobalPid()` 修改。构造 `Global` 实例时传入正数 `tpid` 会更新这个共享 PID。
- **连接状态**：`connected` 默认为 `false`；完成驱动要求的连接或握手后才设为 `true`。失败时保持 `false`，由调用方通过 `isConnected()` 判断，不要在构造失败时退出进程。具体方法是否还需检查状态，由驱动通信方式决定。
- **句柄所有权**：需要 fd 时先初始化为 `-1`，仅关闭本实例持有的有效 fd；`0` 也是有效 fd，检查应使用 `fd >= 0`。析构时释放资源，避免失败路径泄漏。持有独占 fd 的类应禁止复制，或正确实现资源转移，避免重复关闭；无状态驱动则不必强行创建 fd。
- **并发状态**：实例级状态与全局共享状态要明确区分；对跨线程共享的标志使用适当的同步。仅同步独立标志时可参考 `TGodRW` 的 `std::atomic` 和 `memory_order_relaxed`，涉及其他关联数据时需使用与实际同步关系相匹配的机制。

### 4. 驱动协议与 ABI

- 从驱动提供的协议头或参考客户端核对通信通道、握手、命令号、参数校验和错误码；不要套用其他驱动的成功判断。
- 请求结构体可以重命名以加驱动前缀，但字段顺序、类型、宽度、对齐、指针含义、保留字段和命令值必须与驱动端一致。已有协议中的 `pid_t`、`size_t`、`uintptr_t` 和指针宽度也要按目标 ABI 核对；不要为了改名擅自修改布局。
- 请求先做值初始化，再填写驱动要求的字段；按协议处理名称长度和保留字段。必要时依据**实际驱动协议**用 `static_assert(sizeof(...))` 和 `offsetof(...)` 校验结构大小、关键字段偏移。
- 如果驱动还有断点、触摸、陀螺仪等功能，在对应后端增加专属方法和带前缀的类型，记录参数、返回值及限制。若某能力有独立会话与资源生命周期，可以参考 `PolarisDebug` 单独成类。

### 5. 可编译的后端骨架

下面是文件结构示例，保存为 `diRW/MyDriverRW.hpp`。**它不是已对接的驱动**：结构体和断言仅用于展示格式，连接和三个接口仍需按真实协议实现；当前 `isConnected()` 始终为 `false`。

```cpp
#ifndef DIRW_MYDRIVERRW_H
#define DIRW_MYDRIVERRW_H

#include "baseRW.hpp"
#include <cstddef>
#include <cstdint>
#include <sys/types.h>
#include <unistd.h>

namespace diRW
{
    // 示例字段和布局：对接时必须替换为实际驱动协议。
    struct MyDriverCopyMemory
    {
        pid_t pid;
        uintptr_t addr;
        void *buffer;
        size_t size;
    };

    // 示例只针对 arm64；这些数值不是其他驱动的通用 ABI。
    static_assert(sizeof(void *) == 8, "MyDriver 示例需要 64 位用户态");
    static_assert(sizeof(MyDriverCopyMemory) == 32);
    static_assert(offsetof(MyDriverCopyMemory, buffer) == 16);

    class MyDriverRW : public baseRW
    {
    public:
        MyDriverRW(PidMode mode, int tpid = 0);
        ~MyDriverRW() override;
        MyDriverRW(const MyDriverRW &) = delete;
        MyDriverRW &operator=(const MyDriverRW &) = delete;

        bool readv(uintptr_t addr, void *buffer, size_t size) override;
        bool writev(uintptr_t addr, void *buffer, size_t size) override;
        uintptr_t get_module_base(const char *name) override;

    private:
        int fd = -1; // 仅为需要持有 fd 的驱动示例
    };

    // --- inline implementations ---

    inline MyDriverRW::MyDriverRW(PidMode mode, int tpid) : baseRW(mode, tpid)
    {
        // TODO: 按驱动协议获取 fd 并完成握手。
        // 只有真正连接成功后才设置 connected = true。
    }

    inline MyDriverRW::~MyDriverRW()
    {
        if (fd >= 0)
            ::close(fd);
    }

    inline bool MyDriverRW::readv(uintptr_t addr, void *buffer, size_t size)
    {
        if (!connected)
            return false;
        MyDriverCopyMemory request{getPid(), addr, buffer, size};
        (void)request; // TODO: 发送驱动读取请求，按协议判断结果。
        return false;
    }

    inline bool MyDriverRW::writev(uintptr_t addr, void *buffer, size_t size)
    {
        if (!connected)
            return false;
        MyDriverCopyMemory request{getPid(), addr, buffer, size};
        (void)request; // TODO: 发送驱动写入请求，按协议判断结果。
        return false;
    }

    inline uintptr_t MyDriverRW::get_module_base(const char *name)
    {
        if (!connected || name == nullptr)
            return 0;
        // TODO: 使用 getPid() 和 name 查询模块基址；失败返回 0。
        return 0;
    }
} // namespace diRW

#endif
```

连接和协议实现完成后，使用方式与其他后端一致：

```cpp
#include "MyDriverRW.hpp"

int main()
{
    int pid = 1234; // 替换为目标进程 PID
    diRW::MyDriverRW rw(diRW::baseRW::PidMode::Private, pid);
    if (!rw.isConnected())
        return 1;

    int value = 0;
    if (!rw.readv(0x12345678, &value, sizeof(value)))
        return 1;
    return 0;
}
```

### 6. 对接完成后的检查

1. 将新头文件与现有后端同时包含，确认名称无冲突；从多个源文件包含新头文件并链接，确认没有重复定义。
2. 按本 README 的 Android NDK 编译方式构建，核对目标 ABI、协议常量、结构体大小及关键字段偏移。
3. 在可控测试进程和专用测试缓冲区验证连接成功与失败、PID 的 `Global` / `Private` 模式、读取、写入、模块基址和资源释放；同时检查不支持的操作及驱动返回错误的情况。
4. 在 `example.cpp` 添加用法，并同步更新 README 的后端对比、权限要求、API、限制和项目结构，以及 `CHANGELOG.md`。纯头文件后端无需加入构建脚本的源文件列表；如果新增 `.cpp` 等源文件，还需同步更新实际使用的构建配置。

---

## API 参考

### baseRW（抽象基类）

| 方法 | 返回 | 说明 |
|------|------|------|
| `isConnected()` | `bool` | 后端就绪状态（构造时确定，失败不退出进程） |
| `readv(addr, buf, size)` | `bool` | 原始内存读取（纯虚函数） |
| `writev(addr, buf, size)` | `bool` | 原始内存写入（纯虚函数） |
| `get_module_base(name)` | `uintptr_t` | 获取模块加载基址（纯虚函数） |
| `getDword(addr)` | `int` | 读取 4 字节整数 |
| `getFloat(addr)` | `float` | 读取 4 字节浮点数 |
| `getBool(addr)` | `bool` | 读取 1 字节布尔值 |
| `getPtr64(addr)` | `uintptr_t` | 读取 8 字节指针 |
| `getPtr32(addr)` | `uintptr_t` | 读取 4 字节指针 |
| `getUTF8(addr)` | `char*` | 读取 UTF-16 字符串（转 UTF-8，最多 14 字符） |
| `writeFloat(addr, val)` | `bool` | 写入 4 字节浮点数 |
| `jumpPoint(base, offsets...)` | `uintptr_t` | 多级指针链追踪 |
| `getProcessPid()` | `int` | 获取当前实例的目标 PID |
| `getGlobalPid()` | `int`（静态） | 获取全局 PID |
| `setGlobalPid(pid)` | `void`（静态） | 设置全局 PID |

### 基类提供的 protected 成员（供子类使用）

| 成员/方法 | 类型 | 说明 |
|------|------|------|
| `connected` | `bool` | 就绪状态标志，构造成功时置 `true` |
| `getPid()` | `int` | 获取当前 PID（自动处理全局/私有模式） |

### TGodRW 专属

| 方法 | 返回 | 说明 |
|------|------|------|
| `setMod(mode)` | `void` | 切换读模式（Global 实例改全局，Private 实例改自身） |
| `getMod()` | `ReadMode` | 本实例当前生效的读模式 |
| `setGlobalMod(mode)` | `void`（静态） | 设置全局读模式 |
| `getGlobalMod()` | `ReadMode`（静态） | 获取全局读模式 |

### PolarisRW / PolarisDebug 专属（均在 `PolarisRW.hpp`）

`PolarisRW` 的 `readv` / `get_module_base` / 类型读取方法与其它后端一致；**`writev` 恒返回 false**（驱动无系统级写命令）。构造时用 `check_load()` 决定 `connected`，方法内不检查连接状态，直接走 `ioctl(-1)` 并按 0/非 0 转成 bool。`PolarisBackend` / `PolarisBreakpointType` / `PolarisTouchScreen` 等类型均定义在 `diRW` 命名空间。

| 方法 | 返回 | 说明 |
|------|------|------|
| `probe()` | `int` | 探测驱动是否加载 |
| `check_load()` | `bool` | `probe() == 0` |
| `get_pid_by_cmdline(name)` | `pid_t` | 按完整 cmdline 精确匹配取 PID |
| `bp_install(backend, addr, type, len)` | `bool` | 装断点，使用 `PolarisBackend` / `PolarisBreakpointType` |
| `bp_update` / `bp_remove` / `bp_remove_all` | `bool` | 断点开关与卸载 |
| `bp_get_regs` / `bp_get_vregs` | `bool` | 读命中快照的通用/浮点寄存器 |
| `bp_set_regs` / `bp_set_vregs` | `bool` | 命中时排队写寄存器 |
| `gyro_set(enable, x, y, z, mask)` | `bool` | 陀螺仪控制 |
| `touch_display(screen)` | `bool` | 读屏幕尺寸（解析 `dumpsys input`） |
| `touch_bind` / `touch_down` / `touch_move` / `touch_up` | `bool` | 触摸绑定与注入（含带属性重载） |
| `touch_status` / `touch_release_all` / `touch_unbind` | `bool` | 触摸状态与释放 |

`PolarisDebug`（不继承 `baseRW`，会话 fd 由本类管理，返回值沿用驱动的 int 语义）：

| 方法 | 说明 |
|------|------|
| `snapshot_capabilities(backend, out)` | 静态，取快照能力 |
| `open` / `close` / `native_handle` / `capabilities` | 会话生命周期 |
| `install` / `remove` | 会话内断点 |
| `wait_event` / `continue_event` / `single_step` | 事件等待与推进 |
| `get_registers` / `set_registers` / `read_memory` / `write_memory` | 暂停态下的寄存器与内存访问 |

### TwTRW 专属

| 方法 | 返回 | 说明 |
|------|------|------|
| `setMod(mode)` | `void` | 切换读模式（Global 实例改全局，Private 实例改自身） |
| `getMod()` | `ReadMode` | 本实例当前生效的读模式 |
| `setGlobalMod(mode)` | `void`（静态） | 设置全局读模式 |
| `getGlobalMod()` | `ReadMode`（静态） | 获取全局读模式 |
| `get_pid_by_name(name)` | `pid_t` | 驱动侧按进程名取 PID |
| `get_module_bss(name)` | `uintptr_t` | 驱动侧取模块 .bss 基址 |
| `touch_init/down/up` | `bool` | 触摸注入 |
| `gyro_init/modify/disable` | `bool` | 陀螺仪控制 |
| `bp_inst/bp_uninst/...` | 见头文件 | 硬件断点/观察点全生命周期管理 |

构造函数第 4/5 个参数 `gyro_mode`、`touch_mode` 可在构造时独立初始化陀螺仪与
触摸（`-1` 不启用），也可构造后各自单独调用 `gyro_init()`/`touch_init()`。

**TwTRW 读模式**：`MOD1`（默认）走 `READ_MEM`、`MOD2` 走 `READ_MEM_V2`，是驱动的两条读取通道；
读模式作用域独立于 pid，复用 Global/Private 语义（构造第三个参数），支持全局切换（`setGlobalMod`）
或按实例独立，多线程互不干扰。（`TGodRW` 已改为读模式与 pid 共用同一个 `mode`，无第三个参数。）

---

## 项目结构

```
DiRW/                        # 仓库根（原 jni/ 目录）
├── Android.mk               # NDK 构建配置（ndk-build）
├── CMakeLists.txt           # CMake 构建配置（可选，与 Android.mk 等价）
├── Application.mk           # ABI/平台设置
├── example.cpp              # 完整示例程序
├── tool.h                   # PID / 模块基址工具函数
├── README.md
└── diRW/
    ├── baseRW.hpp           # 抽象基类（PID 模式、连接状态、类型读写、指针链）
    ├── syscallRW.hpp        # 后端：process_vm 系统调用
    ├── copyRW.hpp           # 后端：memcpy 同进程读写
    ├── Qx11RW.hpp           # 后端：QX11 内核驱动
    ├── RtRW.hpp             # 后端：Rt 内核驱动
    ├── TGodRW.hpp           # 后端：TGod 内核模块（DiDevice.kpm）
    ├── TwTRW.hpp            # 后端：TwT 内核驱动（anon_inode ioctl）
    └── PolarisRW.hpp        # 后端：polaris 驱动（协议定义 + PolarisRW + PolarisDebug）
```

---

## License

[MIT](LICENSE)
