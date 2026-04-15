# ST1V1 Environment

This package connects HARL with the state-transition backend in a 1v1 setup.

## Files

- env_fp.py: PettingZoo ParallelEnv wrapper.
- env.py: HARL adapter used by runners.
- uav_logger.py: logger hook.
- test_env_fp.py: smoke test.

## Backend Module

The Python extension must be available as:

- harl/envs/st1v1_env/AirCombat_demo_st1v1_fp*.pyd (Windows)
- or harl/envs/st1v1_env/AirCombat_demo_st1v1_fp*.so (Linux)

Expected module API:

- CEnvInit(record_file=False, record_path="")
- step(h1, a1, s1)
- get_result()
- GetGlobalStateArray()
- get_obs_size()
- get_state_size()
- close_env()
