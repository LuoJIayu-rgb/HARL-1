# HARL 工程目录结构说明

本文档详细介绍了 HARL (Heterogeneous-Agent Reinforcement Learning) 工程的目录结构及其各部分的作用。

## 根目录

- **`README.md`**: 项目的主说明文档，包含项目介绍、安装指南、算法列表和引用信息。
- **`setup.py`**: Python 包安装脚本，用于将 `harl` 安装为 Python 包。
- **`assets/`**: 存放 `README.md` 中使用的图片资源（如 logo、架构图等）。
- **`examples/`**: 包含示例运行脚本。
  - `train.py`: 通用的训练入口脚本。
  - `train.sh`: 启动训练的 Shell 脚本示例。

## `harl/` (核心代码库)

这是项目的核心源代码目录，包含了所有的算法实现、环境接口和训练逻辑。

### `harl/algorithms/` (算法实现)
存放各种强化学习算法的具体实现。
- **`actors/`**: 存放 Actor (策略) 相关的实现代码。
  - 包含 `haa2c`, `happo`, `hatrpo`, `mappo` 等算法的 Actor 实现。
- **`critics/`**: 存放 Critic (价值函数) 相关的实现代码。

### `harl/common/` (通用组件)
存放跨算法使用的通用工具和组件。
- `buffers/`: 经验回放池 (Replay Buffer) 的实现，用于存储采样数据。
- `base_logger.py`: 日志记录工具。
- `valuenorm.py`: 价值函数归一化工具。

### `harl/configs/` (默认配置)
存放算法和环境的默认配置文件。
- **`algos_cfgs/`**: 各种算法（如 HAPPO, MAPPO）的默认超参数配置。
- **`envs_cfgs/`**: 各种环境（如 SMAC, MAMuJoCo）的默认配置。

### `harl/envs/` (环境接口)
存放不同仿真环境的接口封装 (Wrappers)，用于统一环境交互接口。
- `dexhands/`: Bi-DexterousHands 环境接口。
- `football/`: Google Research Football 环境接口。
- `gym/`: OpenAI Gym 环境接口。
- `mamujoco/`: Multi-Agent MuJoCo 环境接口。
- `pettingzoo_mpe/`: PettingZoo MPE 环境接口。
- `smac/`: StarCraft Multi-Agent Challenge (SMAC) 环境接口。
- `smacv2/`: SMACv2 环境接口。
- `lag/`: Light Aircraft Game 环境接口。

### `harl/models/` (神经网络模型)
定义算法中使用的神经网络结构。
- `base/`: 基础网络层定义。
- `policy_models/`: 策略网络 (Policy Network) 模型结构。
- `value_function_models/`: 价值网络 (Value Function Network) 模型结构。

### `harl/runners/` (运行器)
负责管理训练流程的 Runner 类，连接环境、算法和数据流。
- `on_policy_ha_runner.py`: 异构智能体 (Heterogeneous Agent) 的 On-Policy 算法运行器。
- `off_policy_ha_runner.py`: 异构智能体的 Off-Policy 算法运行器。
- `on_policy_ma_runner.py`: 多智能体 (Multi-Agent, 参数共享) 的 On-Policy 算法运行器。
- `off_policy_ma_runner.py`: 多智能体的 Off-Policy 算法运行器。

### `harl/utils/` (工具函数)
存放各种辅助工具函数。
- `configs_tools.py`: 配置加载与处理工具。
- `envs_tools.py`: 环境相关工具。
- `models_tools.py`: 模型相关工具。
- `trans_tools.py`: 数据转换工具。

## `tuned_configs/` (调优配置)

存放针对特定环境和场景经过调优的配置文件（通常是 YAML 或 JSON 格式）。这些配置可以直接用于复现论文结果。

- **`dexhands/`**: Bi-DexterousHands 环境的调优配置。
- **`football/`**: Google Research Football 环境的调优配置。
- **`mamujoco/`**: Multi-Agent MuJoCo 环境的调优配置。
- **`pettingzoo_mpe/`**: MPE 环境的调优配置。
- **`smac/`**: SMAC 环境的调优配置。
- **`smacv2/`**: SMACv2 环境的调优配置。

每个环境文件夹下通常包含具体的场景文件夹（如 `smac/3s5z/`），其中包含该场景下的算法配置文件。

训练命令
'''
python train.py --algo happo --env uav --scenario uav_combat_v1 --n_rollout_threads
'''

测试命令
'''
python train.py --algo happo --env uav --scenario uav_combat_v1 --use_render True --model_dir /home/admin123/users/lc/HARL/examples/results/uav/uav_combat_v1/happo/installtest/seed-00001-2026-01-02-10-56-32/models
'''