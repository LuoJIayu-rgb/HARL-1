import math
# from AirCombat_demo import RedDecInput

PI = math.pi
EARTH_RADIUS = 6371000.0
R_to_GR = (180.0 / PI)
GR_to_R = (PI / 180.0)
missile_state = 0   # 导弹状态(从状态空间中引出来)

# 角度标准化
def angleStandardization(angle):
    while angle < 0:
        angle += 360
    return int(angle) % 360 + angle - int(angle)


# 弧度转角度 0-360°
def radtoangle(rad):
    angle = (rad / 3.14159265358) * 180
    angle = angle % 360
    if angle < 0:
        angle += 360
    return angle


# 角度转弧度0-2pi
def angletorad(angle):
    angle = angleStandardization(angle)
    return (angle / 180) * 3.14159265358


# 转换角度到[-pi，pi]
def AngleRangleCnoversion(angle):
    if (angle > 180):
        angle = angle - 360
        angle = (angle / 180) * 3.14159265358
    else:
        angle = (angle / 180) * 3.14159265358
    return angle


# 转换到[-pi/2,pi/2]
def PitchAngleRangeconversion(angle):
    if angle >= 90:
        angle = angle - 180
        angle = (angle / 180) * 3.14159265358
    else:
        angle = (angle / 180) * 3.14159265358
    return angle

# 计算两点间的距离
def DisOfTwoPoint(slog, slat, elog, elat):
    if slog > 179.999 or slog < 0.001 or slat > 70.0 or slat < 0.001 or elog > 179.999 or elog < 0.001 or elat > 70.0 or elat < 0.001:
        return 0.0
    alfa1 = slog
    seit1 = 90.0 - slat
    alfa2 = elog
    seit2 = 90.0 - elat
    x1 = EARTH_RADIUS * math.sin(seit1 * GR_to_R) * math.cos(alfa1 * GR_to_R)
    y_1 = EARTH_RADIUS * math.sin(seit1 * GR_to_R) * math.sin(alfa1 * GR_to_R)
    z1 = EARTH_RADIUS * math.cos(seit1 * GR_to_R)
    x2 = EARTH_RADIUS * math.sin(seit2 * GR_to_R) * math.cos(alfa2 * GR_to_R)
    y2 = EARTH_RADIUS * math.sin(seit2 * GR_to_R) * math.sin(alfa2 * GR_to_R)
    z2 = EARTH_RADIUS * math.cos(seit2 * GR_to_R)
    temppara = pow(x2 - x1, 2.0) + pow(y2 - y_1, 2.0) + pow(z2 - z1, 2.0)
    if (temppara < 0):
        temppara = 0
    x = math.sqrt(temppara)
    x = x / 2 / EARTH_RADIUS
    beit = math.asin(x)
    beit *= R_to_GR
    beit *= 2
    distance = 2 * PI * EARTH_RADIUS * beit / 360.0
    return distance


# 计算两点间的航向角（与北方向夹角）
def Cal_Heading_T(Long, Lat, long_T, lat_T):
    DLong = long_T - Long
    DLat = lat_T - Lat

    distance_to_target = DisOfTwoPoint(Long, Lat, long_T, lat_T)

    if distance_to_target < 200.:
        if abs(DLat) < 1e-5:
            if DLong > 0:
                return 90.
            else:
                return 270.
        heading_T = math.atan2(DLong * math.cos(lat_T * GR_to_R), DLat) * R_to_GR
        return float(heading_T)

    sinheading = math.sin(abs(DLong) * GR_to_R) * math.sin((90 - lat_T) * GR_to_R) / math.sin(distance_to_target / EARTH_RADIUS)

    if sinheading > 1:
        sinheading = 1
    elif sinheading < -1:
        sinheading = -1

    if DLong >= 0 and DLat >= 0:  # 1
        heading_T = math.asin(sinheading) * R_to_GR
    elif DLong < 0 and DLat >= 0:  # 2
        heading_T = -math.asin(sinheading) * R_to_GR
    elif DLong < 0 and DLat < 0:  # 3
        heading_T = -(90 + math.acos(sinheading) * R_to_GR)
    else:  # 4
        heading_T = 90 + math.acos(sinheading) * R_to_GR

    if heading_T < 0.0:
        heading_T += 360.0
    elif heading_T > 360.0:
        heading_T -= 360.0

    return float(heading_T)

