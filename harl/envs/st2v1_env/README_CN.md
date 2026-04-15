# ST2V1 环境说明（从 C++ 到 Python 到 HARL）

本文档面向 `st2v1` 环境，介绍底层 C++ 仿真、pybind 模块、Python 封装、HARL 训练链路，以及 `.pyd/.so` 生成与训练/测试命令。

## 1. 整体分层与数据流

`state-transition 6v6` C++ 仿真内核 -> `AirCombat_demo_st2v1_fp` pybind 模块 -> PettingZoo 并行环境 (`env_fp.py`) -> HARL 统一环境接口 (`env.py`) -> Runner/算法 (`examples/train.py`)

每一步职责：

1. C++ 内核负责动力学、雷达、导弹与战果判定。
2. pybind 负责把 C++ 接口导出为 Python 可调用函数。
3. PettingZoo 封装负责动作归一化/反归一化、奖励和终止逻辑。
4. HARL 适配层把 PettingZoo 输出转换为 HARL Runner 需要的 `(obs, state, rewards, dones, info, avail_actions)`。

---

## 2. 关键目录与文件

### 2.1 底层 C++ 与构建

- `state-transition 6v6/CMakeLists.txt`：pybind 模块构建入口。
- `state-transition 6v6/Source/demo/AirCombat_demo_st2v1_fp.cpp`：2v1 场景 + Python 导出接口。
- `state-transition 6v6/Source/FlyTac`：飞行器与导弹动力学。
- `state-transition 6v6/Source/Sensor`：雷达/传感器。
- `state-transition 6v6/Source/CombatSimulation`：战场主循环。
- `state-transition 6v6/Source/Tools`：坐标/控制/战术工具。

### 2.2 Python 环境封装

- `harl/envs/st2v1_env/env_fp.py`：PettingZoo `ParallelEnv`。
- `harl/envs/st2v1_env/env.py`：HARL 统一接口适配器 `HARLST2V1Env`。
- `harl/envs/st2v1_env/test_env_fp.py`：环境冒烟测试。
- `harl/envs/st2v1_env/uav_logger.py`：训练日志任务名适配。

### 2.3 HARL 接入点

- `examples/train.py`：统一训练入口（`--env st2v1`）。
- `harl/utils/envs_tools.py`：`st2v1` 的 train/eval/render 环境构造。
- `harl/configs/envs_cfgs/st2v1.yaml`：环境默认参数。
- `harl/envs/__init__.py`：`st2v1` logger 注册。

---

## 3. C++ 导出接口与语义

在 `AirCombat_demo_st2v1_fp.cpp` 的 `PYBIND11_MODULE(AirCombat_demo_st2v1_fp, m)` 中导出：

- `CEnvInit(record_file=False, record_path="")`：初始化 2 红 1 蓝，返回 `red_1` 与 `red_2` 初始观测；开启录制时可指定 `.acmi` 路径。
- `step(h1, a1, s1, h2, a2, s2)`：输入两架红机的航向/高度/速度（物理量），推进仿真，返回两架红机观测。
- `get_result()`：战果码。
- `GetGlobalStateArray()`：全局状态向量。
- `get_obs_size()`：单智能体观测维度。
- `get_state_size()`：全局状态维度。
- `close_env()`：显式关闭底层环境并释放 TacView/ACMI 资源（环境 `close()` 会调用）。

战果码（由 C++ 判定，Python 奖励使用）：

- `1`：红方胜。
- `-1`：红方败。
- `-2`：同归于尽。
- `-3`：超时（战斗时间超过阈值）。
- `0`：战斗继续。

---

## 4. Python 封装细节

### 4.1 PettingZoo 层（`env_fp.py`）

- 智能体：`["red_1", "red_2"]`。
- 动作空间：每个智能体 `Box(-1, 1, shape=(3,))`。
- 动作反归一化（传给 C++）：
  - heading: `[-1,1] -> [0,360]`
  - altitude: `[-1,1] -> [3000,12000]`
  - tas: `[-1,1] -> [220,420]`
- `action_repeat`：同一动作连续推进若干底层步（默认 20）。
- 奖励：由“团队终局奖励 + 个体稠密塑形奖励”组成（详见下方 4.1.1）。
- 截止：`result_code != 0` 终止；达到 `episode_limit` 截断。

#### 4.1.1 奖励函数详细说明（与当前 `env_fp.py` 一致）

每个智能体的单步奖励为：

`reward(agent) = team_outcome(result_code) + shaped_reward(agent, obs)`

其中两架红机共享同一个 `team_outcome`，但 `shaped_reward` 按各自观测分别计算。

1) 团队终局奖励（`_team_outcome`）

- `result_code == 1`（红方胜）：`+10.0`
- `result_code == -1`（红方败）：`-10.0`
- `result_code == -3`（超时）：`-20.0`
- 其他（含 `0` 继续战斗、`-2` 同归于尽）：`0.0`

