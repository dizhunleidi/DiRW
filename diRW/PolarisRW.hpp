#ifndef DIRW_POLARISRW_H
#define DIRW_POLARISRW_H

#include "baseRW.hpp"

// ---- polaris 驱动协议定义（原 Kernel.h 的常量/结构体/类型，原样保留） ----
#include <cstddef>
#include <cstdint>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace polaris
{
    namespace protocol
    {
        // Generated from driver/comm.h; edit that header to change the wire protocol.
        /* Protocol source of truth; regenerate Go constants and docs with sync-clients.py. */
        inline constexpr auto COMM_MAGIC = 0x7B24D9E5A16C830FULL;
        inline constexpr auto OP_CMD_CHECK_LOAD = 0x5040;
        inline constexpr auto OP_CMD_READ_MEM = 0x5041;
        inline constexpr auto OP_CMD_GET_PID = 0x5042;
        inline constexpr auto OP_CMD_GET_BASE = 0x5043;

        /* The wire ABI is shared with the userspace client. */
        inline constexpr auto OP_CMD_DBG_INSTALL = 0x5044;
        inline constexpr auto OP_CMD_DBG_UPDATE = 0x5045;
        inline constexpr auto OP_CMD_DBG_GET_HIT = 0x5046;
        inline constexpr auto OP_CMD_DBG_REMOVE = 0x5047;
        inline constexpr auto OP_CMD_DBG_REMOVE_ALL = 0x5048;
        /* 命中时写入用户上下文的排队配置；结构布局保持不变。 */
        inline constexpr auto OP_CMD_DBG_SET_GP = 0x5049;
        inline constexpr auto OP_CMD_DBG_SET_VREGS = 0x504A;
        inline constexpr auto OP_CMD_GYRO = 0x504B;

        /* Page-permission breakpoints use the DBG_* request layouts independently. */
        inline constexpr auto OP_CMD_PTE_INSTALL = 0x504C;
        inline constexpr auto OP_CMD_PTE_UPDATE = 0x504D;
        inline constexpr auto OP_CMD_PTE_GET_HIT = 0x504E;
        inline constexpr auto OP_CMD_PTE_REMOVE = 0x504F;
        inline constexpr auto OP_CMD_PTE_REMOVE_ALL = 0x5050;
        inline constexpr auto OP_CMD_PTE_SET_GP = 0x5051;
        inline constexpr auto OP_CMD_PTE_SET_VREGS = 0x5052;
        inline constexpr auto OP_CMD_TOUCH_BIND = 0x5053;
        inline constexpr auto OP_CMD_TOUCH_EVENT = 0x5054;
        inline constexpr auto OP_CMD_TOUCH_STATUS = 0x5055;
        inline constexpr auto OP_CMD_TOUCH_RELEASE = 0x5056;
        inline constexpr auto OP_CMD_TOUCH_UNBIND = 0x5057;
        inline constexpr auto OP_CMD_TOUCH_ALLOC = 0x5058;
        inline constexpr auto OP_CMD_TOUCH_EVENT_EX = 0x5059;
        inline constexpr auto OP_CMD_SESSION_OPEN = 0x505A;
        inline constexpr auto OP_CMD_TOUCH_BIND_SCREEN = 0x505B;

        inline constexpr auto DEBUG_BACKEND_HARDWARE = 0u;
        inline constexpr auto DEBUG_BACKEND_PTE = 1u;
        inline constexpr auto DEBUG_CAP_EVENTS = (1ULL << 0);
        inline constexpr auto DEBUG_CAP_PAUSE = (1ULL << 1);
        inline constexpr auto DEBUG_CAP_CONTINUE = (1ULL << 2);
        inline constexpr auto DEBUG_CAP_STEP = (1ULL << 3);
        inline constexpr auto DEBUG_CAP_LIVE_REGS = (1ULL << 4);
        inline constexpr auto DEBUG_CAP_LIVE_MEMORY = (1ULL << 5);
        inline constexpr auto DEBUG_CAP_SNAPSHOT = (1ULL << 6);
        inline constexpr auto DEBUG_CAP_QUEUED_WRITE = (1ULL << 7);
        inline constexpr auto DEBUG_CAP_OVERWRITE = (1ULL << 8);
        inline constexpr auto DEBUG_CAP_OVERFLOW = (1ULL << 9);
        inline constexpr auto DEBUG_CAP_CLEANUP = (1ULL << 10);
        inline constexpr auto DEBUG_REASON_BREAKPOINT = 1u;
        inline constexpr auto DEBUG_REASON_STEP = 2u;
        inline constexpr auto DEBUG_REASON_OVERFLOW = 3u;

        /* Session fd ioctl operations. ioctl(-1) only creates the session fd. */
        inline constexpr auto DEBUG_IO_CAPS = 0x5100u;
        inline constexpr auto DEBUG_IO_INSTALL = 0x5101u;
        inline constexpr auto DEBUG_IO_REMOVE = 0x5102u;
        inline constexpr auto DEBUG_IO_WAIT = 0x5103u;
        inline constexpr auto DEBUG_IO_GET_REGS = 0x5104u;
        inline constexpr auto DEBUG_IO_SET_REGS = 0x5105u;
        inline constexpr auto DEBUG_IO_READ = 0x5106u;
        inline constexpr auto DEBUG_IO_WRITE = 0x5107u;
        inline constexpr auto DEBUG_IO_CONTINUE = 0x5108u;
        inline constexpr auto DEBUG_IO_STEP = 0x5109u;
        inline constexpr auto DEBUG_IO_CLOSE = 0x510Au;

        typedef struct
        {
            pid_t pid;
            uint32_t lease_ms;
            uint32_t capacity;
            uint32_t reserved;
        } DEBUG_SESSION_OPEN;
        typedef struct
        {
            uint64_t session_id, flags;
            uint32_t capacity, max_transfer;
        } DEBUG_CAPS;
        typedef struct
        {
            uint64_t session_id, breakpoint_id, sequence;
            pid_t tid;
            uint32_t reason;
            uint32_t paused, reserved;
            uint64_t address, lost_events;
        } DEBUG_EVENT;
        typedef struct
        {
            uint64_t address, breakpoint_id;
            uint32_t backend, type, length, reserved;
        } DEBUG_BREAKPOINT;
        typedef struct
        {
            DEBUG_EVENT event;
            uint32_t timeout_ms, reserved;
        } DEBUG_WAIT;
        typedef struct
        {
            DEBUG_EVENT event;
            uint64_t regs[31], sp, pc, pstate;
        } DEBUG_REGISTERS;
        typedef struct
        {
            DEBUG_EVENT event;
            uint64_t address;
            uint32_t size, reserved;
            uint8_t data[256];
        } DEBUG_MEMORY;

        inline constexpr auto TOUCH_ACTION_DOWN = 0u;
        inline constexpr auto TOUCH_ACTION_MOVE = 1u;
        inline constexpr auto TOUCH_ACTION_UP = 2u;
        inline constexpr auto TOUCH_MAX_SLOTS = 10u;
        inline constexpr auto TOUCH_ATTR_PRESSURE = 1u;
        inline constexpr auto TOUCH_ATTR_TOUCH_MAJOR = 2u;
        inline constexpr auto TOUCH_ATTR_WIDTH_MAJOR = 4u;

        typedef struct
        {
            char name[64]; /* Empty selects the first compatible direct touchscreen. */
        } TOUCH_BIND;

        /* Current logical display pixels; rotation is Android orientation 0/1/2/3.
         * Hardware ABS ranges stay private. Rebinding with contacts active is rejected.
         */
        typedef struct
        {
            char name[64];
            uint32_t width, height, rotation, reserved;
        } TOUCH_BIND_SCREEN;

        typedef struct
        {
            uint32_t action;
            int32_t slot;
            /* Logical pixels: [0,width-1] / [0,height-1]. UP ignores coordinates. */
            int32_t x;
            int32_t y;
        } TOUCH_EVENT;

        typedef struct
        {
            TOUCH_EVENT event;
            uint32_t attributes;
            int32_t pressure;
            int32_t touch_major;
            int32_t width_major;
        } TOUCH_EVENT_EX;

        typedef struct
        {
            uint32_t bound;
            uint32_t slots;
            uint32_t active_mask;
            uint32_t reserved;
            int32_t x_min, x_max, y_min, y_max; /* Public pixel bounds, inclusive. */
            char name[64];
        } TOUCH_STATUS;

        /* Binary32 raw bit patterns; type_mask 0 selects types 4 and 16.
         * Reserved bytes must be zero. Offsets are added to all three axes.
         */
        typedef struct
        {
            uint8_t enable;
            uint8_t reserved[3];
            uint32_t type_mask;
            uint32_t x, y, z;
        } GYRO_CONTROL;

        /* 命中快照类型：dbg.c 和用户态客户端共享。 */
        inline constexpr auto DBG_HIT_REGS = 0;
        inline constexpr auto DBG_HIT_VREGS = 1;

        /* 排队写入标志，DBG_SET_GP 和 DBG_SET_VREGS 共用。 */
        inline constexpr auto DBG_SET_F_ONCE = 0x1u;  /* 命中应用一次后清除排队值 */
        inline constexpr auto DBG_SET_F_CLEAR = 0x2u; /* 清除排队值，忽略 mask/寄存器载荷；reserved 仍须为零 */

        /* 通用寄存器掩码：位 n(0..30) 为 Xn，位 31/32/33 为 SP/PC/PSTATE。
         * PSTATE 只应用 NZCV[31:28]，其余位保持命中时的值。
         */
        inline constexpr uint64_t DBG_GP_X(unsigned int n) { return (1ULL << (n)); }
        inline constexpr auto DBG_GP_SP = (1ULL << 31);
        inline constexpr auto DBG_GP_PC = (1ULL << 32);
        inline constexpr auto DBG_GP_PSTATE = (1ULL << 33);
        inline constexpr auto DBG_GP_MASK_ALL = ((1ULL << 34) - 1);

        /* 浮点寄存器掩码：位 n(0..31) 为 Qn，位 32/33 为 FPCR/FPSR。 */
        inline constexpr uint64_t DBG_VREG_Q(unsigned int n) { return (1ULL << (n)); }
        inline constexpr auto DBG_VREG_FPCR = (1ULL << 32);
        inline constexpr auto DBG_VREG_FPSR = (1ULL << 33);
        inline constexpr auto DBG_VREG_MASK_ALL = ((1ULL << 34) - 1);

        /* Q0-Q31 的 128 位值按小端低/高 64 位传送；fpcr/fpsr 之后的
         * 保留字节必须为零，与 struct user_q_regs 的尾部填充对应。
         */
        typedef struct
        {
            uint64_t q[32][2];
            uint32_t fpcr;
            uint32_t fpsr;
            uint32_t reserved[2];
        } DBG_VREG_STATE;

        typedef struct
        {
            pid_t pid;
            uint64_t addr;
            uint64_t mask;     /* DBG_GP_* */
            uint64_t regs[31]; /* X0..X30，只取 mask 选中的项 */
            uint64_t sp;
            uint64_t pc;
            uint64_t pstate; /* 只取 NZCV[31:28] */
            uint32_t flags;  /* DBG_SET_F_ONCE / DBG_SET_F_CLEAR */
            uint32_t reserved;
        } DBG_SET_GP;

        typedef struct
        {
            pid_t pid;
            uint64_t addr;
            uint64_t mask; /* DBG_VREG_* */
            DBG_VREG_STATE vregs;
            uint32_t flags; /* DBG_SET_F_ONCE / DBG_SET_F_CLEAR */
            uint32_t reserved;
        } DBG_SET_VREGS;

        typedef struct
        {
            uint64_t magic;
        } CHECK_LOAD;

        typedef struct
        {
            pid_t pid;
            uintptr_t addr;
            void *buffer;
            size_t size;
        } COPY_MEMORY;

        typedef struct
        {
            char name[64];
            pid_t pid;
        } GET_PID;

        typedef struct
        {
            pid_t pid;
            char name[64];
            uintptr_t base;
        } GET_BASE;

        typedef struct
        {
            pid_t pid;
            uint64_t addr;
            int type;   /* 0=R 1=W 2=RW 3=X */
            size_t len; /* 1/2/4/8；X 固定 4 */
        } DBG_INSTALL;

        typedef struct
        {
            pid_t pid;
            uint64_t addr;
            uint8_t enable; /* 线上必须为 0 或 1；布局保持不变。 */
        } DBG_UPDATE;

        typedef struct
        {
            pid_t pid;
            uint64_t addr;
            int type;     /* DBG_HIT_REGS / DBG_HIT_VREGS */
            void *buffer; /* 用户态输出缓冲 */
        } DBG_GET_HIT;

        typedef struct
        {
            pid_t pid;
            uint64_t addr;
        } DBG_REMOVE;
    } // namespace protocol

    using namespace protocol;

    enum class Backend
    {
        Hardware,
        Pte
    };
    enum class BreakpointType : int
    {
        Read = 0,
        Write = 1,
        ReadWrite = 2,
        Execute = 3
    };
    struct Registers
    {
        uint64_t x[31];
        uint64_t sp, pc, pstate;
    };
    using VectorRegisters = protocol::DBG_VREG_STATE;
    using GeneralWrite = protocol::DBG_SET_GP;
    using VectorWrite = protocol::DBG_SET_VREGS;

    using DebugEvent = protocol::DEBUG_EVENT;
    using DebugCapabilities = protocol::DEBUG_CAPS;
    struct DebugSessionOptions
    {
        uint32_t lease_ms = 10000, capacity = 128;
    };

    using TouchStatus = protocol::TOUCH_STATUS;
    struct TouchAttributes
    {
        uint32_t mask = 0;
        int32_t pressure = 0, touch_major = 0, width_major = 0;
    };
    struct TouchScreen
    {
        uint32_t width = 0, height = 0, rotation = 0; // Logical pixels, Android 0..3.
    };

    static_assert(sizeof(void *) == 8, "The driver ABI requires 64-bit userspace");
    static_assert(sizeof(Registers) == 272);
    static_assert(sizeof(VectorRegisters) == 528);
    static_assert(sizeof(protocol::CHECK_LOAD) == 8);
    static_assert(sizeof(protocol::COPY_MEMORY) == 32);
    static_assert(sizeof(protocol::GET_PID) == 68);
    static_assert(sizeof(protocol::GET_BASE) == 80);
    static_assert(sizeof(protocol::DBG_INSTALL) == 32);
    static_assert(sizeof(protocol::DBG_UPDATE) == 24);
    static_assert(sizeof(protocol::DBG_GET_HIT) == 32);
    static_assert(sizeof(protocol::DBG_REMOVE) == 16);
    static_assert(sizeof(GeneralWrite) == 304);
    static_assert(sizeof(VectorWrite) == 560);
    static_assert(sizeof(protocol::GYRO_CONTROL) == 20);
    static_assert(sizeof(protocol::TOUCH_BIND) == 64);
    static_assert(sizeof(protocol::TOUCH_BIND_SCREEN) == 80);
    static_assert(sizeof(protocol::TOUCH_EVENT) == 16);
    static_assert(sizeof(protocol::TOUCH_EVENT_EX) == 32);
    static_assert(sizeof(TouchStatus) == 96);
    static_assert(sizeof(DebugEvent) == 56);
    static_assert(sizeof(DebugCapabilities) == 24);
    static_assert(offsetof(protocol::COPY_MEMORY, buffer) == 16);
    static_assert(offsetof(protocol::GET_BASE, base) == 72);
    static_assert(offsetof(protocol::DBG_GET_HIT, buffer) == 24);
    static_assert(offsetof(protocol::DBG_UPDATE, enable) == 16);

    // ---- SDK 内部辅助函数（原 Kernel.cpp 匿名命名空间，逻辑原样） ----

    inline bool parse_touch_display(const char *line, uint32_t &width,
                                    uint32_t &height, uint32_t &rotation) noexcept
    {
        if (!line || !std::strstr(line, "Viewport INTERNAL:"))
            return false;
        const char *id = std::strstr(line, "displayId=");
        const char *orientation = std::strstr(line, "orientation=");
        const char *frame = std::strstr(line, "logicalFrame=");
        int display_id, angle, left, top, right, bottom;
        if (!id || !orientation || !frame ||
            std::sscanf(id, "displayId=%d", &display_id) != 1 || display_id != 0 ||
            std::sscanf(orientation, "orientation=%d", &angle) != 1 || angle < 0 || angle > 3 ||
            std::sscanf(frame, "logicalFrame=[%d, %d, %d, %d]", &left, &top, &right, &bottom) != 4 ||
            left != 0 || top != 0 || right < 2 || bottom < 2)
            return false;
        const char *active = std::strstr(line, "isActive=");
        if (active && (std::strstr(active, "isActive=[0]") == active ||
                       std::strstr(active, "isActive=[false]") == active ||
                       std::strstr(active, "isActive=false") == active))
            return false;
        width = static_cast<uint32_t>(right);
        height = static_cast<uint32_t>(bottom);
        rotation = static_cast<uint32_t>(angle);
        return true;
    }
    inline int copy_name(char (&out)[64], const char *name) noexcept
    {
        if (!name || !*name)
            return -EINVAL;
        const size_t size = strnlen(name, sizeof(out));
        if (size == sizeof(out))
            return -ENAMETOOLONG;
        std::memcpy(out, name, size + 1);
        return 0;
    }
    inline unsigned long select(Backend backend, unsigned long hardware, unsigned long pte) noexcept
    {
        return backend == Backend::Pte ? pte : hardware;
    }
    // 原 Kernel::request —— 无状态通道 ioctl(-1)
    inline int request(unsigned long command, void *payload = nullptr) noexcept
    {
        const int result = ioctl(-1, command, payload);
        return result == -1 ? -errno : result;
    }

} // namespace polaris

