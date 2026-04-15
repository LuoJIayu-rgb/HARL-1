import numpy as np
import os
from custom_env.env_fp import PettingZooUAVCombatEnv_FP

def test_red1_forward_red2_missile_then_turn():
    """
    测试函数：红1直飞，红2发射导弹后转向，并保存对局回放
    
    动作说明：
    - 红1：一直向前直飞 (动作索引40，代表航向0，高度不变，速度不变)
    - 红2：前30步发射导弹并直飞，之后转向 (前30步用动作40，之后用动作4，即向左转)
    """
    
    # 创建环境，启用状态记录功能
    env = PettingZooUAVCombatEnv_FP(
        record_states=True,
        record_dir="test_recordings",
        print_episode_result=True
    )
    
    # 重置环境
    observations, infos = env.reset(is_saved=True)
    print("环境重置完成")
    print(f"初始观测 - 红1: {observations['red_1'].shape}, 红2: {observations['red_2'].shape}")
    
    max_steps = 500
    step = 0
    
    # 主循环
    while step < max_steps:
        actions = {}
        
        # 红1始终选择直飞动作 (动作40: 航向=0.0, 高度=0.0, 速度=0.0)
        actions["red_1"] = 2
        
        # 红2前60步直飞并发射导弹，之后转向
        if step < 60:
            # 直飞并发射导弹 (动作40: 航向=0.0, 高度=0.0, 速度=0.0)
            actions["red_2"] = 2
        else:
            # 向左转 (动作4: 航向=-1.0, 高度=0.0, 速度=0.0)
            actions["red_2"] = 6
            
        # 执行动作
        observations, rewards, terminations, truncations, infos = env.step(actions)
        step += 1
        
        # 打印当前步骤信息
        print(f"Step {step}: 红1奖励={rewards.get('red_1', 'N/A'):.4f}, "
              f"红2奖励={rewards.get('red_2', 'N/A'):.4f}")
        
        # 检查是否结束
        if all(terminations.get(agent, False) for agent in env.possible_agents) or \
           all(truncations.get(agent, False) for agent in env.possible_agents):
            print(f"对局在第 {step} 步结束")
            break
    
    # 关闭环境
    env.close()
    print("测试完成，对局回放已保存到 test_recordings 目录")

if __name__ == "__main__":
    # 确保记录目录存在
    os.makedirs("test_recordings", exist_ok=True)
    
    # 运行测试
    test_red1_forward_red2_missile_then_turn()