class State:
    """
    一个经过优化的状态管理器，能够正确处理周期性角度特征，
    并为强化学习智能体提供更有效、更具信息量的状态表示。
    """

    def __init__(self):
        """
        初始化状态管理器。
        """
        # 其实可以在C++环境里定义,无需在python中处理
        self.MissileCnt = 0      # 已发射导弹数量
        self.current_time = 0    # 用于计算no_tar_time
        self.state_history = []  # 用于存储状态历史 (如果需要)

    @staticmethod
    def _calculate_relative_angle(base_angle_deg, target_angle_deg):
        """
        计算从基础角度到目标角度的最短相对角度。
        结果范围: [-180, 180] 度。
        正数表示目标在右侧，负数表示在左侧。
        """
        relative_angle = target_angle_deg - base_angle_deg
        # 标准化到 [-180, 180]
        return (relative_angle + 180) % 360 - 180       # 负数取模按除数正负

    @staticmethod
    def _encode_angle_to_sin_cos(angle_deg):
        """
        将一个角度（度数）编码为 sin 和 cos 两个值。
        """
        angle_rad = math.radians(angle_deg)
        return math.sin(angle_rad), math.cos(angle_rad)

    def getState(self, DecInputData):
        """
        从原始输入数据中提取并处理,生成一个适合RL训练的状态向量。
        """
        # === 1. 无人机自身状态 ===
        is_alive = 1.0 if not DecInputData.uavInput.mIsCrash else 0.0
        alt = DecInputData.uavInput.mAltitude / 16000.0

        # 获取并编码绝对航向角 (这对于理解全局方向可能有用)
        yaw_deg = DecInputData.uavInput.mYaw
        yaw_sin, yaw_cos = self._encode_angle_to_sin_cos(yaw_deg)

        # === 2. 目标相关状态 ===
        tar_cnt = DecInputData.radarInput.targetCnt
        if tar_cnt > 0:
            target_data = DecInputData.targetInput[0]
            tar_alt = target_data.tAltitutde / 16000.0
            planes_dist = DisOfTwoPoint(DecInputData.uavInput.mLongitude, DecInputData.uavInput.mLatitude,
                                        target_data.tLongitude, target_data.tLatitude) / 120000.0

            # 计算并编码与目标的相对方位角
            bearing_deg = Cal_Heading_T(DecInputData.uavInput.mLongitude, DecInputData.uavInput.mLatitude,
                                        target_data.tLongitude, target_data.tLatitude)
            relative_bearing_deg = self._calculate_relative_angle(yaw_deg, bearing_deg)
            relative_bearing_sin, relative_bearing_cos = self._encode_angle_to_sin_cos(relative_bearing_deg)

            self.current_time = DecInputData.uavInput.battlefieldtime
        else:
            # 如果没有目标，设置默认值
            tar_alt = 0.0
            planes_dist = 0.0
            # 默认相对角度为0 (目标在正前方)，编码后 sin=0, cos=1
            relative_bearing_sin, relative_bearing_cos = 0.0, 1.0

        no_tar_time = (DecInputData.uavInput.battlefieldtime - self.current_time) / 800.0

        # === 3. 友方导弹状态 ===
        fri_missile_alive = DecInputData.uavFriInput.MissileLive
        fri_missile_open_eye = DecInputData.uavFriInput.radar_state

        # === 4. 威胁告警状态 (敌机) ===
        plane_warn_cnt = DecInputData.radarInput.warnCnt
        if plane_warn_cnt > 0:
            plane_warn_abs_angle_deg = DecInputData.electronicPlaneInput[0].hTargetAngle
            relative_plane_warn_deg = self._calculate_relative_angle(yaw_deg, plane_warn_abs_angle_deg)
            relative_plane_warn_sin, relative_plane_warn_cos = self._encode_angle_to_sin_cos(relative_plane_warn_deg)
        else:
            # 无告警时，默认威胁在正前方
            relative_plane_warn_sin, relative_plane_warn_cos = 0.0, 1.0

        # === 5. 威胁告警状态 (来袭导弹) ===
        missile_warn_cnt = DecInputData.electronicMissileInput.MisslesWarnCnt / 4.0
        distance_missile = 0.0
        # 默认威胁在正前方
        relative_missile_warn_sin, relative_missile_warn_cos = 0.0, 1.0
        for i in range(5, -1, -1):
            if DecInputData.electronicMissileInput.hTargetAngle[i] != 0:
                missile_warn_abs_angle_deg = DecInputData.electronicMissileInput.hTargetAngle[i]
                relative_missile_warn_deg = self._calculate_relative_angle(yaw_deg, missile_warn_abs_angle_deg)
                relative_missile_warn_sin, relative_missile_warn_cos = self._encode_angle_to_sin_cos(relative_missile_warn_deg)
                distance_missile = DecInputData.electronicMissileInput.distance_to_target / 20000.0
                break

        # === 6. 组合最终的状态向量(19) ===
        state = [
            # 自身状态 (4个)
            is_alive,
            alt,
            yaw_sin,                # 替换 yaw
            yaw_cos,                # 新增
            # 目标信息 (5个)
            tar_cnt,
            tar_alt,
            planes_dist,
            relative_bearing_sin,   # 替换 bearing
            relative_bearing_cos,   # 新增
            # 友方导弹信息 (2个)
            fri_missile_alive,
            fri_missile_open_eye,
            # 敌机告警信息 (3个)
            plane_warn_cnt,
            relative_plane_warn_sin,# 替换 tar_plane_warn_angle
            relative_plane_warn_cos,# 新增
            # 敌方导弹告警信息 (4个)
            missile_warn_cnt,
            distance_missile,
            relative_missile_warn_sin, # 替换 missile_warn_angle
            relative_missile_warn_cos, # 新增
            # 时间信息 (1个)
            no_tar_time
        ]

        self.state_history.append(state.copy()) # 使用 copy 避免后续修改影响历史记录
        return state