namespace diRW
{
    namespace proto = polaris::protocol;

    // polaris 驱动后端：走 ioctl(-1) 通道，无设备节点、无需 fd。
    // 命令号、结构体、参数校验与错误码判断全部沿用 SDK 原样。
    class PolarisRW : public baseRW
    {
    public:
        PolarisRW(PidMode mode, int tpid = 0);

        bool readv(uintptr_t addr, void *buffer, size_t size) override;
        bool writev(uintptr_t addr, void *buffer, size_t size) override;
        uintptr_t get_module_base(const char *name) override;

        int probe() const;
        bool check_load() const;
        // 按完整 cmdline 精确匹配取 PID（不是按包名）
        pid_t get_pid_by_cmdline(const char *exact_cmdline);

        // ---- 断点（Backend / BreakpointType 沿用 polaris 定义） ----
        bool bp_install(polaris::Backend backend, uint64_t addr,
                        polaris::BreakpointType type, size_t length);
        bool bp_update(polaris::Backend backend, uint64_t addr, bool enable);
        bool bp_get_regs(polaris::Backend backend, uint64_t addr, polaris::Registers &out);
        bool bp_get_vregs(polaris::Backend backend, uint64_t addr, polaris::VectorRegisters &out);
        bool bp_set_regs(polaris::Backend backend, uint64_t addr, const polaris::GeneralWrite &set);
        bool bp_set_vregs(polaris::Backend backend, uint64_t addr, const polaris::VectorWrite &set);
        bool bp_remove(polaris::Backend backend, uint64_t addr);
        bool bp_remove_all(polaris::Backend backend);

