import numpy as np
import time
from env import PettingZooUAVCombatEnv

def run_test_episodes(num_episodes=3):
    """
    运行指定数量的测试回合，使用随机动作进行测试
    """
    # 创建环境实例，开启状态记录
    env = PettingZooUAVCombatEnv(record_states=True, record_dir="test_recordings")
    
    print(f"开始进行 {num_episodes} 局对局测试...")
    print("=" * 50)
    
    for episode in range(1, num_episodes + 1):
        print(f"\n第 {episode} 局对局开始")
        print("-" * 30)
        
        # 重置环境
        observations, infos = env.reset(is_saved=True)
        
        # 初始化变量
        step_count = 0
        total_rewards = {"red_1": 0.0, "red_2": 0.0}
        done = False
        
        # 开始对局
        while not done:
            # 为每个智能体生成随机动作
            actions = {}
            for agent in env.agents:
                actions[agent] = env.action_space(agent).sample()
            
            # 执行动作
            observations, rewards, terminations, truncations, infos = env.step(actions)
            
            # 累计奖励
            for agent in rewards:
                total_rewards[agent] += rewards[agent]
            
            # 打印当前步骤信息
            step_count += 1
            if step_count % 50 == 0:  # 每50步打印一次信息
                print(f"  步数 {step_count}:")
                for agent in env.agents:
                    print(f"    {agent} - 奖励: {rewards[agent]:.2f}, 累计奖励: {total_rewards[agent]:.2f}")
            
            # 检查是否结束
            done = any(terminations.values()) or any(truncations.values())
        
        # 对局结束，打印结果
        print(f"\n第 {episode} 局对局结束")
        print(f"  总步数: {step_count}")
        print("  最终奖励:")
        for agent, reward in total_rewards.items():
            print(f"    {agent}: {reward:.2f}")
        
        # 在2v2合作环境中，我们关注团队整体表现
        team_total_reward = total_rewards["red_1"] + total_rewards["red_2"]
        print(f"  团队总奖励: {team_total_reward:.2f}")
    
    # 关闭环境
    env.close()
    
    print("\n" + "=" * 50)
    print("所有对局测试完成!")
    print("状态数据已保存到 test_recordings 目录中")

def test_environment_api():
    """
    测试环境的基本API功能
    """
    print("环境API功能测试...")
    print("-" * 30)
    
    # 创建环境
    env = PettingZooUAVCombatEnv()
    
    # 测试重置功能
    print("1. 测试环境重置...")
    observations, infos = env.reset()
    print(f"   观测空间: {list(observations.keys())}")
    print(f"   red_1观测维度: {len(observations['red_1'])}")
    print(f"   red_2观测维度: {len(observations['red_2'])}")
    
    # 测试动作空间
    print("2. 测试动作空间...")
    for agent in env.possible_agents:
        action_space = env.action_space(agent)
        print(f"   {agent}动作空间: {action_space}")
        random_action = action_space.sample()
        print(f"   {agent}随机动作示例: {random_action}")
                
        # 测试解码功能
        if hasattr(env, '_decode_discrete_action_for_logging'):
            decoded_action = env._decode_discrete_action_for_logging(random_action)
            print(f"   {agent}解码后动作: 航向={decoded_action[0]:.2f}, 高度={decoded_action[1]:.2f}, 速度={decoded_action[2]:.2f}")

            # 反归一化到实际值
            heading_actual = (decoded_action[0] + 1) * 180
            altitude_actual = 7000 + decoded_action[1] * 3000  # 注意：根据step方法中的具体实现可能需要调整
            tas_actual = 300 + (decoded_action[2] + 1) * 75
            print(f"   {agent}实际控制值: 航向={heading_actual:.1f}度, 高度={altitude_actual:.0f}米, 速度={tas_actual:.1f}节")
    
    # 测试观测空间
    print("3. 测试观测空间...")
    for agent in env.possible_agents:
        obs_space = env.observation_space(agent)
        print(f"   {agent}观测空间形状: {obs_space.shape}")
        print(f"   {agent}观测空间上界: {obs_space.high[:5]}...")  # 只显示前5个
        print(f"   {agent}观测空间下界: {obs_space.low[:5]}...")   # 只显示前5个
    
    # 测试单步执行
    print("4. 测试单步执行...")
    actions = {}
    for agent in env.agents:
        actions[agent] = env.action_space(agent).sample()
    
    observations, rewards, terminations, truncations, infos = env.step(actions)
    print(f"   执行动作后返回数据:")
    print(f"     观测: {list(observations.keys())}")
    print(f"     奖励: {rewards}")
    print(f"     终止: {terminations}")
    print(f"     截断: {truncations}")
    
    env.close()
    print("API功能测试完成!\n")

