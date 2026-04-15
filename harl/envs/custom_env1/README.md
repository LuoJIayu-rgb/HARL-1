# HARL 自定义环境（custom_env）学习指南

本目录提供了一个接入 HARL（Hybrid/Hierarchical Actor-Critic RL 库）训练框架的**自定义多智能体空战环境**示例。

它的核心是：

- **底层仿真**：C++/pybind 暴露为 Python 扩展模块（当前目录里是 `AirCombat_demo_fp` / `AirCombat_demo`）。
- **PettingZoo 环境**：用 PettingZoo 的 `ParallelEnv` 规范把仿真包装成“多智能体并行 step”的标准接口（`env_fp.py`）。
- **HARL 适配层**：把 PettingZoo 环境适配成 HARL 训练管线期望的 `reset()/step()` 返回格式（`env.py`）。
- **特征工程与奖励**：将 C++ 原始状态加工为可学习的向量（`extern_fp.py`/`extern.py`），并计算 shaping/team reward。

本文会详细解释：代码结构、每个文件的作用、关键调用链、建议的学习方式，以及如何照着写一个类似的环境项目。

---

## 1. 目录结构总览

（以 `harl/envs/custom_env` 为根）

- `README.md`
  - 本文档。
- `__init__.py`
  - **Gymnasium 注册**（`register(id="uav-combat-v0", entry_point=...)`）。
  - 注意：这是给 Gymnasium/EPyMARL 风格 wrapper 用的注册入口；HARL 训练默认走 `envs_tools.py` 的 `uav` 分支，不一定需要它。
- `env.py`
  - **HARL 适配器**：`HARLUAVEnv`。
  - 对外暴露 HARL 期望的接口：`reset()` 返回 `(local_obs, global_state, available_actions)`；`step()` 返回 `(local_obs, global_state, rewards, dones, infos, available_actions)`。
- `env_fp.py`
  - **PettingZoo 并行环境**：`PettingZooUAVCombatEnv_FP(ParallelEnv)`。
  - 直接对接底层仿真模块，定义 observation/action space、维护 episode 状态、实现 `reset/step/state/get_state_size`。
- `env_2v2.py`
  - 另一个环境/变体（2v2 版本或旧版本）。如果你要扩展为不同对抗规模，通常会从这里或 `env_fp.py` 派生。
- `extern_fp.py` / `extern.py`
  - **对接与特征工程**：
    - `ObservationProcessor`：把 C++ 的结构体状态加工成固定维度向量（含角度 sin/cos 编码、距离归一化、死亡时的“冻结/中性观测”等）。
    - `RewardCalculator`、`GlobalStateProcessor` 等（在文件中定义，`env_fp.py` 会调用）。
  - `extern_fp.py` 更像“FP 版本（2v1/2v? + 一些共享特征）”的实现；`extern.py` 可能是旧版本或另一套状态定义。
- `uav_logger.py`
  - HARL 的 logger 适配：`UAVLogger(BaseLogger)`。
- `test_env_fp.py`
  - 一个**最小可运行脚本**：直接实例化 `PettingZooUAVCombatEnv_FP` 做 reset/step，并把轨迹保存到 `test_recordings/`。
- `test.py`
  - 早期测试脚本（注意它 import 的类名不一定与当前版本一致）。
- `setup.py`
  - 打包用（如果你希望把 `custom_env` 当独立 pip 包安装）。
- `AirCombat_demo_fp.so` / `AirCombat_demo.so`
  - C++ 仿真 Python 扩展（在 Windows 上通常是 `.pyd`，这里是 `.so`，说明可能来自类 Linux/WSL 构建或拷贝）。

---

## 2. 关键调用链（从 HARL 到仿真）

### 2.1 HARL 如何创建环境

HARL 训练时通常通过 `harl/utils/envs_tools.py` 创建训练/评估环境：

- 当配置里 `env_name == "uav"`：
  - `make_train_env()` / `make_eval_env()` 会 `from harl.envs.custom_env.env import HARLUAVEnv`
  - 然后 `env = HARLUAVEnv(env_args)`

这就是你要找的“HARL 的入口点”。要让 HARL 支持新的自定义环境，**最常见做法**就是在 `envs_tools.py` 加一个分支，并提供一个类似 `HARLUAVEnv` 的适配器。

### 2.2 HARLUAVEnv 做了什么（env.py）

`HARLUAVEnv` 主要责任：

1. 实例化 PettingZoo 环境：
   - 当前是 `PettingZooUAVCombatEnv_FP`。
2. 统一 HARL 所需的数据结构：
   - 把 PettingZoo 的 dict（按 agent 名称索引）转换成 HARL 常用的 list（按 agent 顺序）。
3. 构造 `share_observation_space`（全局 state 维度）：
   - 通过 `env.get_state_size()` 获取维度。

接口约定（非常重要）：

