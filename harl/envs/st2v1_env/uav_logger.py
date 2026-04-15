from harl.common.base_logger import BaseLogger


class UAVST2V1Logger(BaseLogger):
    """Logger for state-transition 2v1 environment."""

    def get_task_name(self):
        return self.env_args.get("scenario", "uav_st2v1")

