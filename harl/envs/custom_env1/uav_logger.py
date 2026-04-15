from harl.common.base_logger import BaseLogger


class UAVLogger(BaseLogger):
    """Logger for UAV environment."""

    def get_task_name(self):
        """Get the task name."""
        return self.env_args["scenario"]
