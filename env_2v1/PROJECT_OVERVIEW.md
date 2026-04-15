# env_2v1 / AirCombatDemo 项目详解（超详细）

> 本文档面向第一次接触该仓库的同学，目标是：
> 1) 讲清楚“这个项目是什么、能做什么”；
> 2) 讲清楚“代码结构与模块职责”；
> 3) 讲清楚“数据结构如何在模块间流动”；
> 4) 讲清楚“如何构建、如何在 Python 中使用、如何录制/回放 TacView”。
>
> 仓库根目录：`D:\HARL\env_2v1`

---

## 1. 项目一句话概览

这是一个**空战对抗仿真环境**（含飞行动力学/导弹模型/雷达与告警/决策逻辑/TacView 可视化输出），并通过 **pybind11** 导出为 Python 扩展模块（C++ 写的环境，Python 调用），用于强化学习/对抗算法训练或离线仿真。

从 `CMakeLists.txt` 可以看到：最终产物是一个 pybind11 模块 `AirCombat_demo`（输出名被改成 `AirCombat_demo_fp.so`，适配 Linux），它链接了多个静态库模块：

- `FlyTac`：飞行器/导弹的动力学与运动学
- `CombatSimulation`：作战对象封装与仿真运行
- `Sensor`：雷达/探测/告警相关
- `BlueDecision`：蓝方决策（多模式：搜索/中制导/攻击/规避/迂回…）
- `NEU`：红方决策（多模式，含接力制导等）
- `TacView`：ACMI/TacView 输出（实时服务器或文件）
- `Tools`：工具函数（坐标、接口封装、杂项）

> `difference.md` 记录了把 Windows 代码迁移到 Linux 时涉及的差异点（`SYSTEMTIME`、`strcpy_s/sprintf_s`、`<windows.h>`、socket Open 等）。

---

## 2. 仓库结构与“每个目录是干什么的”

（以你当前看到的结构为准）

- `CMakeLists.txt`
  - 顶层构建脚本：定义模块库，定义 pybind11 模块，配置输出路径。

- `src/`
  - **所有核心 C++ 源码**。

  - `src/AirCombat_demo.cpp`
    - **Python 绑定入口**（pybind11 模块）。
    - 同时也是“环境初始化/步进/状态打包(Numpy)等”的关键胶水代码。

  - `src/Tools/`
    - 通用工具与桥接接口。
    - `interface.h` 极其关键：定义了环境对外导出 API：`InitEnv/EnvStep/RadarStep/...`，以及最核心的数据结构 `PlaneState_S` 与导弹/告警结构。

  - `src/FlyTac/`
    - `aircraft.*`、`missile.*`：飞行器/导弹模型。

  - `src/CombatSimulation/`
    - `UnitDefine.*`：仿真中作战对象（飞机/导弹）封装基类与运行函数。

  - `src/Sensor/`
    - `radar.*`、`missile_radar.*` 等：雷达、探测、末制导捕获等。

  - `src/BlueDecision/`
    - `BlueDecision.*` 以及 `blueInterface.h`：蓝方决策逻辑与输入输出结构定义。

  - `src/NEU/`
    - `RedDecision.*`、`uavsInterface.*`、`Control.*`：红方决策与控制/编队/机动等。

  - `src/TacView/`
    - `TacViewOutput.*`、`TacViewFile_T.*`：TacView（ACMI）数据输出；支持“写文件/发服务”。

- `include/pybind11/`
  - pybind11 源码子模块（仓库内置一份）。

- `build/`
  - CMake 构建产物目录（已有历史构建痕迹）。

- `lib/`
  - 目前为空（但 `src/libs/` 下有 `wguazj.dll/.lib`，可能是历史或特定平台依赖）。

---

## 3. 最重要的数据结构：PlaneState_S / MissileState_S

### 3.1 PlaneState_S（环境状态的“单机视角 + 仿真内部共享结构”）

定义在 `src/Tools/interface.h`。

它包含：

- 飞机生存与阵营
  - `_isAlive`：是否存活
  - `_team`：阵营（通常 1 红方、2 蓝方，但你们代码里也可能反过来用，需结合初始化）
  - `_planeID`：飞机 ID（例如 `10010, 10011, 20010`）

- 位置与姿态（LLA + 欧拉角）
  - `_longitude/_latitude/_altitude`
  - `_roll/_pitch/_yaw`