- `reset()` -> `(local_obs, global_state, avail_actions)`
  - `local_obs`: `List[np.ndarray]`，长度 `n_agents`
  - `global_state`: `List[np.ndarray]`，长度 `n_agents`，通常每个 agent 都拿到相同的全局 state
  - `avail_actions`: 连续动作这里返回 `None`
- `step(actions)` -> `(local_obs, global_state, rewards, dones, infos, avail_actions)`
  - `rewards` 在 HARL 里常见形状是 `List[List[float]]`（每个 agent 一个标量 reward，再外套一层 list）。

### 2.3 PettingZooUAVCombatEnv_FP 做了什么（env_fp.py）

`PettingZooUAVCombatEnv_FP(ParallelEnv)` 是核心“环境逻辑层”。

它调用底层仿真扩展模块：

- `AirCombat_demo.CEnvInit(is_saved)`：初始化场景并返回红方两架机的原始状态结构体。
- `AirCombat_demo.step(...)`：推进仿真。
- `AirCombat_demo.get_result()`：获取胜负结果（非 0 表示终局）。
- `AirCombat_demo.GetGlobalState()`：从 C++ 拿全局态。

同时它还负责：

- **观测空间与动作空间**：
  - `observation_space(agent)`：Box��维度来自 `extern_fp.ObservationProcessor.dimension`
  - `action_space(agent)`：Box(3,) 连续控制 `[heading, altitude, speed]`，范围 [-1,1]
- **动作反归一化**：`_unnormalize_actions()` 把 [-1,1] 还原成仿真需要的物理量
- **奖励**：
  - 本地 shaping：`RewardCalculator.action_reward(...)`
  - 团队 outcome：根据 `get_result()` 叠加 `team_outcome`（当前用较小的 +10/-10/-20 缩放，避免终局 reward spike）
- **终止/截断**：
  - `terminations[a] = not alive`（单机坠毁）
  - 但如果 `episode_done`（胜负已分），会把所有 agent 设为 `True`（同步终止）
  - 超过 `episode_limit` 则 `truncations=True`
- **数据记录**：`record_states=True` 时保存单步状态与全局态到 CSV

---

## 3. 一次 step 的数据流（最值得精读的部分）

以 `PettingZooUAVCombatEnv_FP.step()` 为主线：

1. **读取动作（dict）**
   - 输入 `actions: Dict[str, np.ndarray]`
   - 缺失动作会用默认 0.0（相当于中性控制）

2. **反归一化**
   - `heading = (h + 1) * 180`：[-1,1] -> [0,360]
   - `altitude = 7000 + a * 3000`
   - `speed = 300 + (s + 1) * 75`

3. **动作跳帧推进仿真**
   - 循环 `for i in range(20)` 调用 C++ `step`，直到 `get_result()!=0` 或跑满

4. **处理原始状态 -> 观测向量**
   - `ObservationProcessor.process(raw_state)` 产出 `np.ndarray`

5. **奖励计算**
   - per-agent action reward + team outcome

6. **终止判断**
   - agent 是否 crash
   - episode 是否胜负已分
   - episode_limit 是否触发 truncation

7. **健壮性处理**
   - 若观测出现 NaN/Inf，会替换成安全值并强制终止（避免训练炸掉）

8. **更新 active agent 列表**
   - `self.agents = [a for a in possible_agents if not terminations[a]]`
   - 这是 PettingZoo 语义：下一步只会给存活 agent 传动作。

---

## 4. 你应该怎么学这份代码（推荐路线）

### 4.1 第一步：先跑起来（最小闭环）

推荐先看并运行 `test_env_fp.py`，它绕开 HARL 训练管线，直接验证：

- C++ 扩展能否 import
- `reset/step` 是否返回符合 PettingZoo ParallelEnv 规范的结构
- CSV 记录是否正常输出

### 4.2 第二步：从“接口”倒推实现

按这个顺序读，会更省时间：

1. `harl/utils/envs_tools.py` 中 `env_name == "uav"` 分支
2. `env.py` 中 `HARLUAVEnv.reset/step`（理解 HARL 希望拿到什么数据）
3. `env_fp.py` 中 `PettingZooUAVCombatEnv_FP.reset/step/state/get_state_size`
4. `extern_fp.py` 中：
   - `ObservationProcessor.dimension`（先搞清楚向量维度是什么）
   - `ObservationProcessor.process`（再理解每一维的含义/归一化）
   - `RewardCalculator`（理解 shaping、team outcome 以及稳定性设计）
5. 最后再去看 C++ 扩展暴露的 API（如果需要深入仿真）

### 4.3 第三步：自己画“张量形状表”

建议你做一个表格（可以打印出来贴到代码旁）：

- 每个 agent 的 obs shape
- global state shape
- action shape
- reward shape（HARL 外层 list 包装后是什么）

这样改代码时不容易把训练管线搞崩。

---

## 5. 常见坑与排查

### 5.1 Windows / `.so` 扩展导入问题

当前目录有 `AirCombat_demo_fp.so` / `AirCombat_demo.so`。

