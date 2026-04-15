from harl.common.base_logger import BaseLogger


class UAVST1V1Logger(BaseLogger):
    """Logger for state-transition 1v1 environment."""

    def get_task_name(self):
        return self.env_args.get("scenario", "uav_st1v1")