        // ---- 陀螺仪 ----
        bool gyro_set(bool enable, float x = 0, float y = 0, float z = 0,
                      uint32_t type_mask = 0);

        // ---- 触摸 ----
        bool touch_display(polaris::TouchScreen &out);
        bool touch_bind(const char *device_name = "");
        bool touch_bind(const polaris::TouchScreen &screen, const char *device_name = "");
        bool touch_down(int slot, int x, int y);
        bool touch_down_auto(int x, int y, int &slot);
        bool touch_down(int slot, int x, int y, const polaris::TouchAttributes &attributes);
        bool touch_move(int slot, int x, int y);
        bool touch_move(int slot, int x, int y, const polaris::TouchAttributes &attributes);
        bool touch_up(int slot);
        bool touch_status(polaris::TouchStatus &out);
        bool touch_release_all();
        bool touch_unbind();
    };

    // --- inline implementations ---

    inline PolarisRW::PolarisRW(PidMode mode, int tpid) : baseRW(mode, tpid)
    {
        connected = check_load();
        if (connected)
            printf("\n[+] polaris 驱动连接成功。\n");
        else
            printf("\n[-] polaris 驱动未加载或无 root 权限\n");
    }

    inline bool PolarisRW::readv(uintptr_t addr, void *buffer, size_t size)
    {
        proto::COPY_MEMORY query{getPid(), addr, buffer, size};
        return polaris::request(proto::OP_CMD_READ_MEM, &query) == 0;
    }