- 在 Windows 原生 Python 下，扩展模块通常是 `.pyd`。
- 如果你遇到 `ImportError: cannot import name 'AirCombat_demo_fp'`，优先确认：
  1. 你是否在 WSL/类 Linux 环境运行
  2. Python 版本/架构是否匹配（cp38/cp39 + x64）
  3. 动态库依赖是否齐全

### 5.2 “死亡观测”怎么处理

`ObservationProcessor.process()` 对死亡的 agent 并不是简单全 0：它会把部分量冻结为“上一帧有效值”，同时把 `is_alive` 置 0，并将其它信息置为中性。

这样做的目的：

- 队友仍能从全局态/共享信息推断战场态势
- 避免观测突变导致训练不稳定

### 5.3 同步终止 vs 异步终止

`env_fp.py` 里既有单机 crash 的 `terminations[a]=True`，也有胜负已分时“全员终止”。

这会影响：

- replay buffer 里最后几步怎么对齐
- team-based reward 分配是否合理

如果你要做严格的异步终止（一个 agent 死亡就从 episode 中移除并立即 done），需要同时调整：

- `self.agents` 的维护
- `HARLUAVEnv` 的 list 化逻辑
- 训练算法是否支持异步 done（很多实现默认同步）

---

## 6. 如何仿写一个类似的自定义环境项目（可照着做）

下面给一个“最小可复用模板”，目标是：你可以把它复制成 `harl/envs/my_env/`，并很快接入 HARL 训练。

### 6.1 设计一个小合同（Contract）

先明确 4 件事：

1. **agents 列表**：固定命名还是动态？（建议先固定，如 `agent_0 ... agent_{N-1}`）
2. **动作空间**：离散还是连续？每维含义？
3. **局部观测**：每个 agent 能看到哪些量？维度是多少？如何归一化？
4. **全局状态**：给 centralized critic 的 state 是什么？维度是多少？

只要这 4 点不变，训练管线就稳定。

### 6.2 建议的目录骨架

建议新环境目录结构如下：

- `harl/envs/my_env/`
  - `__init__.py`（可选：gymnasium 注册）
  - `env.py`（HARL 适配器：`HARLMyEnv`）
  - `env_pz.py`（PettingZoo `ParallelEnv`：`PettingZooMyEnv`）
  - `processors.py`（ObservationProcessor / GlobalStateProcessor）
  - `rewards.py`（RewardCalculator）
  - `tests/`（或简单放 `test_env.py`）
  - `README.md`（环境说明、接口、shape 表）

### 6.3 接入 HARL：改哪里

在 `harl/utils/envs_tools.py` 增加一个分支：

- 训练：`make_train_env()`
- 评估：`make_eval_env()`
- 渲染：`make_render_env()`（如果需要）
- 以及 `harl/envs/__init__.py` 里 `LOGGER_REGISTRY` 加 logger

参考本项目：`env_name == "uav"` 的实现。

### 6.4 推荐按“先通再优雅”的实现步骤

1. **先写 PettingZoo ParallelEnv**（最小版）
   - 只实现 `possible_agents / agents / reset / step / observation_space / action_space`
   - 先用随机 dynamics（或简化仿真）也行，关键是 API 先通
2. **再写 HARL 适配器 `HARLMyEnv`**
   - 把 dict -> list，并实现 `share_observation_space`
3. **加全局 state**
   - 增加 `get_state_size()` 与 `state()`
4. **加 reward shaping 与终止逻辑**
   - 先实现最简单的 sparse reward（赢 +1 输 -1）
5. **加日志与测试脚本**
   - 至少要有一个 `python test_env.py` 能跑 1 个 episode
6. **最后做特征工程和性能优化**

---

## 7. 最小自测（写新环境时强烈建议保留）

你可以复用这里的思路写一个 smoke test：

- import 环境
- reset
- 随机动作跑 10~100 步
- 检查：obs 全是 finite、reward/done 形状正确、不 crash

本目录已有 `test_env_fp.py`，你也可以把它作为你新环境的模板。

---

## 8. 速查：本环境的“形状/语义”摘要

- Agents：`["red_1", "red_2"]`
- Action：连续 `Box(shape=(3,), low=-1, high=1)`，语义 `[heading, altitude, speed]`
- Obs：连续 `Box(shape=(observation_dimension,), ...)`，由 `ObservationProcessor.dimension` 决定
- Global state：`GlobalStateProcessor.process(GetGlobalState())` 的结果；`get_state_size()` 给出维度
- Episode limit：默认 `500`

---

## 9. 下一步可以怎么改（低风险改进建议）

- 给 `env.py` 的 `seed()` 补齐实现（把 seed 透传到 `reset(seed=...)` 或 C++ 仿真）
- 给 `env_fp.py` 增加 `render_mode` 语义（当前 render 为空）
- 把 `test.py` 里已过期的 import/class 名称更新为当前版本，避免误导

如果你希望我顺手把这些“低风险改进”也改好并加上自动化测试（pytest），我也可以直接在仓库里落地。
