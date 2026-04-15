<div align="center">
  <img src="./assets/harl_logo.jpg" width="300px" height="auto"/>
</div>

<h1 align="center"> 异构智能体强化学习 (Heterogeneous-Agent Reinforcement Learning) </h1>

本仓库包含 **异构智能体强化学习 (HARL)** 算法的 **官方实现**，包括基于 PyTorch 的 **HAPPO**、**HATRPO**、**HAA2C**、**HADDPG**、**HATD3**、**HAD3QN** 和 **HASAC**。***HARL 算法与 MAPPO 显著不同，它们通常适用于异构智能体，并有严格的理论支持，通常能取得更优越的性能。*** 本仓库允许研究人员和从业者轻松地在七个具有挑战性的基准测试中复现我们的结果，或将 HARL 算法应用于其预期的应用程序。

## 概览

HARL 算法是我们针对一般 *异构智能体* 设置实现有效多智能体协作的新颖解决方案，不依赖于限制性的 *参数共享* 技巧。

### 主要特性

- HARL 算法通过采用 *顺序更新机制 (sequential update scheme)* 来实现协调的智能体更新，这与 MAPPO 和 MADDPG 使用的 *同步更新机制 (simultaneous update scheme)* 不同。
- HARL 算法享有 **单调改进** 和 **收敛到均衡** 的理论保证，确保其在促进智能体之间合作行为方面的有效性。
- 分别以 **HAPPO** 和 **HASAC** 为代表的 On-policy 和 Off-policy HARL 算法，在广泛的基准测试中均表现出优越的性能。

下图是 *顺序更新机制* 的示意图：
<div align="center">
  <img src="./assets/maad_sus_8_20_have_white_background.jpg" width="100%"/>
</div>