    inline bool PolarisRW::writev(uintptr_t addr, void *buffer, size_t size)
    {
        (void)addr;
        (void)buffer;
        (void)size;
        return false;
    }

    inline uintptr_t PolarisRW::get_module_base(const char *name)
    {
        proto::GET_BASE query{};
        query.pid = getPid();
        int result = polaris::copy_name(query.name, name);
        if (result)
            return 0;
        result = polaris::request(proto::OP_CMD_GET_BASE, &query);
        if (result)
            return 0;
        if (!query.base)
            return 0;
        return query.base;
    }

    inline int PolarisRW::probe() const
    {
        proto::CHECK_LOAD query{proto::COMM_MAGIC};
        return polaris::request(proto::OP_CMD_CHECK_LOAD, &query);
    }

    inline bool PolarisRW::check_load() const
    {
        return probe() == 0;
    }

    inline pid_t PolarisRW::get_pid_by_cmdline(const char *exact_cmdline)
    {
        proto::GET_PID query{};
        int result = polaris::copy_name(query.name, exact_cmdline);
        if (result)
            return -1;
        result = polaris::request(proto::OP_CMD_GET_PID, &query);
        if (result)
            return -1;
        if (query.pid <= 0)
            return -1;
        return query.pid;
    }

    inline bool PolarisRW::bp_install(polaris::Backend backend, uint64_t addr,
                                      polaris::BreakpointType type, size_t length)
    {
        proto::DBG_INSTALL query{getPid(), addr, static_cast<int>(type), length};
        return polaris::request(polaris::select(backend, proto::OP_CMD_DBG_INSTALL,
                                                proto::OP_CMD_PTE_INSTALL),
                                &query) == 0;
    }