- 控制量（供仿真推进时使用）
  - `_roll_ctrl/_pitch_ctrl/_yaw_ctrl/_throttle`

- 速度
  - `_velocity_north/_velocity_east/_velocity_downward` + `TAS`（真空速）

- 雷达参数与模式
  - `_raderState`：雷达开关/状态（0 关机 1 搜索 2 锁定）
  - `_radar_*`：扫描距离、波束宽度、方位/俯仰等
  - `_radarMode`：`RadarMode_E`（普通、协同、ESM、接力制导等）

- 导弹与告警
  - `_missileState[Max_Missile_Count]`：每个挂架导弹的状态
  - `_recvRadarWarnState[...]`：接收敌方雷达告警

并提供了便捷初始化函数：

- `initRadar()`：把雷达参数恢复到默认
- `initCtrl()`：把控制量恢复到默认

### 3.2 MissileState_S（导弹的关键状态）

同在 `interface.h`：

- `_missile_live`：导弹生命状态
  - 典型含义：`1` 运行中、`0` 未发射/死亡、`-1` 命中、`-2` 超程未命中、`-3` 清理…（具体以飞弹模型实现为准）

- `_radar_state`：末制导雷达是否捕获
- `_targetID`：目标 ID
- 位置：`_longitude/_latitude/_altitude`

> 你的 Python 状态打包里（`GetGlobalStateArray()`）只把 `_missile_live==1` 的导弹写入观察，否则填 0。

---

## 4. 模块职责与依赖关系（非常关键）

从 `CMakeLists.txt` 的 `target_link_libraries` 可以读出模块依赖链：

- `CombatSimulation` 依赖 `FlyTac`
- `NEU` 依赖 `CombatSimulation`
- `BlueDecision` 依赖 `CombatSimulation`
- `Tools` 依赖 `TacView`
- `AirCombat_demo`（pybind 模块）链接所有：
  - `BlueDecision NEU Sensor TacView Tools FlyTac CombatSimulation`

可以理解为：

1) **最底层**：`FlyTac`（动力学/运动学）
2) **仿真层**：`CombatSimulation`（组织飞机/导弹对象并按 dt 推进）
3) **上层能力**：`Sensor`（探测/雷达/告警）、`TacView`（记录/可视化）
4) **决策层**：`BlueDecision`/`NEU`（根据状态产生控制与开火指令）
5) **胶水层 / 对外 API**：`Tools/interface.h` + `AirCombat_demo.cpp`（对外暴露 EnvInit/Step/状态）

---

## 5. Python 绑定入口：AirCombat_demo.cpp 在干什么

`src/AirCombat_demo.cpp` 做了几件非常“环境化”的事：

### 5.1 全局对象与全局状态

文件中有全局对象（注意：这意味着此环境实例在 C++ 层不是天然多实例安全的）：

- `BlueAirplaneUnit PlaneBlue1;`
- `BlueAirplaneUnit PlaneBlue2;`（声明了但本片段中未见使用点，可能留作扩展）
- `RedAirplaneUnit PlaneRed1;`
- `RedAirplaneUnit PlaneRed2;`
- `PlaneState_S planes[_PLANECOUNT];`，其中 `_PLANECOUNT=3`
- `GlobalState_S global_state;`（一个“更结构化”的全局状态快照）

并且用 `_PLANECOUNT=3` 配置：

- 蓝方两架：`planes[0]=10010`、`planes[1]=10011`
- 红方一架：`planes[2]=20010`

（注意：注释/命名上“红蓝”与 `_team` 的数值可能要结合实际初始化逻辑确认。）

### 5.2 用 Numpy 打包全局状态：GetGlobalStateArray()

`GetGlobalStateArray()` 返回 `py::array_t<double>`，把环境中的飞机与导弹状态压平到一维数组：

- 飞机：`MAX_PLANES=3`，每架 9 维
  - `[id, alive, lon, lat, alt, yaw, pitch, roll, tas]`

- 导弹：`MAX_MISSILES_TOTAL = 3*12`，每枚 6 维
  - `[alive, radar_state, target_id, lon, lat, alt]`

总长度：`3*9 + 36*6 = 27 + 216 = 243`？

但代码注释写的是：
- 飞机 4*9=36
- 导弹 48*6=288
- 总 324

