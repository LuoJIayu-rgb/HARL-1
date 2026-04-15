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

from . import extern
from . import AirCombat_demo

class PettingZooUAVCombatEnv(ParallelEnv):
    """
    A PettingZoo Parallel environment for 2v2 UAV combat.

    This environment wraps the AirCombat_demo C++ simulation backend and provides
    an interface compatible with multi-agent reinforcement learning libraries.
    Two agents, "red_1" and "red_2", are controlled.
    """
    metadata = {'render.modes': ['human'], "name": "uav_combat_v0"}

    def __init__(self, render_mode=None, record_states=False, record_dir="recordings", print_episode_result=False):
        super().__init__()
        
        # Define the agents
        self.possible_agents = ["red_1", "red_2"]
        self.agents = []        # 存活智能体列表

        # 添加一个字典来追踪每个智能体的存活状态
        self.agent_alive_status = {}

        # Helper classes for state and reward processing
        self.observation_processors = {
            agent: extern.ObservationProcessor() for agent in self.possible_agents
        }
        # # 不再为每个 agent 创建一个，而是整个环境共享一个
        # self.reward_calculator = extern.SMACStyleRewardCalculator()

        # 创建各自的奖励计算实例
        self.reward_calculator = {
            agent:extern.RewardCalculator() for agent in self.possible_agents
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
        """
        Returns the observation space for a single agent.
        The state vector has 38 dimensions.
        """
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
        为单个智能体返回离散动作空间。
        9个航向选项 * 3个高度选项 * 3个速度选项 = 81个总动作。
        """
        return spaces.Discrete(81)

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
        
        # --- 1. 动作解码 ---
        action_1_continuous = self._decode_discrete_action(actions.get("red_1", 0))
        action_2_continuous = self._decode_discrete_action(actions.get("red_2", 0))
        heading_1, altitude_1, tas_1 = self._unnormalize_actions(*action_1_continuous)
        heading_2, altitude_2, tas_2 = self._unnormalize_actions(*action_2_continuous)

        # --- 2. 执行仿真 ---
        result = 0
        for i in range(20): # 动作跳帧
            # py_debug_log(f"Loop {i}: Calling AirCombat_demo.step")
            red1_origin_state, red2_origin_state = AirCombat_demo.step(
                heading_1, altitude_1, tas_1, heading_2, altitude_2, tas_2
            )
            # py_debug_log(f"Loop {i}: AirCombat_demo.step returned")
            result = AirCombat_demo.get_result()
            # py_debug_log(f"Loop {i}: get_result returned {result}")

            if result != 0:
                # py_debug_log(f"Loop {i}: Breaking loop due to result != 0")
                break
        
        # py_debug_log("Step End")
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

        # # 新逻辑：每个智能体各自计算奖励,最后奖励平均
        # r1 = self.reward_calculator["red_1"].all_reward(red1_origin_state, result)
        # r2 = self.reward_calculator["red_2"].all_reward(red2_origin_state, result)

        # team_reward = float((r1 + r2) / 2.0)   # 推荐用 mean，避免把“终局团队奖”双算
        
        # # 将完全相同的奖励值分配给所有可能的智能体
        # rewards = {agent: team_reward for agent in self.possible_agents}

        # 1. 计算个人部分：分别计算 action_reward 与 shaping_reward
        action_r1 = self.reward_calculator["red_1"].action_reward(red1_origin_state)
        shape_r1 = self.reward_calculator["red_1"].shaping_reward(red1_origin_state)
        r1_local = action_r1 + shape_r1

        action_r2 = self.reward_calculator["red_2"].action_reward(red2_origin_state)
        shape_r2 = self.reward_calculator["red_2"].shaping_reward(red2_origin_state)
        r2_local = action_r2 + shape_r2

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

        # 4. 把奖励分量写入 infos，便于 Runner/Logger 汇总和绘图，并保存到内部结构用于 CSV 记录
        infos = {agent: {} for agent in self.possible_agents}
        infos["red_1"]["action_reward"] = float(action_r1)
        infos["red_1"]["shaping_reward"] = float(shape_r1)
        infos["red_1"]["team_outcome"] = float(team_outcome)

        infos["red_2"]["action_reward"] = float(action_r2)
        infos["red_2"]["shaping_reward"] = float(shape_r2)
        infos["red_2"]["team_outcome"] = float(team_outcome)

        # 保留一个副本用于后续记录（CSV/log）
        self._last_reward_components = {
            "red_1": {
                "action_reward": float(action_r1),
                "shaping_reward": float(shape_r1),
                "team_outcome": float(team_outcome),
                "total_reward": float(rewards["red_1"])
            },
            "red_2": {
                "action_reward": float(action_r2),
                "shaping_reward": float(shape_r2),
                "team_outcome": float(team_outcome),
                "total_reward": float(rewards["red_2"])
            }
        }
        for agent in self.possible_agents:
            self.cumulative_rewards[agent] += float(rewards.get(agent, 0.0))

        terminations = {agent: not self.agent_alive_status[agent] for agent in self.possible_agents}
        truncations = {agent: False for agent in self.possible_agents}

        # 每个智能体均达到其终止条件后环境结束
        if episode_done:
            terminations = {agent: True for agent in self.possible_agents}

        if self.step_count >= self.episode_limit and not episode_done:
            terminations = {agent: False for agent in self.possible_agents}
            truncations  = {agent: True  for agent in self.possible_agents}
            print("--------progress is truncated-------")
            
        # NOTE: do not clear `infos` here — it was populated above with
        # reward components and terminal/team outcome. Clearing it would
        # remove useful per-agent information that the runner and logger
        # rely on.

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

        # 在测试/调试时打印回合胜负信息
        is_finished = episode_done or any(truncations.values())
        if is_finished:
            # print(f"\n[DEBUG] Episode Finished! Result: {result}, Truncated: {any(truncations.values())}")
            self.total_episodes_eval += 1
            if result == 1:
                self.win_count_eval += 1
            
            if self.print_episode_result:
                try:
                    # team_outcome 已经写入 infos per-agent
                    to = infos.get("red_1", {}).get("team_outcome", None)
                    r1 = self.cumulative_rewards['red_1']
                    r2 = self.cumulative_rewards['red_2']
                    result_str = "UNKNOWN"
                    if result == 1:
                        result_str = "WIN"
                    elif result == -1:
                        result_str = "LOSE"
                    elif result == -3:
                        result_str = "DRAW"
                    else:
                        result_str = "TIMEOUT"

                    win_rate = self.win_count_eval / self.total_episodes_eval
                    print(
                        f"[EPISODE RESULT] step={self.step_count} | result={result} ({result_str}) | "
                        f"red_1_reward={r1:.4f} | red_2_reward={r2:.4f} | "
                        f"Win Rate: {win_rate:.2%} ({self.win_count_eval}/{self.total_episodes_eval})"
                    )
                except Exception:
                    pass

        return observations, rewards, terminations, truncations, infos
    
    def state(self):
        """返回 np.ndarray(dtype=float32, shape=(K,)) 的全局状态"""
        return self.get_state()  # 直接调用get_state()保持一致
    
    def get_state(self):
        """返回全局状态的处理结果，形状为 (48,) 的 np.ndarray"""
        raw_global_state = AirCombat_demo.GetGlobalState()
        processed_state = self.global_state_processor.process(raw_global_state)
        state_array = np.asarray(processed_state, dtype=np.float32)
        
        # 最终检查
        if not np.all(np.isfinite(state_array)):
            print("[ERROR] Final global state contains invalid values!")
            state_array = np.nan_to_num(state_array, nan=0.0, posinf=1.0, neginf=-1.0)
        
        return state_array

    def get_state_size(self):
        """返回全局状态的维度大小"""
        return self.global_state_processor.state_size  # 应该返回48
    

    def get_avail_agent_actions(self, agent_id):
            """
            返回动作掩码：
            - 活着：返回全 1 (允许所有动作)
            - 死了：只允许特定的 No-Op 动作 (这里选索引 0)
            """
            # 1. 获取该智能体的存活状态，默认为 True (避免第一帧没有状态时被误判死)
            is_alive = self.agent_alive_status.get(agent_id, True)

            # 获取动作空间大小 (这里是 18)
            n_actions = self.action_space(agent_id).n 

            if is_alive:
                # 活着的时候，允许所有动作
                return [1] * n_actions
            else:
                # 死了的时候，只允许第 0 个动作 (作为占位符)
                # 注意：EPyMARL 要求 mask 长度必须等于动作空间大小
                mask = [0] * n_actions
                mask[0] = 1  
                return mask

    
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
    @staticmethod
    def _decode_discrete_action(discrete_action):
        """将离散动作解码为归一化的连续值。"""
        heading_idx = discrete_action % 9
        altitude_idx = (discrete_action // 9) % 3
        speed_idx = (discrete_action // (9 * 3)) % 3
        heading_map = [-1.0, -0.75, -0.5, -0.25, 0.0, 0.25, 0.5, 0.75, 1.0]
        altitude_map = [-1.0, 0.0, 1.0]
        speed_map = [-1.0, 0.0, 1.0]
        return [heading_map[heading_idx], altitude_map[altitude_idx], speed_map[speed_idx]]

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
            # 解码离散动作以用于记录
            discrete_action = self._decode_discrete_action_for_logging(action)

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
                # 目标信息 (13)
                'target_count': state[6],
                'target_altitude_1': state[7],
                'target_altitude_2': state[8],
                'target_distance_1': state[9],
                'target_distance_2': state[10],
                'target_bearing_sin_1': state[11],
                'target_bearing_cos_1': state[12],
                'target_bearing_sin_2': state[13],
                'target_bearing_cos_2': state[14],
                'last_target_bearing_sin_1': state[15],
                'last_target_bearing_cos_1': state[16],
                'last_target_bearing_sin_2': state[17],
                'last_target_bearing_cos_2': state[18],
                # 友方信息 (7)
                'friend_is_alive': state[19],
                'friend_bearing_sin': state[20],
                'friend_bearing_cos': state[21],
                'friend_distance': state[22],
                'friend_target_count': state[23],
                'friend_target_relative_bearing_sin': state[24],
                'friend_target_relative_bearing_cos': state[25],
                # 敌机告警信息 (6)
                'enemy_plane_warn_count': state[26],
                'enemy_plane_warn_bearing_sin': state[27],
                'enemy_plane_warn_bearing_cos': state[28],
                'enemy_plane_warn_bearing_sin_2': state[29],
                'enemy_plane_warn_bearing_cos_2': state[30],
                # 敌方导弹告警信息
                'enemy_missile_count': state[31],
                'enemy_missile_distance': state[32],
                'enemy_missile_bearing_sin': state[33],
                'enemy_missile_bearing_cos': state[34],
                'enemy_missile_bearing_sin_1': state[35],
                'enemy_missile_bearing_cos_1': state[36],
                # 时间信息
                'no_target_time': state[37],
                # 我方导弹信息
                'our_missile_count': state[38],
                'our_missile_live': state[39],
                'our_missile_open_eye': state[40],
                # 全局信息
                'target_alive_count': state[41],
                # 动作和奖励
                'action_heading': discrete_action[0],
                'action_altitude': discrete_action[1],
                'action_speed': discrete_action[2],
                'reward': reward,
                'action_reward': float(comp.get('action_reward', 0.0)),
                'shaping_reward': float(comp.get('shaping_reward', 0.0))
            }
            self.state_records[agent].append(record)
    
    def _decode_discrete_action_for_logging(self, discrete_action):
        """一个独立的解码函数,仅用于日志记录,避免与step中的函数耦合。"""
        heading_idx = discrete_action % 9
        altitude_idx = (discrete_action // 9) % 3
        speed_idx = (discrete_action // (9 * 3)) % 3
        heading_map = [-1.0, -0.75, -0.5, -0.25, 0.0, 0.25, 0.5, 0.75, 1.0]
        altitude_map = [-1.0, 0.0, 1.0]
        speed_map = [-1.0, 0.0, 1.0]
        return [heading_map[heading_idx], altitude_map[altitude_idx], speed_map[speed_idx]]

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
            global_state = self.get_state()
            
            # 定义有意义的字段名（基于GlobalStateProcessor的48维设计）
            field_names = [
                # 我机1信息 (4维)
                'my_plane_1_is_alive', 'my_plane_1_lontitude', 'my_plane_1_latitude', 'my_plane_1_altitude', 'my_plane_1_yaw_sin', 'my_plane_1_yaw_cos',
                # 我机2信息 (4维)
                'my_plane_2_is_alive', 'my_plane_2_lontitude', 'my_plane_2_latitude', 'my_plane_2_altitude', 'my_plane_2_yaw_sin', 'my_plane_2_yaw_cos',
                # 敌机1相对我机1 (4维)
                'enemy_1_vs_my_1_is_alive', 'enemy_1_vs_my_1_rel_dist', 'enemy_1_vs_my_1_bearing_sin', 'enemy_1_vs_my_1_bearing_cos',
                # 敌机2相对我机1 (4维)
                'enemy_2_vs_my_1_is_alive', 'enemy_2_vs_my_1_rel_dist', 'enemy_2_vs_my_1_bearing_sin', 'enemy_2_vs_my_1_bearing_cos',
                # 敌机1相对我机2 (4维)
                'enemy_1_vs_my_2_is_alive', 'enemy_1_vs_my_2_rel_dist', 'enemy_1_vs_my_2_bearing_sin', 'enemy_1_vs_my_2_bearing_cos',
                # 敌机2相对我机2 (4维)
                'enemy_2_vs_my_2_is_alive', 'enemy_2_vs_my_2_rel_dist', 'enemy_2_vs_my_2_bearing_sin', 'enemy_2_vs_my_2_bearing_cos',
                # 敌方导弹1相对我机1的告警信息 (5维)
                'enemy_missile_1_vs_my_1_is_valid', 'enemy_missile_1_vs_my_1_rel_dist', 'enemy_missile_1_vs_my_1_bearing_sin', 'enemy_missile_1_vs_my_1_bearing_cos', 'enemy_missile_1_vs_my_1_radar_state',
                # 敌方导弹2相对我机1的告警信息 (5维)
                'enemy_missile_2_vs_my_1_is_valid', 'enemy_missile_2_vs_my_1_rel_dist', 'enemy_missile_2_vs_my_1_bearing_sin', 'enemy_missile_2_vs_my_1_bearing_cos', 'enemy_missile_2_vs_my_1_radar_state',
                # 敌方导弹1相对我机2的告警信息 (5维)
                'enemy_missile_1_vs_my_2_is_valid', 'enemy_missile_1_vs_my_2_rel_dist', 'enemy_missile_1_vs_my_2_bearing_sin', 'enemy_missile_1_vs_my_2_bearing_cos', 'enemy_missile_1_vs_my_2_radar_state',
                # 敌方导弹2相对我机2的告警信息 (5维)
                'enemy_missile_2_vs_my_2_is_valid', 'enemy_missile_2_vs_my_2_rel_dist', 'enemy_missile_2_vs_my_2_bearing_sin', 'enemy_missile_2_vs_my_2_bearing_cos', 'enemy_missile_2_vs_my_2_radar_state'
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

class HARLUAVEnv:
    def __init__(self, args):
        self.args = args
        # 1. 初始化底层的 PettingZoo 环境
        # 根据 args 提取需要的参数，例如 render_mode 或 record_states
        self.env = PettingZooUAVCombatEnv(
            render_mode=args.get("render_mode"),
            record_states=args.get("record_states", False),
            print_episode_result=args.get("print_episode_result", False)
        )
        
        self.n_agents = len(self.env.possible_agents)
        self.agents = self.env.possible_agents
        
        # 2. 将空间属性转换为列表形式 (HARL 要求)
        self.observation_space = [self.env.observation_space(agent) for agent in self.agents]
        self.action_space = [self.env.action_space(agent) for agent in self.agents]
        
        # 3. 构造共享观测空间 (Global State)
        # 获取全局状态维度
        state_size = self.env.get_state_size()
        # 定义全局状态空间 (Box)
        share_obs_space = spaces.Box(
            low=-1.0, high=1.0, shape=(state_size,), dtype=np.float32
        )
        # 为每个智能体复制一份全局状态空间
        self.share_observation_space = [share_obs_space for _ in range(self.n_agents)]

    def step(self, actions):
        """
        将 HARL 的列表式动作转换为 PettingZoo 的字典式动作，
        并将返回结果转换回 HARL 格式。
        """
        # 1. 动作转换: List/Array -> Dict
        action_dict = {}
        for i, agent in enumerate(self.agents):
            action_val = actions[i]
            # 如果是离散动作，确保转换为 int
            if isinstance(self.action_space[i], spaces.Discrete):
                if hasattr(action_val, 'item'):
                    action_val = action_val.item()
                action_dict[agent] = int(action_val)
            else:
                action_dict[agent] = action_val

        # 2. 执行环境 Step
        obs_dict, rewards_dict, terms_dict, truncs_dict, infos_dict = self.env.step(action_dict)
        
        # 3. 结果转换: Dict -> List
        obs = [obs_dict[agent] for agent in self.agents]
        # HARL 要求 rewards 形状为 (n_agents, 1)
        rewards = [[rewards_dict[agent]] for agent in self.agents]
        # 合并 termination 和 truncation 为 done
        dones = [terms_dict[agent] or truncs_dict[agent] for agent in self.agents]
        infos = [infos_dict[agent] for agent in self.agents]
        
        # 4. 获取全局状态 (share_obs)
        global_state = self.env.state()
        share_obs = [global_state for _ in range(self.n_agents)]
        
        # 5. 获取可用动作 (Available Actions)
        avail_actions = self.get_avail_actions()
        
        # 打印调试信息
        # print(f"\n[DEBUG] Step Return:")
        # print(f"  Obs shape: {[o.shape for o in obs]}")
        # print(f"  Share Obs shape: {[s.shape for s in share_obs]}")
        # print(f"  Rewards: {rewards}")
        # print(f"  Dones: {dones}")
        # print(f"  Avail Actions len: {[len(a) for a in avail_actions]}")
        
        return obs, share_obs, rewards, dones, infos, avail_actions

    def reset(self):
        """
        重置环境并返回 HARL 格式的初始数据。
        """
        obs_dict, infos_dict = self.env.reset()
        
        obs = [obs_dict[agent] for agent in self.agents]
        
        global_state = self.env.state()
        share_obs = [global_state for _ in range(self.n_agents)]
        
        avail_actions = self.get_avail_actions()
        
        return obs, share_obs, avail_actions

    def get_avail_actions(self):
        """获取所有智能体的可用动作掩码"""
        return [self.env.get_avail_agent_actions(agent) for agent in self.agents]

    def seed(self, seed):
        """设置种子"""
        # 如果底层环境支持 seed，可以在这里调用
        # self.env.reset(seed=seed) 
        pass
        
    def render(self):
        return self.env.render()

    def close(self):
        self.env.close()


if __name__ == "__main__":
    # This check ensures that the environment conforms to the PettingZoo API
    env = PettingZooUAVCombatEnv()
    print("Running PettingZoo API compliance test...")
    parallel_api_test(env, num_cycles=1000)
    print("API test passed successfully.")