    inline bool PolarisRW::bp_update(polaris::Backend backend, uint64_t addr, bool enable)
    {
        proto::DBG_UPDATE query{getPid(), addr, static_cast<uint8_t>(enable)};
        return polaris::request(polaris::select(backend, proto::OP_CMD_DBG_UPDATE,
                                                proto::OP_CMD_PTE_UPDATE),
                                &query) == 0;
    }

    inline bool PolarisRW::bp_get_regs(polaris::Backend backend, uint64_t addr,
                                       polaris::Registers &out)
    {
        proto::DBG_GET_HIT query{getPid(), addr, proto::DBG_HIT_REGS, &out};
        return polaris::request(polaris::select(backend, proto::OP_CMD_DBG_GET_HIT,
                                                proto::OP_CMD_PTE_GET_HIT),
                                &query) == 0;
    }

    inline bool PolarisRW::bp_get_vregs(polaris::Backend backend, uint64_t addr,
                                        polaris::VectorRegisters &out)
    {
        proto::DBG_GET_HIT query{getPid(), addr, proto::DBG_HIT_VREGS, &out};
        return polaris::request(polaris::select(backend, proto::OP_CMD_DBG_GET_HIT,
                                                proto::OP_CMD_PTE_GET_HIT),
                                &query) == 0;
    }