而实际代码常量是：
- `MAX_PLANES = 3`
- `MAX_MISSILES_TOTAL = 3 * 12`

因此**注释与真实维度存在不一致**，以代码为准：

- `size = MAX_PLANES * 9 + MAX_MISSILES_TOTAL * 6 = 3*9 + 36*6 = 243`

> 建议：后续统一注释与常量，避免训练侧维度错配。

### 5.3 GetGlobalState()：结构化状态快照

除了 Numpy 版本，还有 `GlobalState_S GetGlobalState()`，把：

- 3 架飞机的状态写入 `global_state.planes[i]`
- 挑出“存活导弹”写入 `global_state.missiles[...]`
- 设置 `global_state.active_missile_count`

其中有一个明显的边界条件：

```cpp
if (planes[i]._missileState[j]._missile_live == 1 && current_missile_idx < 12)
```

但系统的导弹总数是 `3*12=36`；这里却只允许最多 12 条，疑似：

- 要么 `GlobalState_S.missiles` 的容量只有 12
- 要么这是逻辑 bug（应该 <36）

需要结合 `GlobalState_S` 的定义才能最终确认。

### 5.4 环境初始化：CEnvInit(RecFile)

`CEnvInit(bool RecFile=false)` 做了典型 reset：

- 初始化 `planes[]` 等参数
- 给每架飞机设置：经纬高、航向、油门、控制量等，并 `initRadar()`
- 调用 `InitEnv(acmi_path, planes, _PLANECOUNT)`：启动仿真
  - 当 `RecFile=true`：会生成 `.acmi` 文件名并传给 `InitEnv`，用于 TacView 录制

`acmi_path` 生成使用了 `getCurrentUTCTime()`（声明在 `TacViewOutput.h`），属于“从 Windows API 改成标准时间库”的迁移点。

---

## 6. 对外导出 API：InitEnv / EnvStep / RadarStep

在 `src/Tools/interface.h` 中，`extern "C++"` 导出了若干 API（用 `EXPORT_API` 控制符号可见性）：

- `bool InitEnv(const char* acmiPath, PlaneState_S* planes, uint32_t size);`
  - 初始化仿真环境
  - `acmiPath` 可为空（不录制），或指定 `.acmi`（录制）
  - `planes/size` 输入初始飞机状态

- `bool EnvStep(double dt, PlaneState_S* planes);`
  - 推进仿真一步
  - 通常你在 step 前先写好控制量（roll/pitch/yaw/throttle、开火、雷达模式等），然后调用 EnvStep

- `void RadarStep(int speed);`
  - 雷达逻辑单独步进（speed 可能是倍率/每帧多步）

这个设计说明：

- “动力学推进”与“雷达/探测推进”可能分开计算
- 决策层只需要读写 `planes[]` 即可驱动环境

---

## 7. 决策层接口（蓝/红）与常见调用方式

### 7.1 蓝方：BlueDecision

核心类：`BlueAirplaneUnit`（`src/BlueDecision/BlueDecison.h`）

主要方法：

- `BlueGetInitData(const BLUEDecInit&)`：初始化
- `BlueGetInputData(const PlaneState_S* p, int num)`：从环境 planes 读入决策输入
- `BlueGetMode()`：判断当前模式
- `BlueSearchDec / BlueMidGuidanceDec / BlueAttackDec / BlueEvadeDec / BlueDetourDec`：各模式决策
- `BlueFireControl(_new)`：火控逻辑（发射条件 / 去重 / 目标选择）
- `BlueDecisionRun(PlaneState_S* p, int num)`：典型“一键运行”，读入->决策->写回控制量

蓝方输入输出结构主要在 `blueInterface.h`：

- `BLUEDecInput`：包含本机状态、目标信息、火控常量、导弹状态、雷达/电子战告警等
- `BLUEDecOutput`：通常会包含控制指令、雷达模式、开火指令（需看后续定义部分）

### 7.2 红方：NEU（RedDecision）

核心类：`RedAirplaneUnit`（`src/NEU/RedDecision.h`）

结构与蓝方类似，但模式更多（`uavsInterface.h` 的 `RedActionMode`）：

- 搜索、攻击、中制导
- 接力制导（`FireRelayMode`）
- 占位（`ZhanWei_Mode`）
- 勾引/诱导（`RedLure1_Mode/RedLure2_Mode`）
- 迂回/转出/转入等