def test_specific_headings(headings_list=[0, 90, 180, 270]):
    """
    测试指定航向的动作并保存对局回放
    
    Args:
        headings_list: 要测试的航向列表（度）
    """
    print("指定航向测试...")
    print("=" * 50)
    
    # 创建环境实例，开启状态记录
    env = PettingZooUAVCombatEnv(record_states=True, record_dir="heading_test_recordings")
    
    # 航向映射表（用于找到最接近的离散动作）
    heading_map = [-1.0, -0.75, -0.5, -0.25, 0.0, 0.25, 0.5, 0.75, 1.0]
    # 反归一化后的航向值
    heading_values = [(h + 1) * 180 for h in heading_map]
    
    for test_idx, target_heading in enumerate(headings_list):
        print(f"\n测试 {test_idx+1}: 目标航向 {target_heading}度")
        print("-" * 30)
        
        # 重置环境
        observations, infos = env.reset(is_saved=True)
        
        # 初始化变量
        step_count = 0
        total_rewards = {"red_1": 0.0, "red_2": 0.0}
        done = False
        
        # 将目标航向转换为最接近的离散动作
        # 归一化目标航向到[-1, 1]范围
        normalized_heading = target_heading / 180.0 - 1.0
        # 找到最接近的航向索引
        closest_heading_idx = min(range(len(heading_values)), 
                                  key=lambda i: abs(heading_values[i] - target_heading))
        closest_heading_value = heading_map[closest_heading_idx]
        
        print(f"  目标归一化航向: {normalized_heading:.2f}")
        print(f"  最接近的离散航向: {closest_heading_value:.2f} (对应实际航向: {heading_values[closest_heading_idx]:.1f}度)")
        
        # 固定高度和速度动作（选择中间值）
        altitude_action = 1  # 对应0.0（中间高度变化）
        speed_action = 1     # 对应0.0（中间速度变化）
        
        # 计算离散动作值
        # 航向: 9个选项 (0-8)
        # 高度: 3个选项 (0-2) 
        # 速度: 3个选项 (0-2)
        discrete_action = closest_heading_idx + (altitude_action * 9) + (speed_action * 9 * 3)
        
        print(f"  对应离散动作值: {discrete_action}")
        
        # 开始对局
        while not done: 
            # 为每个智能体设置动作（让red_1使用指定航向，red_2使用随机动作）
            actions = {}
            actions["red_1"] = discrete_action  # 使用计算出的离散动作
            actions["red_2"] = env.action_space("red_2").sample()  # 随机动作
            
            # 执行动作
            observations, rewards, terminations, truncations, infos = env.step(actions)
            
            # 累计奖励
            for agent in rewards:
                total_rewards[agent] += rewards[agent]
            
            # # 打印前几步的信息
            # if step_count < 5:
            print(f"  步数 {step_count+1}:")
            for agent in env.possible_agents:
                print(f"    {agent} - 奖励: {rewards[agent]:.2f}, 累计奖励: {total_rewards[agent]:.2f}")
            
            step_count += 1
            
            # 检查是否结束
            done = all(terminations.values()) or all(truncations.values())
        
        # 对局结束，打印结果
        print(f"\n测试 {test_idx+1} 结束")
        print(f"  总步数: {step_count}")
        print("  最终奖励:")
        for agent, reward in total_rewards.items():
            print(f"    {agent}: {reward:.2f}")
        
        team_total_reward = total_rewards["red_1"] + total_rewards["red_2"]
        print(f"  团队总奖励: {team_total_reward:.2f}")
    
    # 关闭环境
    env.close()
    
    print("\n" + "=" * 50)
    print("指定航向测试完成!")
    print("状态数据已保存到 heading_test_recordings 目录中")

if __name__ == "__main__":
    # 首先进行API功能测试
    # test_environment_api()
    
    # 然后进行对局测试
    run_test_episodes(num_episodes=3)

    # 新增：指定航向测试(0, 90, 180, 270)
    # test_specific_headings([0, 90, 180, 270])
    test_specific_headings([90])

    
    print("\n测试完成, 查看 test_recordings 目录中的CSV文件来分析状态数据")