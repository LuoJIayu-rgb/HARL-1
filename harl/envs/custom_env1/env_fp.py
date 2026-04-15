import functools
import numpy as np
import gymnasium as gym
from gymnasium import spaces
from pettingzoo import ParallelEnv
from pettingzoo.test import parallel_api_test
import csv
import os
from datetime import datetime
from gymnasium.spaces import Tuple,MultiDiscrete  # <-- 确保导入 Tuple

# 相对导入
from . import extern_fp as extern
from . import AirCombat_demo_fp as AirCombat_demo

class PettingZooUAVCombatEnv_FP(ParallelEnv):
    """
    A PettingZoo Parallel environment for 2v1 UAV combat.

    This environment wraps the AirCombat_demo C++ simulation backend and provides
    an interface compatible with multi-agent reinforcement learning libraries.
    Two agents, "red_1" and "red_2", are controlled.
    """
    metadata = {'render.modes': ['human'], "name": "uav_combat_v1"}

    def __init__(self, render_mode=None, record_states=False, record_dir="recordings", print_episode_result=False):
        super().__init__()
        
        # Define the agents
        self.possible_agents = ["red_1", "red_2"]
        self.agents = []        # 存活智能体列表

        # 添加一个字典来追踪每个智能体的存活状态
        self.agent_alive_status = {}

        # Helper classes for state and reward processing
        self.observation_processors = {
            agent: extern.ObservationProcessor(agent_id=i) for i, agent in enumerate(self.possible_agents)
        }

        # 1. 定义角色分配
        # red_1: 制导机 (负责接近、发射、脱离)
        # red_2: 攻击机 (负责中制导维持、视野保持)
        self.roles = {
            "red_1": "guidance",
            "red_2": "attack"
        }

        # 2. 初始化奖励计算器 (传入对应的角色)
        # 注意: extern.RewardCalculator 的 __init__ 现在需要接收 role 参数
        self.reward_calculator = {
            agent: extern.RewardCalculator(role=self.roles[agent]) 
            for agent in self.possible_agents
        }
        
        # 不再硬编码，而是从 state_processor 动态获取维度
        self.observation_dimension = self.observation_processors["red_1"].dimension

        # 使用新的 GlobalStateProcessor 处理全局状态
        self.global_state_processor = extern.GlobalStateProcessor()

        # 状态数据记录相关
        self.record_states = record_states
        self.record_dir = record_dir
        # 是否在每局终局时打印胜负信息（仅供测试/调试使用）
        self.print_episode_result = print_episode_result
        self.state_records = {agent: [] for agent in self.possible_agents}
        self.global_state_records = []  # 新增：全局状态记录
        self.episode_count = 0
        self.step_count = 0  # 添加步数计数器
        self.episode_limit = 500

        # 统计胜率相关
        self.total_episodes_eval = 0
        self.win_count_eval = 0
        
        # 创建记录目录
        if self.record_states:
            os.makedirs(self.record_dir, exist_ok=True)

    @functools.lru_cache(maxsize=None)
    def observation_space(self, agent):
        # Define the lower bounds for the 38-dimensional state vector.
        # Most are 0.0, while sin/cos components are -1.0.
        # 下界简化
        low_array = np.full(self.observation_dimension, -1.0, dtype=np.float32)

        # Upper bounds are all 1.0
        high_array = np.ones(self.observation_dimension , dtype=np.float32)
        
        return spaces.Box(
            low=low_array,
            high=high_array,
            shape=(self.observation_dimension ,),
            dtype=np.float32
        )

    @functools.lru_cache(maxsize=None)
    def action_space(self, agent):
        """
        为单个智能体返回连续动作空间。
        3个维度: [航向, 高度, 速度], 范围 [-1, 1]
        """
        return spaces.Box(low=-1.0, high=1.0, shape=(3,), dtype=np.float32)

    def reset(self, seed=None, options=None, is_saved=False):
        """
        Resets the environment to a starting state and returns initial observations.
        """
        # print(f"\n[DEBUG] Environment Reset Triggered! (Seed: {seed})")
        self.agents = self.possible_agents[:]
        self.step_count = 0
        # 全员存活
        self.agent_alive_status = {a: True for a in self.possible_agents}
        
        # self.reward_calculator.reset()  
        for reward in self.reward_calculator.values():
            reward.reset()
        
        # Initialize the C++ simulation environment
        red1_origin_state, red2_origin_state = AirCombat_demo.CEnvInit(is_saved)

        # Get normalized states for each agent
        for processor in self.observation_processors.values():
            processor.reset()
        red1_norm_state = self.observation_processors["red_1"].process(red1_origin_state)
        red2_norm_state = self.observation_processors["red_2"].process(red2_origin_state)

        # Create the observation dictionary for all agents
        observations = {
            "red_1": np.array(red1_norm_state, dtype=np.float32),
            "red_2": np.array(red2_norm_state, dtype=np.float32),
        }

        # ++++++++ 新增：在 reset 时获取并存储初始全局状态 ++++++++
        raw_global_state = AirCombat_demo.GetGlobalState()
        self._current_state = self.global_state_processor.process(raw_global_state)
        # +++++++++++++++++++++++++++++++++++++++++++++++++++++

        # Infos dictionary, required by the API
        infos = {agent: {} for agent in self.agents}

        # episode_reward
        self.cumulative_rewards = {agent: 0.0 for agent in self.possible_agents}

        # 初始化上一步的奖励分解（用于日志/CSV记录）
        self._last_reward_components = {
            agent: {"action_reward": 0.0, "shaping_reward": 0.0, "team_outcome": 0.0, "total_reward": 0.0}
            for agent in self.possible_agents
        }

        # 初始化状态记录
        if self.record_states:
            self.episode_count += 1
            self.step_count = 0  # 重置步数计数器
            self.state_records = {agent: [] for agent in self.possible_agents}
            self.global_state_records = []  # 重置全局状态记录
            self._record_state("red_1", red1_norm_state, -1, 0)
            self._record_state("red_2", red2_norm_state, -1, 0)
            # 记录初始全局状态
            self._record_global_state(self.step_count)

        return observations, infos

    def step(self, actions):
        """执行一步仿真，并返回包含所有智能体的完整字典。"""

        if not self.agents:
            # 如果没有活跃的智能体，根据PettingZoo API返回空字典
            return {}, {}, {}, {}, {}
        
        # --- 1. 动作处理 (连续动作) ---
        # actions: {agent_id: np.array([heading, altitude, speed])}
        def get_action_values(agent_name):
            act = actions.get(agent_name)
            if act is None:
                # 默认动作 (对应 0 度航向, 7000m 高度, 375km/h 速度)
                return 0.0, 0.0, 0.0
            # 确保是标量
            return float(act[0]), float(act[1]), float(act[2])

        h1_norm, a1_norm, s1_norm = get_action_values("red_1")
        h2_norm, a2_norm, s2_norm = get_action_values("red_2")

        heading_1, altitude_1, tas_1 = self._unnormalize_actions(h1_norm, a1_norm, s1_norm)
        heading_2, altitude_2, tas_2 = self._unnormalize_actions(h2_norm, a2_norm, s2_norm)

        # 打印实际传入仿真的动作
        # print(f"Step: {self.step_count} | Red1: H={heading_1:.2f}, A={altitude_1:.2f}, S={tas_1:.2f} | Red2: H={heading_2:.2f}, A={altitude_2:.2f}, S={tas_2:.2f}")

        # --- 2. 执行仿真 ---
        result = 0
        for i in range(20): # 动作跳帧
            red1_origin_state, red2_origin_state = AirCombat_demo.step(
                heading_1, altitude_1, tas_1, heading_2, altitude_2, tas_2
            )
            result = AirCombat_demo.get_result()

            if result != 0:
                break
        
        self.step_count += 1
        episode_done = (result != 0)
        
        # --- 3. 更新内部状态 ---
        self.agent_alive_status["red_1"] = not red1_origin_state.uavInput.mIsCrash
        self.agent_alive_status["red_2"] = not red2_origin_state.uavInput.mIsCrash

        # --- 4. 构建“完整”的返回字典 (包含所有 possible_agents) ---
        red1_norm_state = self.observation_processors["red_1"].process(red1_origin_state)
        red2_norm_state = self.observation_processors["red_2"].process(red2_origin_state)

        # Create the observation dictionary for all agents
        observations = {
            "red_1": np.array(red1_norm_state, dtype=np.float32),
            "red_2": np.array(red2_norm_state, dtype=np.float32),
        }

        # 1. 计算个人部分：分别计算 action_reward 与 shaping_reward
        action_r1 = self.reward_calculator["red_1"].action_reward(red1_origin_state)
        # shape_r1 = self.reward_calculator["red_1"].shaping_reward(red1_origin_state)
        r1_local = action_r1

        action_r2 = self.reward_calculator["red_2"].action_reward(red2_origin_state)
        # shape_r2 = self.reward_calculator["red_2"].shaping_reward(red2_origin_state)
        r2_local = action_r2

        # 2. 计算团队部分 (Win/Loss/Timeout)
        # 缩放终局奖励，避免过大的 episodic spike 干扰训练稳定性
        team_outcome = 0.0
        if result == 1:
            team_outcome = 10.0
        elif result == -1:
            team_outcome = -10.0
        elif result == -3:
            team_outcome = -20.0

        # 3. 组合为最终奖励
        rewards = {"red_1": r1_local + team_outcome, "red_2": r2_local + team_outcome}

        # 累计奖励统计
        for agent in self.possible_agents:
            self.cumulative_rewards[agent] += rewards.get(agent, 0.0)

        # 构建 Info (用于日志和调试)
        infos = {
            "red_1": {"action_reward": r1_local, "team_outcome": team_outcome},
            "red_2": {"action_reward": r2_local, "team_outcome": team_outcome}
        }

        # --- 5. 终止与截断判定 ---
        terminations = {a: not self.agent_alive_status[a] for a in self.possible_agents}
        truncations = {a: False for a in self.possible_agents}

        # 每个智能体均达到其终止条件后环境结束
        if episode_done:
            terminations = {agent: True for agent in self.possible_agents}

        if self.step_count >= self.episode_limit and not episode_done:
            terminations = {agent: False for agent in self.possible_agents}
            truncations  = {agent: True  for agent in self.possible_agents}
            print("--------progress is truncated-------")

        # ++++++++ 处理观测值中的NaN和Inf ++++++++
        for agent in self.possible_agents:
            obs_agent = observations[agent]
            # 检查单个智能体的观测值是否有效
            if not np.all(np.isfinite(obs_agent)):
                print(f"\n[WARNING] Agent '{agent}' produced invalid observation (NaN/Inf). Terminating episode.")
                
                # 1. 将无效观测值替换为安全的零值
                observations[agent] = np.nan_to_num(obs_agent, nan=0.0, posinf=1.0, neginf=-1.0)
                
                # 2. 对所有智能体设置终止信号
                terminations = {a: True for a in self.possible_agents}
                
                # 3. 给予一个小的负奖励作为惩罚
                rewards[agent] = -0.1 
                
                # 4. 设置准确的信息标志
                infos[agent]["bad_state_termination"] = True
                
                # 因为回合已决定终止，可以提前跳出循环
                break 

        # --- 5. 更新活跃智能体列表 (用于下一轮的 actions 输入) ---
        self.agents = [agent for agent in self.possible_agents if not terminations[agent]]

        # --- 6. 状态记录 ---
        if self.record_states:
            self._record_all_data(observations, actions, rewards)
            if episode_done:
                self._save_records_to_csv()
                self._save_global_state_to_csv()

        # 打印结果
        if (episode_done or any(truncations.values())) and self.print_episode_result:
            self._print_result(result)

        return observations, rewards, terminations, truncations, infos
    
    def state(self):
        """返回 np.ndarray(dtype=float32, shape=(K,)) 的全局状态"""
        return self.get_state()  # 直接调用get_state()保持一致
    
    def get_state(self):
        """返回全局状态的处理结果，返回一个列表 [state_0, state_1]"""
        raw_global_state = AirCombat_demo.GetGlobalState()
        processed_state = self.global_state_processor.process(raw_global_state)
        
        # 最终检查
        for i in range(len(processed_state)):
            if not np.all(np.isfinite(processed_state[i])):
                print(f"[ERROR] Final global state for agent {i} contains invalid values!")
                processed_state[i] = np.nan_to_num(processed_state[i], nan=0.0, posinf=1.0, neginf=-1.0)
        
        return processed_state

    def get_state_size(self):
        """返回全局状态的维度大小"""
        return self.global_state_processor.state_size
    

    def get_avail_agent_actions(self, agent_id):
        """
        对于连续动作空间，通常返回 None。
        """
        return None

    
    def render(self):
        """
        Rendering is handled by the C++ backend's ACMI file generation,
        so this method can be left empty.
        """
        pass

    def close(self):
        """
        Clean up any resources.
        """
        pass

    def _zero_obs(self, agent):
        space = self.observation_space(agent)
        dtype = getattr(space, "dtype", np.float32)
        return np.zeros(space.shape, dtype=dtype)

    # --- 辅助方法 (静态化以提高清晰度) ---
    # _decode_discrete_action 已移除，因为现在使用连续动作

    @staticmethod
    def _unnormalize_actions(heading, altitude, speed):
        """将归一化的连续值转换为C++仿真器所需的实际值。"""
        h = (heading + 1) * 180
        a = 7000 + altitude * 3000
        s = 300 + (speed + 1) * 75
        return h, a, s
    
    def _record_all_data(self, observations, actions, rewards):
        """统一记录当前步的所有相关数据。"""
        self._record_global_state(self.step_count)
        for agent in self.possible_agents:
            self._record_state(
                agent,
                observations.get(agent, np.zeros(self.observation_dimension)), # 安全获取
                actions.get(agent, -1),
                rewards.get(agent, 0.0)
            )
            
    def _record_state(self, agent, state, action, reward):
        """
        记录单个时间步的状态数据
        """
        if self.record_states:
            # 连续动作直接记录
            if isinstance(action, (list, tuple, np.ndarray)) and len(action) == 3:
                action_heading = float(action[0])
                action_altitude = float(action[1])
                action_speed = float(action[2])
            else:
                # 如果没有有效动作(例如第一帧或已死亡)，记录为0
                action_heading = 0.0
                action_altitude = 0.0
                action_speed = 0.0

            # 从上一步的缓存中读取奖励分解，若缺失则回退为0
            comp = getattr(self, '_last_reward_components', {}).get(agent, {})
            record = {
                'episode': self.episode_count,
                'agent': agent,
                'timestamp': self.step_count,
                # 自身状态 (6)
                'is_alive': state[0],
                'altitude': state[1],
                'longitude': state[2],
                'latitude': state[3],
                'yaw_sin': state[4],
                'yaw_cos': state[5],
                # 目标信息 (7)
                'target_count': state[6],
                'target_altitude_1': state[7],
                'target_distance_1': state[8],
                'target_bearing_sin_1': state[9],
                'target_bearing_cos_1': state[10],
                'last_target_bearing_sin_1': state[11],
                'last_target_bearing_cos_1': state[12],
                # 友方信息 (9)
                'friend_is_alive': state[13],
                'friend_bearing_sin': state[14],
                'friend_bearing_cos': state[15],
                'friend_distance': state[16],
                'friend_target_count': state[17],
                'friend_target_relative_bearing_sin': state[18],
                'friend_target_relative_bearing_cos': state[19],
                'friend_missile_live': state[20],
                'friend_missile_open_eye': state[21],
                # 敌机告警信息 (3)
                'enemy_plane_warn_count': state[22],
                'enemy_plane_warn_bearing_sin': state[23],
                'enemy_plane_warn_bearing_cos': state[24],
                # 敌方导弹告警信息 (4)
                'enemy_missile_count': state[25],
                'enemy_missile_distance': state[26],
                'enemy_missile_bearing_sin': state[27],
                'enemy_missile_bearing_cos': state[28],
                # 时间信息 (1)
                'no_target_time': state[29],
                # 我方导弹信息 (3)
                'our_missile_count': state[30],
                'our_missile_live': state[31],
                'our_missile_open_eye': state[32],
                # 全局信息 (1)
                'target_alive_count': state[33],
                # 飞机ID (2)
                'plane_id_0': state[34],
                'plane_id_1': state[35],
                # 动作和奖励
                'action_heading': action_heading,
                'action_altitude': action_altitude,
                'action_speed': action_speed,
                'reward': reward,
                'action_reward': float(comp.get('action_reward', 0.0)),
                'shaping_reward': float(comp.get('shaping_reward', 0.0))
            }
            self.state_records[agent].append(record)
    def _save_records_to_csv(self):
        """
        将记录的状态数据保存到CSV文件中
        """
        if not self.record_states:
            return
            
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        
        for agent in self.possible_agents:
            if not self.state_records[agent]:
                continue
                
            filename = os.path.join(
                self.record_dir, 
                f"uav_combat_{agent}_episode_{self.episode_count}_{timestamp}.csv"
            )
            # 获取所有字段名
            fieldnames = list(self.state_records[agent][0].keys())
            
            with open(filename, 'w', newline='') as csvfile:
                writer = csv.DictWriter(csvfile, fieldnames=fieldnames)
                writer.writeheader()
                writer.writerows(self.state_records[agent])
                
            print(f"状态数据已保存到: {filename}")

    def _record_global_state(self, timestamp):
        """记录单个时间步的全局状态数据"""
        if not self.record_states:
            return
        
        try:
            # 获取当前全局状态
            global_states = self.get_state()
            # 记录第一个智能体的全局状态视角
            global_state = global_states[0]
            
            # 定义字段名（基于 GlobalStateProcessor 的 32 维设计）
            field_names = [
                # 我机1信息 (6)
                'my1_is_alive', 'my1_lon', 'my1_lat', 'my1_alt', 'my1_yaw_sin', 'my1_yaw_cos',
                # 我机2信息 (6)
                'my2_is_alive', 'my2_lon', 'my2_lat', 'my2_alt', 'my2_yaw_sin', 'my2_yaw_cos',
                # 敌机相对我机1 (4)
                'enemy_vs_my1_is_alive', 'enemy_vs_my1_rel_dist', 'enemy_vs_my1_bearing_sin', 'enemy_vs_my1_bearing_cos',
                # 敌机相对我机2 (4)
                'enemy_vs_my2_is_alive', 'enemy_vs_my2_rel_dist', 'enemy_vs_my2_bearing_sin', 'enemy_vs_my2_bearing_cos',
                # 敌方导弹威胁 vs 我机1 (5)
                'msl_vs_my1_is_valid', 'msl_vs_my1_rel_dist', 'msl_vs_my1_bearing_sin', 'msl_vs_my1_bearing_cos', 'msl_vs_my1_radar_state',
                # 敌方导弹威胁 vs 我机2 (5)
                'msl_vs_my2_is_valid', 'msl_vs_my2_rel_dist', 'msl_vs_my2_bearing_sin', 'msl_vs_my2_bearing_cos', 'msl_vs_my2_radar_state',
                # 我方导弹针对敌机 (2)
                'our_msl_live_vs_enemy', 'our_msl_captured_vs_enemy'
            ]
            
            # 创建记录字典
            record = {
                'episode': self.episode_count,
                'timestamp': timestamp,
            }
            
            # 使用有意义的字段名
            for i, value in enumerate(global_state):
                if i < len(field_names):
                    record[field_names[i]] = float(value)
                else:
                    # 如果维度超出预期，使用通用名称
                    record[f'global_state_{i}'] = float(value)
            
            self.global_state_records.append(record)
            # print(f"[DEBUG] 记录全局状态，timestamp={timestamp}, 维度={len(global_state)}")
            
        except Exception as e:
            print(f"[ERROR] 记录全局状态失败: {e}")

    def _print_result(self, result):
        self.total_episodes_eval += 1
        if result == 1: self.win_count_eval += 1
        
        res_str = {1: "WIN", -1: "LOSE", -3: "DRAW/TIMEOUT"}.get(result, "UNKNOWN")
        win_rate = self.win_count_eval / self.total_episodes_eval
        print(f"[RESULT] Step={self.step_count} | {res_str} ({result}) | "
              f"R1_Rew={self.cumulative_rewards['red_1']:.2f} | "
              f"Rate: {win_rate:.2%} ({self.win_count_eval}/{self.total_episodes_eval})")

    def _save_global_state_to_csv(self):
        """将记录的全局状态数据保存到CSV文件中"""
        if not self.record_states or not self.global_state_records:
            print(f"[DEBUG] 跳过全局状态保存: record_states={self.record_states}, records_count={len(self.global_state_records) if hasattr(self, 'global_state_records') else 0}")
            return
        
        try:
            from datetime import datetime
            import csv
            
            timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
            filename = os.path.join(
                self.record_dir, 
                f"uav_combat_global_state_episode_{self.episode_count}_{timestamp}.csv"
            )
            
            # 获取所有字段名
            fieldnames = list(self.global_state_records[0].keys())
            
            with open(filename, 'w', newline='', encoding='utf-8') as csvfile:
                writer = csv.DictWriter(csvfile, fieldnames=fieldnames)
                writer.writeheader()
                writer.writerows(self.global_state_records)
                
            print(f"全局状态数据已保存到: {filename}")
            
        except Exception as e:
            print(f"[ERROR] 保存全局状态CSV失败: {e}")