并且红方接口中显式包含：

- `oneFireAndoneRelay(...)`：一发一接力等策略

### 7.3 控制层：Control.h

`src/NEU/Control.h` 里定义了：

- `ControlInput`：期望航向/高度/速度
- `Control`：包含每架飞机的 `controlCmd[]`、`aircraftARP[]` 等 PID/控制器状态
- `controlRun(...)`：把“决策期望”转成 `PlaneState_S` 的控制量
- `setFormation(...)`：编队/队形

通常决策层输出“期望航向/高度/速度”，然后控制层把它映射到 roll/pitch/yaw/throttle。

---

## 8. TacView/ACMI 输出：怎么理解、怎么用

TacView 是常见的空战可视化工具，ACMI 是其轨迹格式。

该项目的 TacView 输出封装在 `src/TacView/TacViewOutput.h`：

- `InitServer()`：启动 TacView 服务（可能通过 socket 推送）
- `InitOneObject(...)`：初始化一个实体（飞机/导弹）
- `SendOneFrame(frame_time)`：发送一帧
- `OneFrameFlightState(...)`、`OneFrameMissileState(...)`：往帧里写飞行器/导弹状态

另外 `TacViewOutput.h` 底部声明了：

- `void getCurrentUTCTime(char *buffer, size_t size);`

用于生成 acmi 文件命名或时间戳，是 Windows->Linux 迁移后的替代实现点。

在 `AirCombat_demo.cpp` 里：

- `CEnvInit(true)` 会生成 `*.acmi` 文件名，并传给 `InitEnv`，从而录制。

---

## 9. 构建系统（CMake + pybind11）详解

### 9.1 顶层 CMake 做了什么

在 `CMakeLists.txt` 中：

1) 设置标准：C++14 `-fPIC`
2) `find_package(Python3 COMPONENTS Interpreter Development REQUIRED)`
3) 使用 Python 执行：
   - `python -c "import pybind11; print(pybind11.get_cmake_dir())"`
   - 拿到 `pybind11_DIR` 并 `find_package(pybind11 REQUIRED)`
4) `add_module_library(name)`：把 `src/<name>/*.cpp` 打成静态库
5) 手工给 `Tools` 指定源文件列表
6) `pybind11_add_module(AirCombat_demo src/AirCombat_demo.cpp)`
7) 设置输出：
   - `OUTPUT_NAME` 被设置为 `AirCombat_demo_fp`
   - `SUFFIX .so` 且 `PREFIX ""`
   - `LIBRARY_OUTPUT_DIRECTORY_<CONFIG>` 指向一个 Linux 路径：`/home/admin123/users/lc/HARL/harl/envs/custom_env`

### 9.2 一个重要现实：当前 CMakeLists 更偏向 Linux

你当前环境是 Windows（cmd.exe），但 `CMakeLists.txt` 中：

- `Python3_ROOT_DIR`、`Python3_EXECUTABLE`、`CUSTOM_SO_PATH` 都写的是 Linux 路径
- 输出强制 `SUFFIX ".so"`

这意味着：

- 该 CMakeLists 不是“即插即用的 Windows 构建脚本”
- 更像是：Linux 上给 HARL / RL 框架打包自定义 env 的构建脚本

如果你希望 Windows 本地也能编译，需要做条件分支（例如 `_WIN32`）来设置 `.pyd`/`.dll` 输出和 Python 路径。

> 但本文档的目标是“解释项目”，不会擅自改动构建逻辑。

---

## 10. 典型运行流程（从 reset 到 step）

下面是该类环境常见的“循环结构”，帮助你把模块拼起来理解：

1) Reset / Init
   - C++：`CEnvInit(RecFile)` 初始化 `planes[]` 并调用 `InitEnv(...)`
   - 决策初始化：`PlaneRed*.RedReInit()`、`PlaneBlue*.BlueReInit()` 等
   - 决策读入初始信息：`RedGetInitData(...)`、`BlueGetInitData(...)`