更多详情，请参阅我们的 [HARL](https://jmlr.org/papers/v25/23-0488.html) (JMLR 2024) 和 [MEHARL](https://openreview.net/forum?id=tmqOhBC4a5) (ICLR 2024 spotlight) 论文。

## 安装

### 安装 HARL

```shell
conda create -n harl python=3.8
conda activate harl
# 手动安装 pytorch>=1.9.0 (CUDA>=11.0)
git clone https://github.com/PKU-MARL/HARL.git
cd HARL
pip install -e .
```

### 安装环境依赖

除了 HARL 算法，我们还实现了七个常用环境的接口（[SMAC](https://github.com/oxwhirl/smac)、[SMACv2](https://github.com/oxwhirl/smacv2)、[MAMuJoCo](https://github.com/schroederdewitt/multiagent_mujoco)、[MPE](https://pettingzoo.farama.org/environments/mpe/)、[Google Research Football](https://github.com/google-research/football)、[Bi-DexterousHands](https://github.com/PKU-MARL/DexterousHands)、[Light Aircraft Game](https://github.com/liuqh16/CloseAirCombat)），它们可以直接使用。（我们也实现了 [Gym](https://www.gymlibrary.dev/) 的接口。Gym 是单智能体环境，可以看作是多智能体环境的一个特例。包含它主要是为了参考。）您可以选择安装您想要使用的环境的依赖项。**安装后，请按照 ["解决依赖"](#解决依赖) 部分中的步骤操作。**

**安装 Bi-DexterousHands 的依赖**

Bi-DexterousHands 依赖于 IsaacGym。必须满足 IsaacGym 的硬件要求。要安装 IsaacGym，请从 [其官方网站](https://developer.nvidia.com/isaac-gym/download) 下载 IsaacGym Preview 4 版本。然后在它的 `python` 文件夹下运行 `pip install -e .`。

**安装 Light Aircraft Game**

[Light Aircraft Game](https://github.com/liuqh16/CloseAirCombat) (LAG) 是最近开发的用于红蓝飞机对抗的合作竞争环境，提供各种设置，如单机控制、1v1 和 2v2 场景。在多智能体场景的背景下，LAG 目前仅支持 2v2 设置的自我博弈 (self-play)。为了解决这个限制，我们引入了新颖的合作非武器和发射导弹任务，其中两个智能体协作对抗由内置 AI 控制的两个对手。在非武器任务中，智能体被训练飞向对手的尾部，同时保持适当的距离。在发射导弹任务中，智能体学习躲避对手的导弹并发射自己的导弹摧毁对手。

要安装 LAG，请运行以下命令：
```shell
# 安装依赖
pip install torch pymap3d jsbsim==1.1.6 geographiclib gym==0.21.0 wandb icecream setproctitle
# 初始化子模块 (*JSBSim-Team/jsbsim*)
git submodule init
git submodule update
```

**安装 Google Research Football**

请按照 [官方说明](https://github.com/google-research/football) 安装 Google Research Football。

**安装 SMAC**

请按照 [官方说明](https://github.com/oxwhirl/smac) 安装 SMAC。我们在 Linux 上使用 StarCraft II 4.10 版本。

**安装 SMACv2**

请按照 [官方说明](https://github.com/oxwhirl/smacv2) 安装 SMACv2。

**安装 MPE**

```shell
pip install pettingzoo==1.22.2
pip install supersuit==3.7.0
```

**安装 Gym 套件 (除 MuJoCo 外)**

```shell
# 安装 gym
pip install gym
# 安装 classic control
pip install gym[classic_control]
# 安装 box2d
conda install -c anaconda swig
pip install gym[box2d]
# 安装 atari
pip install --upgrade pip setuptools wheel
pip install opencv-python
pip install atari-py
pip install gym[atari]
pip install autorom[accept-rom-license]
```

**安装 MuJoCo**

首先，按照 https://github.com/openai/mujoco-py、https://www.roboti.us/ 和 https://github.com/deepmind/mujoco 上的说明下载您需要的正确版本的 mujoco。

第二步，`mkdir ~/.mujoco`。

第三步，将 .tar.gz 或 .zip 移动到 `~/.mujoco`，并使用 `tar -zxvf` 或 `unzip` 解压。

第四步，将以下行添加到 `.bashrc`：

```shell
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:/home/<user>/.mujoco/<folder-name, e.g. mujoco210, mujoco-2.2.1>/bin
```

第五步，运行以下命令：

```shell
sudo apt install libosmesa6-dev libgl1-mesa-glx libglfw3
pip install mujoco
pip install gym[mujoco]
sudo apt-get update -y
sudo apt-get install -y patchelf
```

**安装 MAMuJoCo 的依赖**

首先按照上述说明安装 MuJoCo。然后运行以下命令。

```shell
pip install "mujoco-py>=2.1.2.14"
pip install "Jinja2>=3.0.3"
pip install "glfw>=2.5.1"
pip install "Cython>=0.29.28"
```

注意 [mujoco-py](https://github.com/openai/mujoco-py) 与 `mujoco210` 兼容（参见 [这里](https://github.com/openai/mujoco-py#install-mujoco)）。所以请确保下载 `mujoco210` 并将其解压到正确的位置。

### 解决依赖

完成上述安装后，运行以下命令以解决依赖关系。

```shell
pip install gym==0.21.0
pip install pyglet==1.5.0
pip install importlib-metadata==4.13.0
```

如果在使用 `pip install gym==0.21.0` 时遇到问题，请尝试使用以下命令：

```
conda install -c conda-forge gym=0.21.0
```

## 用法

### 在现有环境中训练

要在提供的环境中训练算法，用户可以根据需要修改 `harl/configs/algos_cfgs` 和 `harl/configs/envs_cfgs` 下相应算法和环境的 yaml 配置文件，进入 `examples` 文件夹，然后使用一行命令开始训练：`python train.py --algo <ALGO> --env <ENV> --exp_name <EXPERIMENT NAME>` 或 `python train.py --load_config <CONFIG FILE PATH> --exp_name <EXPERIMENT NAME>`，后者主要用于复现实验。我们在 `tuned_configs` 文件夹下提供了每个环境中算法的 **调优配置**。用户可以通过使用 `python train.py --load_config <TUNED CONFIG PATH> --exp_name <EXPERIMENT NAME>` 并将 `<TUNED CONFIG PATH>` 更改为其机器上调优配置文件的绝对路径来 **复现我们的结果**。

在训练期间，用户会在终端收到持续的日志反馈。

训练结束后，用户可以在生成的 `results` 文件夹下查看日志文件、tensorboard 输出、实验配置和保存的模型。此外，用户还可以通过在算法配置文件中设置 `use_render: True`, `model_dir: <path to trained models>`（对于 football 用户还需要在环境配置文件中设置 `render: True`），并再次使用与上述相同的训练命令来渲染训练好的模型。对于 SMAC 和 SMACv2，渲染以视频回放的形式自动保存到 `StarCraftII/Replays` 文件夹（更多详细信息可以在 [这里](https://github.com/oxwhirl/smac#saving-and-watching-starcraft-ii-replays) 找到）。

为了启用批量运行，我们允许用户在命令行中修改 yaml 配置。对于每个训练命令，用户在命令中指定与配置文件中名称相同的特殊参数。例如，如果您想在三个随机种子下在 SMAC 任务上运行 HAPPO。您可以自定义配置并将 `train.sh` 替换为以下命令：

```shell
for seed in $(seq 1 3)
do
	python train.py --algo happo --env smac --exp_name test --seed $seed
done
```

### 应用于新环境

如果您想应用 HA 系列算法来解决新任务，您需要实现环境接口，参考提供的七个环境示例。最简单的接口可能如下所示：

```python
class Env:
    def __init__(self, args):
        self.env = ...
        self.n_agents = ...
        self.share_observation_space = ...
        self.observation_space = ...
        self.action_space = ...

    def step(self, actions):
        return obs, state, rewards, dones, info, available_actions

    def reset(self):
        return obs, state, available_actions

    def seed(self, seed):
        pass

    def render(self):
        pass

    def close(self):
        self.env.close()
```

接口的目的是 *隐藏环境特定的细节并暴露统一的交互协议，以便其他模块可以统一处理数据*。

您可能还希望在训练期间产生持续的日志输出。如果您打算使用 on-policy 算法，您需要为您的环境实现一个 logger。最简单的 logger 可以继承自 `harl/common/base_logger.py` 中的 `BaseLogger` 并实现 `get_task_name` 函数。更定制化的日志需求可以通过扩展或覆盖更多函数来实现。我们建议参考每个环境目录中现有的 logger 以了解它是如何编写的。如果使用 off-policy 算法，您可以直接通过修改 off-policy runner 代码来定制日志记录。最后，请注册 logger（如果有），添加 yaml 配置文件，并将必要的代码添加到 `examples/train.py`、`harl/utils/configs_tool.py` 和 `harl/utils/envs_tool.py`。同样，遵循现有的七个环境示例将很方便。

完成这些步骤后，您可以像上面一样立即应用算法。

### 算法适用范围

|        | 连续动作空间 | 离散动作空间 | 多离散动作空间 |
| :----: | :---------------------: | :-------------------: | :-------------------------: |
| HAPPO  |            √            |           √           |              √              |
| HATRPO |            √            |           √           |                             |
| HAA2C  |            √            |           √           |              √              |
| HADDPG |            √            |                       |                             |
| HATD3  |            √            |                       |                             |
| HAD3QN |                         |           √           |                             |
| HASAC  |            √            |           √           |              √              |
| MAPPO  |            √            |           √           |              √              |
| MADDPG |            √            |                       |                             |
| MATD3  |            √            |                       |                             |

## 协作 MARL 基准测试的性能

### MPE

<div align="center">
  <img src="./assets/mpe_learning_curve.jpg" width="100%"/>
</div>

### MAMuJoCo

HAPPO、HADDPG 和 HATD3 优于 MAPPO、MADDPG 和 MATD3；HAPPO 和 HATD3 是异构智能体协作任务中最有效的方法。

<div align="center">
  <img src="./assets/mamujoco_on_policy_learning_curve.jpg" width="100%"/>
</div>

<div align="center">
  <img src="./assets/mamujoco_off_policy_learning_curve.jpg" width="100%"/>
</div>
<div align="center">
  <img src="./assets/Humanoid-v2_17x1_learning_curve.jpg" width="40%"/>
</div>

### SMAC & SMACv2

HAPPO 和 HATRPO 在 SMAC 和 SMACv2 中与 MAPPO 和 QMIX 相当或更好，证明了它们在大多数同构智能体设置中的能力。

<div align="center">
  <img src="./assets/smac-winrates.png" width="100%"/>
</div>

<div align="center">
  <img src="./assets/smac_learning_curve.jpg" width="100%"/>
</div>

### GRF

HAPPO 在 GRF 上始终优于 MAPPO 和 QMIX，并且随着智能体数量和异构性的增加，性能差距也在增加。

<div align="center">
  <img src="./assets/grf-scorerates.png" width="50%"/>
</div>
<div align="center">
  <img src="./assets/football_learning_curve.jpg" width="100%"/>
</div>

### Bi-DexterousHands

HAPPO 始终优于 MAPPO，也优于单智能体基线 PPO，同时也显示出较小的方差。

<div align="center">
  <img src="./assets/dexhands_learning_curve.jpg" width="100%"/>
</div>

*HASAC 的实验结果可以在 https://sites.google.com/view/meharl 找到*

## 引用

本仓库隶属于 [北京大学](https://www.pku.edu.cn//) 和 [北京通用人工智能研究院 (BIGAI)](https://www.bigai.ai/)。如果您发现我们的论文或本仓库对您的研究或项目有帮助，请考虑使用以下 BibTeX 引用我们的作品：

```tex
@article{JMLR:v25:23-0488,
  author  = {Yifan Zhong and Jakub Grudzien Kuba and Xidong Feng and Siyi Hu and Jiaming Ji and Yaodong Yang},
  title   = {Heterogeneous-Agent Reinforcement Learning},
  journal = {Journal of Machine Learning Research},
  year    = {2024},
  volume  = {25},
  number  = {32},
  pages   = {1--67},
  url     = {http://jmlr.org/papers/v25/23-0488.html}
}
```

```tex
@inproceedings{
liu2024maximum,
title={Maximum Entropy Heterogeneous-Agent Reinforcement Learning},
author={Jiarong Liu and Yifan Zhong and Siyi Hu and Haobo Fu and QIANG FU and Xiaojun Chang and Yaodong Yang},
booktitle={The Twelfth International Conference on Learning Representations},
year={2024},
url={https://openreview.net/forum?id=tmqOhBC4a5}
}
```