    inline bool PolarisRW::bp_set_regs(polaris::Backend backend, uint64_t addr,
                                       const polaris::GeneralWrite &set)
    {
        polaris::GeneralWrite query = set;
        query.pid = getPid();
        query.addr = addr;
        return polaris::request(polaris::select(backend, proto::OP_CMD_DBG_SET_GP,
                                                proto::OP_CMD_PTE_SET_GP),
                                &query) == 0;
    }

    inline bool PolarisRW::bp_set_vregs(polaris::Backend backend, uint64_t addr,
                                        const polaris::VectorWrite &set)
    {
        polaris::VectorWrite query = set;
        query.pid = getPid();
        query.addr = addr;
        return polaris::request(polaris::select(backend, proto::OP_CMD_DBG_SET_VREGS,
                                                proto::OP_CMD_PTE_SET_VREGS),
                                &query) == 0;
    }

    inline bool PolarisRW::bp_remove(polaris::Backend backend, uint64_t addr)
    {
        proto::DBG_REMOVE query{getPid(), addr};
        return polaris::request(polaris::select(backend, proto::OP_CMD_DBG_REMOVE,
                                                proto::OP_CMD_PTE_REMOVE),
                                &query) == 0;
    }

    inline bool PolarisRW::bp_remove_all(polaris::Backend backend)
    {
        return polaris::request(polaris::select(backend, proto::OP_CMD_DBG_REMOVE_ALL,
                                                proto::OP_CMD_PTE_REMOVE_ALL)) == 0;
    }

    inline bool PolarisRW::gyro_set(bool enable, float x, float y, float z,
                                    uint32_t type_mask)
    {
        proto::GYRO_CONTROL query{};
        query.enable = enable;
        query.type_mask = type_mask;
        std::memcpy(&query.x, &x, sizeof(x));
        std::memcpy(&query.y, &y, sizeof(y));
        std::memcpy(&query.z, &z, sizeof(z));
        return polaris::request(proto::OP_CMD_GYRO, &query) == 0;
    }

    inline bool PolarisRW::touch_display(polaris::TouchScreen &out)
    {
        out = {};
        FILE *stream = popen("/system/bin/dumpsys input 2>/dev/null", "r");
        if (!stream)
            return false;
        polaris::TouchScreen detected{};
        bool found = false;
        char line[2048];
        // Drain before pclose so a large dump cannot block its writer on the pipe.
        while (std::fgets(line, sizeof(line), stream))
            if (!found)
                found = polaris::parse_touch_display(line, detected.width,
                                                     detected.height, detected.rotation);
        const int status = pclose(stream);
        if (!found || status != 0)
            return false;
        out = detected;
        return true;
    }

    inline bool PolarisRW::touch_bind(const char *device_name)
    {
        if (!device_name)
            return false;
        polaris::TouchScreen screen{};
        if (!touch_display(screen))
            return false;
        return touch_bind(screen, device_name);
    }

    inline bool PolarisRW::touch_bind(const polaris::TouchScreen &screen,
                                      const char *device_name)
    {
        proto::TOUCH_BIND_SCREEN query{};
        if (!device_name)
            return false;
        if (screen.width < 2 || screen.height < 2 || screen.width > INT32_MAX ||
            screen.height > INT32_MAX || screen.rotation > 3)
            return false;
        if (*device_name)
        {
            const int result = polaris::copy_name(query.name, device_name);
            if (result)
                return false;
        }
        query.width = screen.width;
        query.height = screen.height;
        query.rotation = screen.rotation;
        return polaris::request(proto::OP_CMD_TOUCH_BIND_SCREEN, &query) == 0;
    }

    inline bool PolarisRW::touch_down(int slot, int x, int y)
    {
        proto::TOUCH_EVENT query{proto::TOUCH_ACTION_DOWN, slot, x, y};
        return polaris::request(proto::OP_CMD_TOUCH_EVENT, &query) == 0;
    }