2) 每一步循环（伪逻辑）
   - 读取环境状态：`planes` 本身就是状态容器
   - 决策：
     - `BlueDecisionRun(planes, num)`
     - `RedDecisionRun(planes, heading, altitude, tas, num)`（红方接口可能需要额外参数）
   - 控制器：`controlRun(...)` 把期望量转成控制量（若决策不直接写控制量）
   - 环境推进：`EnvStep(dt, planes)`
   - 传感器/雷达推进：`RadarStep(speed)`（如果使用）
   - 观测输出：`GetGlobalStateArray()` 返回给 Python
   - （可选）TacView：每步写一帧

3) Termination
   - 飞机死亡、越界（例如 `CheckBoundary()`）、时间到等

> `AirCombat_demo.cpp` 中确实有 `CheckBoundary(longitude, latitude)`，说明环境可能包含“矩形区域越界”终止/惩罚。

---

## 11. 常见坑与需要特别注意的点（非常实用）

1) **全局变量导致的非多实例**
   - `planes[]`、`PlaneBlue1`、`PlaneRed1` 等是全局对象。
   - 在 Python 多进程并行（例如多环境采样）时，必须保证每个进程独立加载模块，或在 C++ 侧重构为实例化类。

2) **观测维度注释不一致**
   - `GetGlobalStateArray()` 的注释维度（324）与代码常量（243）不一致。
   - 训练侧如果按注释写，会直接错。

3) **GlobalState_S 导弹上限可能被“硬编码为 12”**
   - `GetGlobalState()` 里 `current_missile_idx < 12`。
   - 如果实际有 36 枚导弹，结构化状态会截断。

4) **平台迁移问题**
   - `difference.md` 已指出：Windows API（`SYSTEMTIME` 等）/安全字符串函数/`<windows.h>` 需要替换。
   - `TacView` 的 socket 服务器（Open/WSAStartup）可能需要 POSIX 版本。

5) **CMake 输出路径写死**
   - `CUSTOM_SO_PATH` 指向 Linux 绝对路径。
   - 这对 CI/其他机器不友好；建议改成 cache 变量或相对 build 输出。

---

## 12. 快速索引：从“我想改 X”到“我应该看哪里”

- 我想改“观测/状态向量”
  - 看 `src/AirCombat_demo.cpp`：`GetGlobalStateArray()` / `GetGlobalState()`
  - 看 `src/Tools/interface.h`：`PlaneState_S` / `MissileState_S`

- 我想改“动力学/导弹模型”
  - 看 `src/FlyTac/aircraft.*`、`src/FlyTac/missile.*`

- 我想改“仿真推进/对象组织”
  - 看 `src/CombatSimulation/UnitDefine.*`、以及 `InitEnv/EnvStep` 的实现位置（可在仓库里搜索）

- 我想改“蓝方策略”
  - 看 `src/BlueDecision/BlueDecision.cpp`、`src/BlueDecision/BlueDecison.h`、`src/BlueDecision/blueInterface.h`

- 我想改“红方策略/接力制导”
  - 看 `src/NEU/RedDecision.*`、`src/NEU/uavsInterface.h`

- 我想改“控制器/编队”
  - 看 `src/NEU/Control.*`

- 我想改“传感器/雷达逻辑”
  - 看 `src/Sensor/radar.*`、`src/Sensor/missile_radar.*`

- 我想改“TacView 输出/ACMI”
  - 看 `src/TacView/TacViewOutput.*`、`src/TacView/TacViewFile_T.*`

---

## 13. 下一步建议（你可能马上用得上）

如果你打算把它作为 RL 环境长期维护，建议按优先级做三件“低风险高收益”的整理：

1) **把 `AirCombat_demo.cpp` 的观测维度与注释统一**，并在 Python 侧写一个断言测试。
2) **把 CMake 输出路径参数化**（改成 `-DCUSTOM_SO_PATH=...`），避免写死。
3) **把“全局状态”封装为一个 Environment 类**，为多实例并行铺路。

---

## 14. 附：difference.md 的含义（迁移备忘）

`difference.md` 记录了 Windows -> Linux 迁移中必须改的点：

- `SYSTEMTIME` / `GetSystemTime`：用 `<chrono>` 或 `<time.h>` 替代
- `strcpy_s/sprintf_s`：用 `strncpy/snprintf` 或 `strcpy/sprintf`（记得长度检查）
- `Open()` 之类 socket 封装如果是 Winsock，需要换成 POSIX socket
- `TacViewFile_T.cpp` 中的 `<windows.h>` 需要替换

这文件更像是“跨平台移植 Checklist”。