class RewardCalculator:
    """
    一个经过重构的奖励计算器，确保与状态表示的逻辑一致，
    """
    def __init__(self):
        self.last_target_cnt = 0
        self.last_missile_cnt = 0
        self.last_missile_open_eye = 0
        self.last_missile_warn_cnt = 0
        self.MissileCnt = 0
        self.current_time = 0

    @staticmethod
    def _calculate_relative_angle(base_angle_deg, target_angle_deg):
        """
        计算从基础角度到目标角度的最短相对角度。
        与 State 类中的函数保持一致。
        结果范围: [-180, 180] 度。
        """
        relative_angle = target_angle_deg - base_angle_deg
        return (relative_angle + 180) % 360 - 180

    def state_reward(self, DecInputData):
        pos_reward = 0
        evasion_maneuver_penalty = 0

        # === 位置优势奖励(有目标) ===
        if DecInputData.radarInput.targetCnt != 0:
            distance = DisOfTwoPoint(DecInputData.uavInput.mLongitude, DecInputData.uavInput.mLatitude,
                                      DecInputData.targetInput[0].tLongitude, DecInputData.targetInput[0].tLatitude)
            bearing_deg = Cal_Heading_T(DecInputData.uavInput.mLongitude, DecInputData.uavInput.mLatitude,
                                        DecInputData.targetInput[0].tLongitude, DecInputData.targetInput[0].tLatitude)
            yaw_deg = DecInputData.uavInput.mYaw

            # 使用统一的辅助函数计算相对角度
            relative_bearing_deg = self._calculate_relative_angle(yaw_deg, bearing_deg)
            # azimuth 是相对角度的绝对值 (0-180度)
            azimuth = abs(relative_bearing_deg)

            # 奖励飞机将目标维持在30度侧方
            pos_reward = 1.0 * (math.exp(1 - azimuth / 180.0) * (distance / 120000.0))
            # 注意：分母从180改为150 (180-30)，使指数部分在0-1之间，更合理

        # === 威胁惩罚(来袭导弹) ===
        if DecInputData.electronicMissileInput.MisslesWarnCnt != 0:
            missile_warn_angle_deg = 0
            distance_missile = DecInputData.electronicMissileInput.distance_to_target
            for i in range(5, -1, -1):
                if DecInputData.electronicMissileInput.hTargetAngle[i] != 0:
                    missile_warn_angle_deg = DecInputData.electronicMissileInput.hTargetAngle[i]
                    break
            
            yaw_deg = DecInputData.uavInput.mYaw
            relative_missile_angle_deg = self._calculate_relative_angle(yaw_deg, missile_warn_angle_deg)
            azimuth_missile = abs(relative_missile_angle_deg)
            
            # 使用以0度为中心的高斯函数构造惩罚
            mu = 0.0
            sigma = 30.0  # 可根据实际效果调整，越小角度敏感性越高
            # 距离越近，惩罚系数越大
            distance_factor = (20000.0 - distance_missile) / 20000.0  # 范围 [0, 1]
            # 高斯惩罚项：相对角度越接近0，惩罚越大
            gaussian_penalty = math.exp(-((azimuth_missile - mu)**2) / (2 * sigma**2))
            # 总体惩罚值，最大为 3.0
            evasion_maneuver_penalty = 10 * gaussian_penalty * distance_factor
            # print("evasion_maneuver_penalty:", evasion_maneuver_penalty)

        # === 时间惩罚 ===
        time_penalty = 0
        time = DecInputData.uavInput.battlefieldtime
        if DecInputData.radarInput.targetCnt != 0:
            self.current_time = time
        no_tar_time = time - self.current_time
        if no_tar_time > 100:
            time_penalty = (no_tar_time - 100) / 100.0

        return pos_reward - evasion_maneuver_penalty - time_penalty
    def action_reward(self, DecInputData):
        search_reward = 0
        avoid_reward = 0
        # 探测目标奖励
        if DecInputData.radarInput.targetCnt > 0 and self.last_target_cnt == 0:
            search_reward = 20
        self.last_target_cnt = DecInputData.radarInput.targetCnt
        # 躲弹奖励
        if DecInputData.electronicMissileInput.MisslesWarnCnt == 0 and self.last_missile_warn_cnt != 0 and not DecInputData.uavInput.mIsCrash:
            avoid_reward = 50
        self.last_missile_warn_cnt = DecInputData.electronicMissileInput.MisslesWarnCnt
        return search_reward + avoid_reward

    def result_reward(self, result):
        result_reward = 0
        if result == 1:     # 胜利
            result_reward = 0
        elif result == -1:  # 失败
            result_reward = -500
        elif result == -2:  # 超时
            result_reward = -400
        elif result == -3 or result == -4:  # 超高or超出边界
            result_reward = -400
        return result_reward

    def all_reward(self, DecInputData, result):
        state_reward = self.state_reward(DecInputData)
        action_reward = self.action_reward(DecInputData)
        result_reward = self.result_reward(result)
        return state_reward + action_reward + result_reward