    inline bool PolarisRW::touch_down_auto(int x, int y, int &slot)
    {
        proto::TOUCH_EVENT query{proto::TOUCH_ACTION_DOWN, 0, x, y};
        slot = -1;
        const int result = polaris::request(proto::OP_CMD_TOUCH_ALLOC, &query);
        if (result < 0)
            return false;
        slot = result;
        return true;
    }

    inline bool PolarisRW::touch_down(int slot, int x, int y,
                                      const polaris::TouchAttributes &attributes)
    {
        proto::TOUCH_EVENT_EX query{{proto::TOUCH_ACTION_DOWN, slot, x, y}, attributes.mask, attributes.pressure, attributes.touch_major, attributes.width_major};
        return polaris::request(proto::OP_CMD_TOUCH_EVENT_EX, &query) == 0;
    }

    inline bool PolarisRW::touch_move(int slot, int x, int y)
    {
        proto::TOUCH_EVENT query{proto::TOUCH_ACTION_MOVE, slot, x, y};
        return polaris::request(proto::OP_CMD_TOUCH_EVENT, &query) == 0;
    }

    inline bool PolarisRW::touch_move(int slot, int x, int y,
                                      const polaris::TouchAttributes &attributes)
    {
        proto::TOUCH_EVENT_EX query{{proto::TOUCH_ACTION_MOVE, slot, x, y}, attributes.mask, attributes.pressure, attributes.touch_major, attributes.width_major};
        return polaris::request(proto::OP_CMD_TOUCH_EVENT_EX, &query) == 0;
    }

    inline bool PolarisRW::touch_up(int slot)
    {
        proto::TOUCH_EVENT query{proto::TOUCH_ACTION_UP, slot, 0, 0};
        return polaris::request(proto::OP_CMD_TOUCH_EVENT, &query) == 0;
    }

    inline bool PolarisRW::touch_status(polaris::TouchStatus &out)
    {
        polaris::TouchStatus query{};
        int result = polaris::request(proto::OP_CMD_TOUCH_STATUS, &query);
        if (!result)
            out = query;
        return result == 0;
    }

    inline bool PolarisRW::touch_release_all()
    {
        return polaris::request(proto::OP_CMD_TOUCH_RELEASE) == 0;
    }

    inline bool PolarisRW::touch_unbind()
    {
        return polaris::request(proto::OP_CMD_TOUCH_UNBIND) == 0;
    }

    // polaris 调试会话：单独成类，会话 fd 直接在本类内管理。
    // 返回值沿用 SDK 原样：0 成功、负数 errno、-EOVERFLOW 表示事件丢失。
    // 不继承 baseRW —— 其读写依赖暂停事件，不是通用读写后端。
    class PolarisDebug
    {
    public:
        static int snapshot_capabilities(polaris::Backend backend,
                                         polaris::DebugCapabilities &out);

        int open(pid_t pid, const polaris::DebugSessionOptions &options = {});
        int close();
        int native_handle() const;
        int capabilities(polaris::DebugCapabilities &out) const;

        int install(uint64_t address, polaris::BreakpointType type, size_t length,
                    uint64_t &id, polaris::Backend backend = polaris::Backend::Hardware) const;
        int remove(uint64_t breakpoint_id) const;

        int wait_event(polaris::DebugEvent &out, uint32_t timeout_ms = 1000) const;
        int get_registers(const polaris::DebugEvent &event, polaris::Registers &out) const;
        int set_registers(const polaris::DebugEvent &event, const polaris::Registers &value) const;
        int read_memory(const polaris::DebugEvent &event, uint64_t address,
                        void *out, size_t size) const;
        int write_memory(const polaris::DebugEvent &event, uint64_t address,
                         const void *data, size_t size) const;
        int continue_event(const polaris::DebugEvent &event) const;
        int single_step(const polaris::DebugEvent &event) const;

    private:
        int fd_ = -1;
        int request(unsigned long command, void *payload) const;
    };

    // --- inline implementations ---

    inline int PolarisDebug::snapshot_capabilities(polaris::Backend backend,
                                                   polaris::DebugCapabilities &out)
    {
        out = {};
        if (backend != polaris::Backend::Hardware && backend != polaris::Backend::Pte)
            return -EINVAL;
        out.flags = proto::DEBUG_CAP_SNAPSHOT | proto::DEBUG_CAP_QUEUED_WRITE |
                    proto::DEBUG_CAP_OVERWRITE;
        return 0;
    }

    inline int PolarisDebug::open(pid_t pid, const polaris::DebugSessionOptions &options)
    {
        if (fd_ >= 0)
            return -EALREADY;
        proto::DEBUG_SESSION_OPEN req{pid, options.lease_ms, options.capacity, 0};
        int rc = polaris::request(proto::OP_CMD_SESSION_OPEN, &req);
        if (rc < 0)
            return rc;
        fd_ = rc;
        return 0;
    }