2) 个体塑形奖励（`_agent_shaped_reward`）

奖励用到的观测字段：

- `obs[0]`：本机是否存活（`>0.5` 视为存活）
- `obs[8]`：本机剩余导弹数
- `obs[11]`：目标距离（米）
- `obs[12]`：目标方位角（度，奖励中使用绝对值）
- `obs[16]`：告警计数（用于近似衡量威胁）

具体规则：

- **死亡惩罚（一次性）**：本机首次判定死亡时给 `-10.0`，后续步不重复扣分。
- **距离区间奖励**：若 `20000 < target_dist < 70000`，给 `+0.10`。
- **逼近趋势奖励**（需要历史距离）：
  - 当前距离比上一步更小：`+0.05`
  - 否则：`-0.02`
- **方位奖励**：
  - `abs(target_bearing) < 30`：`+0.10`
  - `abs(target_bearing) > 90`：`-0.05`
- **发射事件奖励**：若导弹数下降（`missile_cnt < prev_missile_cnt` 且上一时刻导弹数 `>0`），给 `+5.0`。
- **告警改善奖励**：若告警计数下降（`warn_cnt < prev_warn_cnt`），给 `+2.0`。

3) 历史量更新与边界行为

- `_prev_target_dist` 只在 `target_dist > 0` 时更新；若当前距离不可用（`<=0`），会保留上次有效值。
- `_prev_warn_cnt`、`_prev_missile_cnt` 每步更新。
- 首个 step 因缺少历史量，不会触发“距离变好/变差”与“导弹减少”等依赖前一时刻的奖励。

4) 与终止/截断的关系

- `result_code != 0` 时 `terminated=True`。
- 当 `step_count >= episode_limit` 且尚未终局时 `truncated=True`。
- `action_repeat` 会在一个 RL step 内推进多个底层仿真步，直到重复次数耗尽或中途出现终局；该 RL step 仍只返回一次聚合后的奖励。

### 4.2 HARL 适配层（`env.py`）

- 把字典式观测/奖励转成 HARL runner 期望的列表格式。
- `share_observation_space` 使用全局状态维度构造。
- `get_avail_actions()` 当前返回 `None`（连续动作环境常见做法）。

---

## 5. 生成 `.pyd/.so` 的构建指令

> 目标模块名：`AirCombat_demo_st2v1_fp`
>
> CMake 已配置输出目录为：`harl/envs/st2v1_env`

### 5.1 依赖准备（通用）

```powershell
python -m pip install pybind11 cmake
```

### 5.2 Windows（生成 `.pyd`）

```powershell
Set-Location "D:\HARL-1\state-transition 6v6"
cmake -S . -B build_win -G "Visual Studio 17 2022" -A x64 -DPython3_EXECUTABLE="D:/conda_envs/harl/python.exe"
cmake --build build_win --config Release --target AirCombat_demo_st2v1_fp
```

构建完成后，检查：

- `harl/envs/st2v1_env/AirCombat_demo_st2v1_fp*.pyd`

并放置运行时 DLL（首次构建后做一次即可）：

```powershell
Copy-Item "D:\HARL-1\state-transition 6v6\Source\libs\wguazj.dll" "D:\HARL-1\harl\envs\st2v1_env\" -Force
```

### 5.3 Linux（生成 `.so`）

```bash
repo="$HOME/yule/HARL-1"
st_dir="$repo/state-transition 6v6"

cmake -S "$st_dir" -B "$st_dir/build_linux" -DCMAKE_BUILD_TYPE=Release
cmake --build "$st_dir/build_linux" -j"$(nproc)" --target AirCombat_demo_st2v1_fp
```

构建完成后，检查：

- `harl/envs/st2v1_env/AirCombat_demo_st2v1_fp*.so`

### 5.4 导入验证

```powershell
python -c "import harl.envs.st2v1_env.AirCombat_demo_st2v1_fp as m; print(m.get_obs_size(), m.get_state_size())"
```

---

## 6. 训练与测试命令（按 HARL 架构）

以下命令在仓库根目录执行（或先 `cd examples` 后把路径改成 `train.py`）。

### 6.1 基础训练

```powershell
python examples/train.py --algo happo --env st2v1 --exp_name st2v1_happo_baseline --record_file False
```

Windows 本地稳定训练（CPU，单线程、关闭评估）示例：

```powershell
Set-Location "D:\HARL-1"
python examples/train.py --algo happo --env st2v1 --exp_name st2v1_cpu_stable --cuda False --n_rollout_threads 1 --use_eval False --torch_threads 1 --num_env_steps 7e6 --episode_length 200 --log_interval 1 --record_file False
```

Linux 服务器多线程 GPU 训练示例：

