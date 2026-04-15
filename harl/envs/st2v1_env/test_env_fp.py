import numpy as np

from harl.envs.st2v1_env.env_fp import PettingZooUAVCombatEnv_ST2V1


def main():
    env = PettingZooUAVCombatEnv_ST2V1(
        print_episode_result=True,
        record_file=True,
        record_dir="refine_record/st2v1_test",
        record_prefix="smoke",
    )
    obs, infos = env.reset()
    print("reset ok", {k: v.shape for k, v in obs.items()}, infos)

    for t in range(20):
        actions = {
            "red_1": np.array([0.0, 0.0, 0.0], dtype=np.float32),
            "red_2": np.array([0.1, 0.0, 0.0], dtype=np.float32),
        }
        obs, rewards, terminations, truncations, infos = env.step(actions)
        print(t, rewards, terminations, truncations)
        if any(terminations.values()) or any(truncations.values()):
            break

    print("state shape", env.state().shape)
    env.close()


if __name__ == "__main__":
    main()