    inline int PolarisDebug::close()
    {
        if (fd_ < 0)
            return 0;
        int rc = request(proto::DEBUG_IO_CLOSE, nullptr);
        ::close(fd_);
        fd_ = -1;
        return rc;
    }

    inline int PolarisDebug::native_handle() const
    {
        return fd_;
    }

    inline int PolarisDebug::capabilities(polaris::DebugCapabilities &out) const
    {
        proto::DEBUG_CAPS query{};
        int rc = request(proto::DEBUG_IO_CAPS, &query);
        if (!rc)
            out = query;
        return rc;
    }

    inline int PolarisDebug::install(uint64_t address, polaris::BreakpointType type,
                                     size_t length, uint64_t &id,
                                     polaris::Backend backend) const
    {
        id = 0;
        if (length > 8)
            return -EINVAL;
        proto::DEBUG_BREAKPOINT query{address, 0, static_cast<uint32_t>(backend),
                                      static_cast<uint32_t>(type), static_cast<uint32_t>(length), 0};
        int rc = request(proto::DEBUG_IO_INSTALL, &query);
        if (!rc)
            id = query.breakpoint_id;
        return rc;
    }

    inline int PolarisDebug::remove(uint64_t breakpoint_id) const
    {
        proto::DEBUG_BREAKPOINT query{};
        query.breakpoint_id = breakpoint_id;
        return request(proto::DEBUG_IO_REMOVE, &query);
    }

    inline int PolarisDebug::wait_event(polaris::DebugEvent &out, uint32_t timeout_ms) const
    {
        proto::DEBUG_WAIT query{};
        query.timeout_ms = timeout_ms;
        int rc = request(proto::DEBUG_IO_WAIT, &query);
        if (!rc || rc == -EOVERFLOW)
            out = query.event;
        return rc;
    }

    inline int PolarisDebug::get_registers(const polaris::DebugEvent &event,
                                           polaris::Registers &out) const
    {
        proto::DEBUG_REGISTERS query{};
        query.event = event;
        int rc = request(proto::DEBUG_IO_GET_REGS, &query);
        if (!rc)
            std::memcpy(&out, query.regs, sizeof(out));
        return rc;
    }

    inline int PolarisDebug::set_registers(const polaris::DebugEvent &event,
                                           const polaris::Registers &value) const
    {
        proto::DEBUG_REGISTERS query{};
        query.event = event;
        std::memcpy(query.regs, &value, sizeof(value));
        return request(proto::DEBUG_IO_SET_REGS, &query);
    }

    inline int PolarisDebug::read_memory(const polaris::DebugEvent &event,
                                         uint64_t address, void *out, size_t size) const
    {
        if (!out || !size || address + size < address)
            return -EINVAL;
        for (size_t done = 0; done < size;)
        {
            proto::DEBUG_MEMORY query{};
            query.event = event;
            query.address = address + done;
            query.size = std::min(size - done, sizeof(query.data));
            int rc = request(proto::DEBUG_IO_READ, &query);
            if (rc)
                return rc;
            std::memcpy(static_cast<char *>(out) + done, query.data, query.size);
            done += query.size;
        }
        return 0;
    }

    inline int PolarisDebug::write_memory(const polaris::DebugEvent &event,
                                          uint64_t address, const void *data,
                                          size_t size) const
    {
        if (!data || !size || address + size < address)
            return -EINVAL;
        for (size_t done = 0; done < size;)
        {
            proto::DEBUG_MEMORY query{};
            query.event = event;
            query.address = address + done;
            query.size = std::min(size - done, sizeof(query.data));
            std::memcpy(query.data, static_cast<const char *>(data) + done, query.size);
            int rc = request(proto::DEBUG_IO_WRITE, &query);
            if (rc)
                return rc;
            done += query.size;
        }
        return 0;
    }

    inline int PolarisDebug::continue_event(const polaris::DebugEvent &event) const
    {
        polaris::DebugEvent query = event;
        return request(proto::DEBUG_IO_CONTINUE, &query);
    }

    inline int PolarisDebug::single_step(const polaris::DebugEvent &event) const
    {
        polaris::DebugEvent query = event;
        return request(proto::DEBUG_IO_STEP, &query);
    }

    inline int PolarisDebug::request(unsigned long command, void *payload) const
    {
        if (fd_ < 0)
            return -ESHUTDOWN;
        const int rc = ioctl(fd_, command, payload);
        return rc < 0 ? -errno : rc;
    }

} // namespace diRW

#endif