```bash
cd "$HOME/yule/HARL-1"
python examples/train.py --algo happo --env st2v1 --exp_name st2v1_gpu_mt --cuda True --n_rollout_threads 8 --use_eval False --torch_threads 8 --num_env_steps 1e7 --episode_length 200 --log_interval 1 --record_file False
```

查看 TensorBoard（训练过程推荐）：

```powershell
tensorboard --logdir results/st2v1/uav_st2v1/happo/st2v1_cpu_stable/seed-00001-2026-03-29-11-00-47/logs
```

可选：覆盖默认配置（示例）

```powershell
python examples/train.py --algo happo --env st2v1 --exp_name st2v1_debug --n_rollout_threads 1 --num_env_steps 10000000 --episode_length 200 --record_file False
```

默认环境参数来自：`harl/configs/envs_cfgs/st2v1.yaml`。

### 6.2 冒烟测试（只测环境联通）

```powershell
python -m harl.envs.st2v1_env.test_env_fp
```

用于快速确认：

1. `.pyd/.so` 可加载；
2. `reset/step/state` 交互正常；
3. 奖励和终止标志返回正常。

### 6.3 训练后评估与 TacView 回放输出

HARL 的“评估/回放”推荐使用 `--load_config + --model_dir + --use_render True`。下面给出真实示例路径（可直接复制）：

```powershell
python examples/train.py --load_config "results/st2v1/uav_st2v1/happo/st2v1_cpu_stable/seed-00001-2026-03-29-01-34-29/config.json" --exp_name st2v1_eval --use_render True --model_dir "results/st2v1/uav_st2v1/happo/st2v1_cpu_stable/seed-00001-2026-03-29-01-34-29/models"
```

这条命令的功能：加载已训练模型做评估（render 流程），**不额外输出 TacView `.acmi` 文件**。

评估并输出 TacView `.acmi`（仅评估阶段录制）示例：

```powershell
Set-Location "D:\HARL-1"
$runDir = "results/st2v1/uav_st2v1/happo/st2v1_cpu_stable/seed-00001-2026-03-29-10-17-01"
python examples/train.py --load_config "$runDir\config.json" --exp_name st2v1_eval_tacview --use_render True --model_dir "$runDir\models" --record_file True --record_dir "refine_record/st2v1" --record_prefix "st2v1_eval"
```

这条命令的功能：在评估的同时开启 TacView 录制，按 `record_dir/record_prefix` 输出 `.acmi` 文件。

说明：

- 训练阶段使用 `record_file=False`，仅保存 HARL 日志与 TensorBoard。
- 每次 `reset` 会生成一个新文件，命名格式：`<record_prefix>_YYYYMMDD_HHMMSS.acmi`。
- `record_dir` 支持相对路径（相对当前工作目录）和绝对路径。
- 评估过程中可在 `info["record_file"]` 字段看到当前回合的录制路径。

---

## 7. 常见问题排查

1. `ImportError: Cannot import AirCombat_demo_st2v1_fp`
   - 通常是未构建、构建到错误 Python 版本、或文件未落到 `harl/envs/st2v1_env`。
   - 如果刚改过 C++ 接口（如 `CEnvInit` 参数），务必重新构建 `.pyd/.so`。
2. 模块能导入但运行崩溃
   - 检查 C++ 依赖库是否齐全（Windows 下关注 `Source/libs` 与链接库）。
3. 训练速度慢
   - 先用 `--n_rollout_threads 1` 做功能验证，再逐步增加并行线程。
4. 想记录对抗过程
   - 建议仅在评估阶段设置 `record_file: True`，并可选设置 `record_dir`、`record_prefix`（可通过 YAML 或命令行覆盖）。

---

## 8. 最小工作流（推荐）

1. 先构建 `.pyd/.so`。
2. 执行导入验证 `python -c "import harl.envs.st2v1_env.AirCombat_demo_st2v1_fp as m; print(m.get_obs_size(), m.get_state_size())"`。
3. 运行 `python -m harl.envs.st2v1_env.test_env_fp` 做环境冒烟验证。
4. 运行 `python examples/train.py --algo happo --env st2v1 --exp_name st2v1_cpu_stable --cuda False --n_rollout_threads 1 --use_eval False --torch_threads 1 --num_env_steps 2000000 --episode_length 200 --log_interval 1 --record_file False` 正式训练。
5. 训练完成后运行 `python examples/train.py --load_config "results/st2v1/uav_st2v1/happo/st2v1_cpu_stable/seed-00001-2026-03-29-01-34-29/config.json" --exp_name st2v1_eval_tacview --use_render True --model_dir "results/st2v1/uav_st2v1/happo/st2v1_cpu_stable/seed-00001-2026-03-29-01-34-29/models" --record_file True --record_dir "refine_record/st2v1" --record_prefix "st2v1_eval"` 做模型评测与回放输出。
