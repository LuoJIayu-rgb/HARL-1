import numpy as np
import gymnasium as gym
from gymnasium import spaces
from custom_env import extern
from custom_env import AirCombat_demo
from stable_baselines3.common.env_checker import check_env

class UAVCombatEnv(gym.Env):
    """Custom Environment that follows gym interface"""
    metadata = {'render.modes': ['human']}

    def __init__(self):
        super(UAVCombatEnv, self).__init__()
        # Define action and observation space
        # They must be gym.spaces objects

        # 新的状态向量维度为20
        self.state_dimension = 19

        # 定义每一维的下界
        # 大部分是0，但所有sin/cos特征的下界是-1
        low_array = np.array([
            # 自身状态 (4个)
            0.0,  # is_alive
            0.0,  # alt
            -1.0, # yaw_sin
            -1.0, # yaw_cos
            # 目标信息 (5个)
            0.0,  # tar_cnt
            0.0,  # tar_alt
            0.0,  # planes_dist
            -1.0, # relative_bearing_sin
            -1.0, # relative_bearing_cos
            # 友方导弹信息 (2个)
            0.0,  # missile_live
            -1.0,  # missile_open_eye
            # 敌机告警信息 (3个)
            0.0,  # plane_warn_cnt
            -1.0, # relative_plane_warn_sin
            -1.0, # relative_plane_warn_cos
            # 敌方导弹告警信息 (4个)
            0.0,  # missile_warn_cnt
            0.0,  # distance_missile
            -1.0, # relative_missile_warn_sin
            -1.0, # relative_missile_warn_cos
            # 时间信息 (1个)
            0.0   # no_tar_time
        ], dtype=np.float32)

        # 定义每一维的上界 (全部为1)
        high_array = np.ones(self.state_dimension, dtype=np.float32)

        # 创建最终的观测空间对象
        self.observation_space = spaces.Box(
            low=low_array,
            high=high_array,
            shape=(self.state_dimension,), # 明确指定shape
            dtype=np.float32
        )
        # 动作标准化映射
        # self.action_space = spaces.Box(-1, 1, (3,), np.float32)
        self.action_space = spaces.Discrete(7)
        self.new_state = None
        self.reward_calculator = None

    def reset(self, seed=None, options=False):
        """
        Important: the observation must be a numpy array
        :return: (np.array)
        """
        super().reset(seed=seed, options=options)
        # Initialize the agent at the right of the grid
        self.new_state = extern.State()                  # 实例化状态类
        origin_state = AirCombat_demo.CEnvInit(options)
        norm_state = self.new_state.getState(origin_state)      # 获取归一化状态
        # 初始化奖励类
        self.reward_calculator = extern.RewardCalculator()
        # here we convert to float32 to make it more general (in case we want to use continuous actions)
        return np.array(norm_state).astype(np.float32), {}  # empty info dict
    
    def step(self, action):
        mode = action + 1
        # print(f"Action: {mode}")
        for i in range(20):
            origin_state = AirCombat_demo.step(mode)
            result = AirCombat_demo.get_result()
            done = 1 if result != 0 else 0
            if done:
                break
        next_norm_state = self.new_state.getState(origin_state)

        # 到达终止条件
        terminated = bool(done == 1)
        truncated = False  # we do not limit the number of steps here

        # Calculate reward
        reward = self.reward_calculator.all_reward(origin_state,result)
        
        # Optionally we can pass additional info, we are not using that for now
        info = {}

        return (
            np.array(next_norm_state).astype(np.float32),
            reward,
            terminated,
            truncated,
            info,
        )
    def render(self):
        pass

    def close(self):
        pass

if __name__ == '__main__':
    env = UAVCombatEnv()
    check_env(env, warn=True)
        