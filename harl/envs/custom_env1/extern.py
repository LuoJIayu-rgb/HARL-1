import math
import numpy as np
# from AirCombat_demo import RedDecInput
from collections import defaultdict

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


class ObservationProcessor:
    """
    一个经过优化的状态管理器，能够正确处理周期性角度特征，
    并为强化学习智能体提供更有效、更具信息量的状态表示。
    """

    @property
    def dimension(self):
        """返回状态向量的动态维度。"""
        # 将状态向量的构成在此明确列出，便于维护
        self_status_dim = 6
        target_info_dim = 13
        friendly_info_dim = 7
        enemy_plane_warn_dim = 5
        enemy_missile_warn_dim = 6
        time_info_dim = 1
        our_missile_info_dim = 3
        target_alive_count_dim = 1
        
        return (
            self_status_dim + 
            target_info_dim + 
            friendly_info_dim + 
            enemy_plane_warn_dim + 
            enemy_missile_warn_dim + 
            time_info_dim + 
            our_missile_info_dim + 
            target_alive_count_dim
        )
    def __init__(self):
        """
        初始化状态管理器。
        """
        # 其实可以在C++环境里定义,无需在python中处理
        self.MissileCnt = 0      # 已发射导弹数量
        self.current_time = 0    # 用于计算no_tar_time
        self.state_history = []  # 用于存储状态历史 (如果需要)
        # 存储两个目标的历史位置
        self.last_enemy_longitude_1 = 0.0
        self.last_enemy_latitude_1 = 0.0
        self.last_enemy_longitude_2 = 0.0
        self.last_enemy_latitude_2 = 0.0
        #  
        # 在 __init__ 末尾新增
        self._last_self_alt = 0.0
        self._last_self_lon = 0.0
        self._last_self_lat = 0.0
        self._last_self_yaw_sin = 0.0
        self._last_self_yaw_cos = 1.0

    
    # ++++++++++++++++ 新增 reset 方法 ++++++++++++++++
    def reset(self):
        """Resets all historical tracking variables to their initial state."""
        self.last_enemy_longitude_1 = 0.0
        self.last_enemy_latitude_1 = 0.0
        self.last_enemy_longitude_2 = 0.0
        self.last_enemy_latitude_2 = 0.0
        self.current_time = 0.0
        self.last_target_time = -100.0
        self.no_tar_time = 0.0
        self.state_history = []  # 用于存储状态历史 (如果需要)

        # 
        # 在 reset() 末尾新增
        self._last_self_alt = 0.0
        self._last_self_lon = 0.0
        self._last_self_lat = 0.0
        self._last_self_yaw_sin = 0.0
        self._last_self_yaw_cos = 1.0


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

    def process(self, Red1_DecInputData):
        """
        从原始输入数据中提取并处理,生成一个适合RL训练的状态向量。
        """
        # 在方法的最开始检查智能体是否存活
        is_alive_flag = not Red1_DecInputData.uavInput.mIsCrash
        if not is_alive_flag:
            # # 如果智能体已死亡，直接返回一个符合维度的全零向量
            # return np.zeros(self.dimension, dtype=np.float32)
            # —— 死亡时：构造中性/冻结观测 —— #
            is_alive = 0.0
            # 自机几何：冻结为上一次有效值（若没有就用 0/中性）
            alt = self._last_self_alt
            longtitude = self._last_self_lon
            latitude = self._last_self_lat
            yaw_sin = self._last_self_yaw_sin
            yaw_cos = self._last_self_yaw_cos

            # 目标相关/威胁相关：用“中性哨兵”
            tar_cnt = 0.0
            tar_alt_1 = tar_alt_2 = 0.0
            planes_dist_1 = planes_dist_2 = 0.0
            relative_bearing_sin_1 = relative_bearing_sin_2 = 0.0
            relative_bearing_cos_1 = relative_bearing_cos_2 = 1.0
            last_enemy_bearing_sin_1 = last_enemy_bearing_sin_2 = 0.0
            last_enemy_bearing_cos_1 = last_enemy_bearing_cos_2 = 1.0
            plane_warn_cnt = 0.0
            relative_plane_warn_sin = 0.0
            relative_plane_warn_cos = 1.0
            relative_plane_warn_sin_2 = 0.0
            relative_plane_warn_cos_2 = 1.0
            missile_warn_cnt = 0.0
            distance_missile = 0.0
            relative_missile_warn_sin = 0.0
            relative_missile_warn_cos = 1.0
            relative_missile_warn_sin_1 = 0.0
            relative_missile_warn_cos_1 = 1.0
            no_tar_time = 0.0
            # 我方导弹：清零/中性
            self.MissileCnt = 0
            missile_live = 0.0
            missile_open_eye = 0.0

            # —— 关键点：类全局信息仍返回“真实值” —— #
            friend_is_alive = 1.0 if Red1_DecInputData.uavFriInput.isAlive else 0.0
            # # 友军距离/方位：只有友军活着才给，否则中性
            # if friend_is_alive == 1.0 and Red1_DecInputData.uavFriInput.distance_friend > 0:
            #     # 注意：此时本机已死，没有当前 yaw。用上次缓存 yaw 做相对角；若无缓存则中性
            #     azimuth_friend = Red1_DecInputData.uavFriInput.azimuth_friend
            #     if (self._last_self_yaw_sin, self._last_self_yaw_cos) != (0.0, 1.0):
            #         # 用缓存的 yaw 反推角度（可略），这里直接给中性更稳
            #         azimuth_friend_sin, azimuth_friend_cos = 0.0, 1.0
            #     else:
            #         azimuth_friend_sin, azimuth_friend_cos = 0.0, 1.0
            #     distance_friend = Red1_DecInputData.uavFriInput.distance_friend / 120000.0
            # else:
            #     azimuth_friend_sin, azimuth_friend_cos = 0.0, 1.0
            #     distance_friend = 0.0

            azimuth_friend_sin, azimuth_friend_cos = 0.0, 1.0
            distance_friend = 0.0

            friend_target_cnt = Red1_DecInputData.uavFriInput.target_count / 2.0
            friend_target_relative_bearing_sin = 0.0
            friend_target_relative_bearing_cos = 1.0

            # 敌方存活总数：保持真实值（不要清零）
            tar_alive_cnt = Red1_DecInputData.uavInput.tAliveCnt / 2.0

            red1_state = [
                # 自身状态
                is_alive, alt, longtitude, latitude, yaw_sin, yaw_cos,
                # 目标信息
                tar_cnt, tar_alt_1, tar_alt_2, planes_dist_1, planes_dist_2,
                relative_bearing_sin_1, relative_bearing_cos_1,
                relative_bearing_sin_2, relative_bearing_cos_2,
                last_enemy_bearing_sin_1, last_enemy_bearing_cos_1,
                last_enemy_bearing_sin_2, last_enemy_bearing_cos_2,
                # 友方信息
                friend_is_alive, azimuth_friend_sin, azimuth_friend_cos,
                distance_friend, friend_target_cnt,
                friend_target_relative_bearing_sin, friend_target_relative_bearing_cos,
                # 敌机告警
                plane_warn_cnt, relative_plane_warn_sin, relative_plane_warn_cos,
                relative_plane_warn_sin_2, relative_plane_warn_cos_2,
                # 导弹告警
                missile_warn_cnt, distance_missile, relative_missile_warn_sin, relative_missile_warn_cos,
                relative_missile_warn_sin_1, relative_missile_warn_cos_1,
                # 时间
                no_tar_time,
                # 我方导弹
                self.MissileCnt / 12.0, missile_live, missile_open_eye,
                # 敌方存活目标数（全局）
                tar_alive_cnt
            ]
            return red1_state

        
        # === 1. 无人机自身状态 ===
        is_alive = 1.0 if not Red1_DecInputData.uavInput.mIsCrash else 0.0
        alt = Red1_DecInputData.uavInput.mAltitude / 16000.0
        longtitude = (Red1_DecInputData.uavInput.mLongitude - 117) / 3  # 在区域内归一化
        latitude = (Red1_DecInputData.uavInput.mLatitude - 23) / 3

        # 获取并编码绝对航向角 (这对于理解全局方向可能有用)
        yaw_deg = Red1_DecInputData.uavInput.mYaw
        yaw_sin, yaw_cos = self._encode_angle_to_sin_cos(yaw_deg)

        # 活体：更新“上一次有效自机几何”缓存
        self._last_self_alt = alt
        self._last_self_lon = longtitude
        self._last_self_lat = latitude
        self._last_self_yaw_sin = yaw_sin
        self._last_self_yaw_cos = yaw_cos

        # === 2. 目标相关状态 ===
        tar_cnt = Red1_DecInputData.radarInput.targetCnt / 2.0
        if tar_cnt > 0:
            # 处理多个目标，最多考虑前两个目标
            # 初始化两个目标的相对角度和距离信息
            tar_alt_1, tar_alt_2 = 0.0, 0.0
            planes_dist_1, planes_dist_2 = 0.0, 0.0
            relative_bearing_sin_1, relative_bearing_cos_1 = 0.0, 1.0
            relative_bearing_sin_2, relative_bearing_cos_2 = 0.0, 1.0
            
            # 获取第一个目标的信息
            if Red1_DecInputData.radarInput.targetCnt > 0:
                target_data_1 = Red1_DecInputData.targetInput[0]
                tar_alt_1 = target_data_1.tAltitutde / 16000.0
                planes_dist_1 = DisOfTwoPoint(Red1_DecInputData.uavInput.mLongitude, Red1_DecInputData.uavInput.mLatitude,
                                            target_data_1.tLongitude, target_data_1.tLatitude) / 120000.0

                # 计算并编码与第一个目标的相对方位角
                bearing_deg_1 = Cal_Heading_T(Red1_DecInputData.uavInput.mLongitude, Red1_DecInputData.uavInput.mLatitude,
                                            target_data_1.tLongitude, target_data_1.tLatitude)
                relative_bearing_deg_1 = self._calculate_relative_angle(yaw_deg, bearing_deg_1)
                relative_bearing_sin_1, relative_bearing_cos_1 = self._encode_angle_to_sin_cos(relative_bearing_deg_1)
                # 更新第一个敌机历史位置
                self.last_enemy_longitude_1 = target_data_1.tLongitude
                self.last_enemy_latitude_1 = target_data_1.tLatitude
            
            # 获取第二个目标的信息（如果存在）
            if Red1_DecInputData.radarInput.targetCnt > 1:
                target_data_2 = Red1_DecInputData.targetInput[1]
                tar_alt_2 = target_data_2.tAltitutde / 16000.0
                planes_dist_2 = DisOfTwoPoint(Red1_DecInputData.uavInput.mLongitude, Red1_DecInputData.uavInput.mLatitude,
                                            target_data_2.tLongitude, target_data_2.tLatitude) / 120000.0

                # 计算并编码与第二个目标的相对方位角
                bearing_deg_2 = Cal_Heading_T(Red1_DecInputData.uavInput.mLongitude, Red1_DecInputData.uavInput.mLatitude,
                                            target_data_2.tLongitude, target_data_2.tLatitude)
                relative_bearing_deg_2 = self._calculate_relative_angle(yaw_deg, bearing_deg_2)
                relative_bearing_sin_2, relative_bearing_cos_2 = self._encode_angle_to_sin_cos(relative_bearing_deg_2)
                # 更新第二个敌机历史位置
                self.last_enemy_longitude_2 = target_data_2.tLongitude
                self.last_enemy_latitude_2 = target_data_2.tLatitude
            elif Red1_DecInputData.radarInput.targetCnt == 1:
                # 如果只有第一个目标，将第二个目标的历史位置设为与第一个相同
                self.last_enemy_longitude_2 = target_data_1.tLongitude
                self.last_enemy_latitude_2 = target_data_1.tLatitude
                
            # 使用第一个目标作为主要目标
            tar_alt = tar_alt_1
            planes_dist = planes_dist_1
            relative_bearing_sin, relative_bearing_cos = relative_bearing_sin_1, relative_bearing_cos_1
            
            self.current_time = Red1_DecInputData.uavInput.battlefieldtime
        else:
            # 如果没有目标，设置默认值
            tar_alt = 0.0
            planes_dist = 0.0
            # 默认相对角度为0 (目标在正前方)，编码后 sin=0, cos=1
            relative_bearing_sin, relative_bearing_cos = 0.0, 1.0
            # 其他目标信息也设为默认值
            tar_alt_1, tar_alt_2 = 0.0, 0.0
            planes_dist_1, planes_dist_2 = 0.0, 0.0
            relative_bearing_sin_1, relative_bearing_cos_1 = 0.0, 1.0
            relative_bearing_sin_2, relative_bearing_cos_2 = 0.0, 1.0

        # === 3. 历史敌机方位计算 ===
        last_enemy_bearing_sin_1, last_enemy_bearing_cos_1 = 0.0, 1.0
        last_enemy_bearing_sin_2, last_enemy_bearing_cos_2 = 0.0, 1.0
        if self.last_enemy_longitude_1 != 0.0:
            last_enemy_bearing_1 = Cal_Heading_T(Red1_DecInputData.uavInput.mLongitude, Red1_DecInputData.uavInput.mLatitude,
                                            self.last_enemy_longitude_1, self.last_enemy_latitude_1)
            last_relative_bearing_deg_1 = self._calculate_relative_angle(yaw_deg, last_enemy_bearing_1)
            last_enemy_bearing_sin_1, last_enemy_bearing_cos_1 = self._encode_angle_to_sin_cos(last_relative_bearing_deg_1)
        
        if self.last_enemy_longitude_2 != 0.0:
            last_enemy_bearing_2 = Cal_Heading_T(Red1_DecInputData.uavInput.mLongitude, Red1_DecInputData.uavInput.mLatitude,
                                            self.last_enemy_longitude_2, self.last_enemy_latitude_2)
            last_relative_bearing_deg_2 = self._calculate_relative_angle(yaw_deg, last_enemy_bearing_2)
            last_enemy_bearing_sin_2, last_enemy_bearing_cos_2 = self._encode_angle_to_sin_cos(last_relative_bearing_deg_2)

        no_tar_time = (Red1_DecInputData.uavInput.battlefieldtime - self.current_time) / 800.0

        # === 3. 友方信息 ===
        friend_is_alive = 1.0 if Red1_DecInputData.uavFriInput.isAlive else 0.0
        if friend_is_alive == 1.0:
            azimuth_friend = Red1_DecInputData.uavFriInput.azimuth_friend
            relative_friend_azimuth = self._calculate_relative_angle(yaw_deg, azimuth_friend)
            azimuth_friend_sin, azimuth_friend_cos = self._encode_angle_to_sin_cos(relative_friend_azimuth)
            distance_friend = Red1_DecInputData.uavFriInput.distance_friend / 120000.0
        else:
            azimuth_friend_sin, azimuth_friend_cos = 0.0, 1.0
            distance_friend = 0.0
        # ++++++++ 新增：友方目标信息处理 ++++++++
        # 初始化默认值 (表示友方无有效目标)
        friend_target_relative_bearing_sin = 0.0
        friend_target_relative_bearing_cos = 1.0 # 默认指向正前方
        friend_target_cnt = Red1_DecInputData.uavFriInput.target_count / 2

        # 检查友方是否有探测到目标 (这是我们之前在C++中添加的)
        if Red1_DecInputData.uavFriInput.target_count > 0:
            # 获取友方探测到的第一个目标的经纬度
            friend_target_lon = Red1_DecInputData.uavFriInput.target_longitude[0]
            friend_target_lat = Red1_DecInputData.uavFriInput.target_latitude[0]

            # 仅在友方目标坐标有效时进行计算
            if friend_target_lon != 0 and friend_target_lat != 0:
                # 计算本机到友方目标的绝对方位角
                abs_bearing_to_friend_target = Cal_Heading_T(
                    Red1_DecInputData.uavInput.mLongitude,
                    Red1_DecInputData.uavInput.mLatitude,
                    friend_target_lon,
                    friend_target_lat
                )

                # 计算并编码相对于本机航向的方位角
                relative_bearing_to_friend_target = self._calculate_relative_angle(
                    yaw_deg, 
                    abs_bearing_to_friend_target
                )
                friend_target_relative_bearing_sin, friend_target_relative_bearing_cos = self._encode_angle_to_sin_cos(relative_bearing_to_friend_target)

        # === 4. 威胁告警状态 (敌机) ===
        plane_warn_cnt = Red1_DecInputData.radarInput.warnCnt / 2.0
        if plane_warn_cnt > 0:
            # 处理多个敌机威胁，最多考虑前两个威胁目标
            # 初始化两个威胁目标的相对角度信息
            relative_plane_warn_sin_1, relative_plane_warn_cos_1 = 0.0, 1.0
            relative_plane_warn_sin_2, relative_plane_warn_cos_2 = 0.0, 1.0
            
            # 获取第一个威胁目标的信息
            plane_warn_abs_angle_deg_1 = Red1_DecInputData.electronicPlaneInput[0].hTargetAngle
            relative_plane_warn_deg_1 = self._calculate_relative_angle(yaw_deg, plane_warn_abs_angle_deg_1)
            relative_plane_warn_sin_1, relative_plane_warn_cos_1 = self._encode_angle_to_sin_cos(relative_plane_warn_deg_1)
            
            # 获取第二个威胁目标的信息（如果存在）
            if Red1_DecInputData.radarInput.warnCnt > 1:
                plane_warn_abs_angle_deg_2 = Red1_DecInputData.electronicPlaneInput[1].hTargetAngle
                relative_plane_warn_deg_2 = self._calculate_relative_angle(yaw_deg, plane_warn_abs_angle_deg_2)
                relative_plane_warn_sin_2, relative_plane_warn_cos_2 = self._encode_angle_to_sin_cos(relative_plane_warn_deg_2)
                
            # 使用最近或最危险的威胁作为主要威胁
            relative_plane_warn_sin, relative_plane_warn_cos = relative_plane_warn_sin_1, relative_plane_warn_cos_1
        else:
            # 无告警时，默认威胁在正前方
            relative_plane_warn_sin, relative_plane_warn_cos = 0.0, 1.0
            relative_plane_warn_sin_1, relative_plane_warn_cos_1 = 0.0, 1.0
            relative_plane_warn_sin_2, relative_plane_warn_cos_2 = 0.0, 1.0

        # === 5. 威胁告警状态 (来袭导弹) ===
        missile_warn_cnt = Red1_DecInputData.electronicMissileInput.MisslesWarnCnt / 4.0
        distance_missile = 0.0
        # 默认威胁在正前方
        relative_missile_warn_sin, relative_missile_warn_cos = 0.0, 1.0
        relative_missile_warn_sin_1, relative_missile_warn_cos_1 = 0.0, 1.0
        relative_missile_warn_sin_2, relative_missile_warn_cos_2 = 0.0, 1.0
        
        # 处理多个导弹威胁，最多考虑前两个威胁目标
        missile_threats = []
        for i in range(6):
            if Red1_DecInputData.electronicMissileInput.hTargetAngle[i] != 0:
                missile_threats.append({
                    'angle': Red1_DecInputData.electronicMissileInput.hTargetAngle[i],
                    'distance': Red1_DecInputData.electronicMissileInput.distance_to_target[i]
                })
        
        # 按距离排序，优先考虑最近的威胁
        missile_threats.sort(key=lambda x: x['distance'])
        
        if len(missile_threats) > 0:
            # 最近的导弹威胁作为主要威胁
            missile_warn_abs_angle_deg = missile_threats[0]['angle']
            relative_missile_warn_deg = self._calculate_relative_angle(yaw_deg, missile_warn_abs_angle_deg)
            relative_missile_warn_sin, relative_missile_warn_cos = self._encode_angle_to_sin_cos(relative_missile_warn_deg)
            distance_missile = missile_threats[0]['distance'] / 60000.0
            
            # 第一个额外威胁
            if len(missile_threats) > 1:
                missile_warn_abs_angle_deg_1 = missile_threats[1]['angle']
                relative_missile_warn_deg_1 = self._calculate_relative_angle(yaw_deg, missile_warn_abs_angle_deg_1)
                relative_missile_warn_sin_1, relative_missile_warn_cos_1 = self._encode_angle_to_sin_cos(relative_missile_warn_deg_1)

            # 第二个额外威胁
            if len(missile_threats) > 2:
                missile_warn_abs_angle_deg_2 = missile_threats[2]['angle']
                relative_missile_warn_deg_2 = self._calculate_relative_angle(yaw_deg, missile_warn_abs_angle_deg_2)
                relative_missile_warn_sin_2, relative_missile_warn_cos_2 = self._encode_angle_to_sin_cos(relative_missile_warn_deg_2)

        # === 6. 我方导弹状态(# 找到第一个活着的导弹就跳出) ===
        missile_live = 0.0
        missile_open_eye = 0.0
        self.MissileCnt = 0
        for i in range(12):
            if Red1_DecInputData.missileInput.misIsLive[i]:
                self.MissileCnt = i + 1
                missile_live = 1.0
                missile_open_eye = float(Red1_DecInputData.missileInput.misIsOpenEye[i])
                break # 找到第一个活着的导弹就跳出
        # 补丁    
        if Red1_DecInputData.uavInput.mIsCrash:
            last_enemy_bearing_sin_1, last_enemy_bearing_cos_1 = 0.0, 1.0
            last_enemy_bearing_sin_2, last_enemy_bearing_cos_2 = 0.0, 1.0
            azimuth_friend_sin, azimuth_friend_cos = 0.0, 1.0
            no_tar_time = 0.0
        # 目标存活数量（全局）
        tar_alive_cnt = Red1_DecInputData.uavInput.tAliveCnt / 2


        # === 6. 组合最终的状态向量(19) ===
        red1_state = [
            # 自身状态 (4个)
            is_alive,
            alt,
            longtitude,             # 新增
            latitude,
            yaw_sin,                # 替换 yaw
            yaw_cos,                # 新增
            # 目标信息 (13个),无目标默认为0
            tar_cnt,
            tar_alt_1,              # 第一目标高度
            tar_alt_2,              # 第二目标高度
            planes_dist_1,          # 第一目标距离
            planes_dist_2,          # 第二目标距离
            relative_bearing_sin_1, # 第一目标方位sin
            relative_bearing_cos_1, # 第一目标方位cos
            relative_bearing_sin_2, # 第二目标方位sin
            relative_bearing_cos_2, # 第二目标方位cos
            last_enemy_bearing_sin_1, # 历史第一个目标方位sin
            last_enemy_bearing_cos_1, # 历史第一个目标方位cos
            last_enemy_bearing_sin_2, # 历史第二个目标方位sin
            last_enemy_bearing_cos_2, # 历史第二个目标方位cos
            # 友方信息 (7个)
            friend_is_alive,
            azimuth_friend_sin,
            azimuth_friend_cos,
            distance_friend,
            friend_target_cnt,
            friend_target_relative_bearing_sin,
            friend_target_relative_bearing_cos,
            # 敌机告警信息 (3个)
            plane_warn_cnt,
            relative_plane_warn_sin,    # 主要威胁sin
            relative_plane_warn_cos,    # 主要威胁cos
            relative_plane_warn_sin_2,
            relative_plane_warn_cos_2,
            # 敌方导弹告警信息 (6个)
            missile_warn_cnt,
            distance_missile,
            relative_missile_warn_sin,      # 主要威胁sin
            relative_missile_warn_cos,      # 主要威胁cos
            relative_missile_warn_sin_1,    # 第一威胁sin
            relative_missile_warn_cos_1,    # 第一威胁cos
            # 时间信息 (1个)
            no_tar_time,
            # 我方导弹信息 (3个)
            self.MissileCnt / 12.0,
            missile_live,
            missile_open_eye,
            # 敌方存活目标数(全局)
            tar_alive_cnt
        ]
        return red1_state

# --- 新增的全局状态处理器 ---
class GlobalStateProcessor:
    """
    负责将C++的原始全局状态，处理成一个以我方团队为中心的、相对的全局状态向量。
    """
    def __init__(self):
        # 预定义常量
        self.MAX_ALTITUDE = 16000.0
        self.MAX_DISTANCE = 150000.0
        # 2 * (我机信息) + 2 * (敌机相对我机1) + 2 * (敌机相对我机2) + 2 * (我机1的导弹威胁) + 2 * (我机2的导弹威胁)
        # 我机信息: 1 alive + 1 alt + 1 lon + 1 lat + 2 yaw = 6
        # 敌机相对信息: 1 alive + 1 rel_dist + 2 rel_bearing = 4
        # 导弹威胁信息: 1 valid + 1 rel_dist + 2 rel_bearing + 1 radar_state = 5
        # 总维度: 2*6 (我机) + 2*4 (敌机vs我机1) + 2*4 (敌机vs我机2) + 2*5 (导弹vs我机1) + 2*5 (导弹vs我机2) = 12 + 8 + 8 + 8 + 8 = 48
        self.state_size = 48

        # NEW: 缓存每架飞机“最后一次存活时”的几何/航向（冻结死亡态使用）
        self._last_pose = {}  # {plane_id: {"lon":..., "lat":..., "alt":..., "yaw_sin":..., "yaw_cos":...}}

    def _calculate_relative_angle(self, base_angle_deg, target_angle_deg):
        """计算相对角度 [-180, 180]"""
        relative_angle = target_angle_deg - base_angle_deg
        return (relative_angle + 180) % 360 - 180

    def _encode_angle_to_sin_cos(self, angle_deg):
        """将角度编码为 sin 和 cos 值"""
        rad = math.radians(angle_deg)
        return math.sin(rad), math.cos(rad)

    def process(self, global_state_from_cpp):
        """
        处理 C++ 传来的 GlobalState_S 对象，并为死亡单位进行彻底的“置零”处理。
        """
        state_vector = []
        
        all_planes = global_state_from_cpp.planes
        all_missiles = global_state_from_cpp.missiles
        
        my_planes = [all_planes[0], all_planes[1]]
        enemy_planes = [all_planes[2], all_planes[3]]

        # === 1. 我方飞机 (red_1, red_2) 的自身信息 ===
        for my_plane in my_planes:
            # ++++++++++++++++ 核心改动 (1/4) ++++++++++++++++
            if my_plane.is_alive:
                longitude = (my_plane.longitude - 117) / 3
                latitude = (my_plane.latitude - 23) / 3
                altitude = my_plane.altitude / self.MAX_ALTITUDE
                yaw_sin, yaw_cos = self._encode_angle_to_sin_cos(my_plane.yaw)

                # NEW: 存活时更新缓存
                self._last_pose[my_plane.id] = {
                    "lon": longitude, "lat": latitude, "alt": altitude,
                    "yaw_sin": yaw_sin, "yaw_cos": yaw_cos
                }

                state_vector.extend([1.0, longitude, latitude, altitude, yaw_sin, yaw_cos])
            else:
                # NEW: 死亡时使用“最后一次有效值”冻结（若无缓存则回退到中性值）
                p = self._last_pose.get(my_plane.id, None)
                if p is None:
                    # 没有缓存就给中性几何/朝向（不再全 0）
                    frozen_lon, frozen_lat, frozen_alt = 0.0, 0.0, 0.0
                    frozen_yaw_sin, frozen_yaw_cos = 0.0, 1.0
                else:
                    frozen_lon, frozen_lat, frozen_alt = p["lon"], p["lat"], p["alt"]
                    frozen_yaw_sin, frozen_yaw_cos     = p["yaw_sin"], p["yaw_cos"]

                state_vector.extend([0.0, frozen_lon, frozen_lat, frozen_alt, frozen_yaw_sin, frozen_yaw_cos])
            # ++++++++++++++++++++++++++++++++++++++++++++++++

        # === 2. 所有敌机相对于我方各飞机的几何信息 ===
        for my_plane in my_planes:
            for enemy_plane in enemy_planes:
                # ++++++++++++++++ 核心改动 (2/4) ++++++++++++++++
                # 只有在我机和敌机都存活时，才计算有效信息
                if my_plane.is_alive and enemy_plane.is_alive:
                    dist = DisOfTwoPoint(my_plane.longitude, my_plane.latitude,
                                         enemy_plane.longitude, enemy_plane.latitude)
                    relative_distance = dist / self.MAX_DISTANCE
                    abs_bearing = Cal_Heading_T(my_plane.longitude, my_plane.latitude,
                                                enemy_plane.longitude, enemy_plane.latitude)
                    rel_bearing = self._calculate_relative_angle(my_plane.yaw, abs_bearing)
                    relative_bearing_sin, relative_bearing_cos = self._encode_angle_to_sin_cos(rel_bearing)
                    # 存活的敌机相对信息
                    state_vector.extend([1.0, relative_distance, relative_bearing_sin, relative_bearing_cos])
                else:
                    # 只要有一方死亡，这组相对关系的所有特征都置零 (除了敌机自身的存活状态)
                    enemy_is_alive = 1.0 if enemy_plane.is_alive else 0.0
                    state_vector.extend([enemy_is_alive, 0.0, 0.0, 1.0])
                # ++++++++++++++++++++++++++++++++++++++++++++++++

        # === 3. 所有敌方导弹相对于我方各飞机的告警信息 ===
        for my_plane in my_planes:
            # ++++++++++++++++ 核心改动 (3/4) ++++++++++++++++
            # 如果我机已死亡，所有针对它的导弹威胁信息也无意义，直接置零
            if not my_plane.is_alive:
                # 2个威胁 * 5个特征 = 10个零
                state_vector.extend([0.0] * 10)
                continue # 跳过对此飞机的后续计算
            # ++++++++++++++++++++++++++++++++++++++++++++++++

            incoming_missiles = []
            # (这部分逻辑和之前一样，搜集所有以本机为目标的、存活的敌方导弹)
            for missile in all_missiles:
                if missile.is_alive and missile.target_id == my_plane.id:
                    dist = DisOfTwoPoint(my_plane.longitude, my_plane.latitude,
                                            missile.longitude, missile.latitude)
                    abs_bearing = Cal_Heading_T(my_plane.longitude, my_plane.latitude,
                                                missile.longitude, missile.latitude)
                    incoming_missiles.append({
                        'dist': dist, 
                        'bearing': abs_bearing,
                        'radar_state': float(missile.radar_state)
                    })
            
            incoming_missiles.sort(key=lambda m: m['dist'])
            
            # ++++++++++++++++ 核心改动 (4/4) ++++++++++++++++
            for i in range(2): # 最多记录两个威胁
                if i < len(incoming_missiles):
                    threat = incoming_missiles[i]
                    relative_distance = threat['dist'] / self.MAX_DISTANCE
                    rel_bearing = self._calculate_relative_angle(my_plane.yaw, threat['bearing'])
                    relative_bearing_sin, relative_bearing_cos = self._encode_angle_to_sin_cos(rel_bearing)
                    radar_state = threat['radar_state']
                    # 存在有效威胁
                    state_vector.extend([1.0, relative_distance, relative_bearing_sin, relative_bearing_cos, radar_state])
                else:
                    # 不存在有效威胁，所有特征置零
                    state_vector.extend([0.0, 0.0, 0.0, 1.0, 0.0])
            # ++++++++++++++++++++++++++++++++++++++++++++++++
            
        return np.array(state_vector, dtype=np.float32)

class RewardCalculator:
    """
    奖励 = 0.5 * 动作事件奖 + 1.0 * PBRS塑形 + 1.0 * 终局团队奖
    - 个人坠毁: 一次性罚并将后续过程(动作+塑形)归零；但仍拿团队终局奖
    - 扫描: 仅对“首次发现某目标ID”加分，避免刷分
    - 躲避: 告警下降且几何更安全(最近导弹更远 或 方位更接近90°侧向)
    - 击杀: 团队共享 + 个人近因加成(近3秒内我方导弹开眼)
    """
    def __init__(self):
        # —— 事件记忆 —— #
        self.has_failed = False
        self.last_enemy_alive_count = 2
        self.last_missile_warn_cnt = 0
        self._seen_ids = set()                 # 首次发现去重
        self._last_time = None
        self._last_open_eye_time = -1e9        # 最近一次“我方导弹开眼”的时间
        self._prev_msl_min_dist = None         # 上一步最近导弹距离
        self._prev_msl_side_score = None       # 上一步“侧向程度”(越接近90越好)
        # —— 发弹奖励相关 —— #
        self._last_live_msl_cnt = 0     # 上一步处于live状态的自导弹数量
        self._launch_bonus_acc = 0.0    # 本局已累计的发弹奖励（软上限）

        # —— PBRS —— #
        self._phi_last = 0.0
        self._track_dwell = defaultdict(float) # 各目标ID稳定跟踪时间(秒)

        # NEW: 历史目标位置记忆 (用于丢失目标后的搜索引导)
        self._last_target_pos = None
    
    def reset(self):
        """重置所有用于追踪历史信息的内部变量。"""
        self.has_failed = False
        self.last_enemy_alive_count = 2
        self.last_missile_warn_cnt = 0
        self._seen_ids = set()
        self._last_time = None
        self._last_open_eye_time = -1e9
        self._prev_msl_min_dist = None
        self._prev_msl_side_score = None
        self._phi_last = 0.0
        self._track_dwell = defaultdict(float)
        self._last_live_msl_cnt = 0
        self._launch_bonus_acc = 0.0    
        self._last_target_pos = None

    # ---------- 小工具 ---------- #
    @staticmethod
    def _rel_angle_deg(base_deg, tgt_deg):
        return (tgt_deg - base_deg + 180) % 360 - 180

    def _nearest_target(self, D):
        """返回(最近目标id, 距离, 与机头的相对角abs值)；若无目标返回(None, None, None)"""
        if D.radarInput.targetCnt <= 0 or len(D.targetInput) == 0:
            return None, None, None
        yaw = D.uavInput.mYaw
        best = (None, None, None)
        min_d = 1e18
        for t in D.targetInput:
            if getattr(t, "tID", 0) == 0:
                continue
            d = DisOfTwoPoint(D.uavInput.mLongitude, D.uavInput.mLatitude, t.tLongitude, t.tLatitude)
            if d < min_d:
                min_d = d
                brg = Cal_Heading_T(D.uavInput.mLongitude, D.uavInput.mLatitude, t.tLongitude, t.tLatitude)
                az = abs(self._rel_angle_deg(yaw, brg))
                best = (t.tID, d, az)
        return best

    def _nearest_incoming_missile(self, D):
        """返回(最近导弹距离, 与机头的相对角abs值)，若无威胁返回(None, None)"""
        if D.electronicMissileInput.MisslesWarnCnt <= 0:
            return None, None
        yaw = D.uavInput.mYaw
        md = None
        maz = None
        for i in range(12):
            ang = D.electronicMissileInput.hTargetAngle[i]
            dist = D.electronicMissileInput.distance_to_target[i]
            if dist > 0:
                if (md is None) or (dist < md):
                    md = dist
                    maz = abs(self._rel_angle_deg(yaw, ang))
        return md, maz

    # ---------- PBRS势函数 ---------- #
    def _phi(self, D):
        # 友军数(近似): 自身+友机
        ally_alive = (0 if D.uavInput.mIsCrash else 1) + (1 if D.uavFriInput.isAlive else 0)
        alive_adv = ally_alive - int(D.uavInput.tAliveCnt)  # 敌存活数由接口直接提供

        # 目标稳定跟踪(对当前最近目标的累积dwell，单位秒，归一化到[0,1])
        main_id, _, _ = self._nearest_target(D)
        now_t = float(D.uavInput.battlefieldtime)
        if self._last_time is None:
            self._last_time = now_t
        dt = max(0.0, now_t - self._last_time)
        if main_id is not None:
            self._track_dwell[main_id] += dt
        track_stab = 0.0 if main_id is None else min(self._track_dwell[main_id] / 50.0, 1.0)  # 跟踪50秒达满分

        # 来袭导弹安全裕度(越远越安全)
        m_dist, _ = self._nearest_incoming_missile(D)
        safety = 1.0 if m_dist is None else min(max(m_dist / 40000.0, 0.0), 1.0)

        # 编队/协同(友机距离接近 50km 最优，超出 ±40km 线性降到0)
        d_friend = float(D.uavFriInput.distance_friend)
        if d_friend <= 0:
            formation = 0.5  # 未知时给中性值
        else:
            formation = 1.0 - min(abs(d_friend - 50000.0) / 40000.0, 1.0)

        # 组合势函数：权重可按训练手感微调
        phi = 5 * alive_adv + 6 * track_stab + 3 * safety + 1 * formation
        self._last_time = now_t
        return phi

    def shaping_reward(self, D, gamma=0.99):
        if self.has_failed:
            # 若上一时刻有优势
            if self._phi_last != 0:
                penalty = -self._phi_last
                self._phi_last = 0.0
                return penalty
            return 0.0
        phi = self._phi(D)
        shp = gamma * phi - self._phi_last
        self._phi_last = phi
        return shp

    # ---------- 过程事件奖励 ---------- #
    def action_reward(self, D):
        # 已失败：过程奖归零
        if self.has_failed:
            return 0.0

        # 个体坠毁：一次性惩罚，并将 has_failed 置位
        if D.uavInput.mIsCrash:
            self.has_failed = True
            return -10.0

        r = 0.0

        # (1) 首次发现目标奖励（去刷分）
        if D.radarInput.targetCnt > 0:
            for t in D.targetInput:
                tid = getattr(t, "tID", 0)
                if tid != 0 and tid not in self._seen_ids:
                    self._seen_ids.add(tid)
                    r += 5

        # (0.5) 发弹奖励（防刷版）
        try:
            cur_live = sum(1 for i in range(6) if D.missileInput.misIsLive[i])
        except Exception:
            cur_live = 0

        delta = max(0, cur_live - self._last_live_msl_cnt)  # 本步新增的live弹数
        if delta > 0 and int(D.radarInput.targetCnt) > 0:
            bonus = 0.4 * min(delta, 2)               # 每步最多计2发，0.2/发
            room  = max(0.0, 0.6 - self._launch_bonus_acc)  # 每局软上限≈0.6
            add   = float(min(bonus, room))
            r += add
            self._launch_bonus_acc += add

        self._last_live_msl_cnt = cur_live

        # (2) 躲避奖励：告警下降 + 几何更安全
        cur_warn = int(D.electronicMissileInput.MisslesWarnCnt)
        m_dist, m_az = self._nearest_incoming_missile(D)
        safer = False
        if (m_dist is not None) and (self._prev_msl_min_dist is not None) and (m_dist - self._prev_msl_min_dist >= 1000.0):
            safer = True  # 距离增加≥1km
        side_score = None if m_az is None else math.exp(-((abs(m_az) - 90.0) ** 2) / (2 * 30.0 ** 2))  # 越接近90°越好
        if (side_score is not None) and (self._prev_msl_side_score is not None) and (side_score - self._prev_msl_side_score >= 0.05):
            safer = True
        # if (self.last_missile_warn_cnt > cur_warn) and (not D.uavInput.mIsCrash) and safer:
        # 先不使用安全判定,给予足够探索空间
        if (self.last_missile_warn_cnt > cur_warn) and (not D.uavInput.mIsCrash):
            r += 10 * (self.last_missile_warn_cnt - cur_warn)

        self.last_missile_warn_cnt = cur_warn
        self._prev_msl_min_dist = m_dist if m_dist is not None else self._prev_msl_min_dist
        self._prev_msl_side_score = side_score if side_score is not None else self._prev_msl_side_score

        # (3) 击杀奖励：团队共享 + 个人近因加成
        cur_enemy = int(D.uavInput.tAliveCnt)
        if self.last_enemy_alive_count > cur_enemy:
            kills = self.last_enemy_alive_count - cur_enemy
            # 团队共享（两机都拿）
            r += 10 * kills
            # 个人近因：最近5秒我方导弹曾开启末制导
            now_t = float(D.uavInput.battlefieldtime)
            if now_t - self._last_open_eye_time <= 5.0:
                r += 10 * kills  # 个人加成

            # NEW: 敌机数量减少，说明有敌机坠毁。
            # 为防止“历史位置”指向已坠毁的敌机，此处重置历史位置，强制重新搜索。
            self._last_target_pos = None

        self.last_enemy_alive_count = cur_enemy

        # 记录：是否有“我方导弹开眼”
        for i in range(6):
            try:
                if D.missileInput.misIsLive[i] and D.missileInput.misIsOpenEye[i]:
                    self._last_open_eye_time = float(D.uavInput.battlefieldtime)
                    break
            except Exception:
                break

        # (4) 进攻姿态奖励：无威胁且敌机存活时，鼓励指向敌机（或历史位置）
        # 仅当没有导弹告警且敌方有存活单位时触发
        if D.electronicMissileInput.MisslesWarnCnt <= 0 and D.uavInput.tAliveCnt > 0:
            # 1. 更新历史目标位置 (如果有当前探测到的存活的目标)
            if D.radarInput.targetCnt > 0:
                min_d = 1e18
                best_pos = None
                for t in D.targetInput:
                    if getattr(t, "tID", 0) != 0:
                        d = DisOfTwoPoint(D.uavInput.mLongitude, D.uavInput.mLatitude, t.tLongitude, t.tLatitude)
                        if d < min_d:
                            min_d = d
                            best_pos = (t.tLongitude, t.tLatitude)
                if best_pos is not None:
                    self._last_target_pos = best_pos
            
            # 2. 计算指向奖励(无目标时)
            if self._last_target_pos is not None and D.radarInput.targetCnt == 0:
                t_lon, t_lat = self._last_target_pos
                # 计算本机到目标的方位角
                bearing = Cal_Heading_T(D.uavInput.mLongitude, D.uavInput.mLatitude, t_lon, t_lat)
                # 计算相对夹角 (0~180)
                rel_angle = abs(self._rel_angle_deg(D.uavInput.mYaw, bearing))
                
                # 奖励函数设计：
                # 使用余弦函数，正对(0度)得满分，背对(180度)得0分
                # 0.05 * (1 + cos(theta)) -> range [0, 0.1]
                # 这是一个稠密奖励，每步都给
                r += 0.05 * (1.0 + math.cos(math.radians(rel_angle)))

        return r

    # ---------- 终局团队奖励 ---------- #
    def result_reward(self, result):
        # +5 胜；-5 负；-5 超时
        if result != 0:
            if result == 1:     # 胜
                return 10.0
            else:               # 负,超时
                return -5.0
        return 0.0

    # ---------- 汇总 ---------- #
    def all_reward(self, D, result):
        # 重要：你原来把 state_reward 注释掉了；这里用 PBRS 的 shaping_reward 替代并启用
        a = self.action_reward(D)
        s = self.shaping_reward(D)   # PBRS
        z = self.result_reward(result)
        # 建议：过程(动作+塑形)累计 < 终局胜利奖的大约 40
        return 1.0 * a + 1.0 * s + 1.0 * z


class SMACStyleRewardCalculator:
    """
    一个模仿SMAC设计的简化奖励计算器。
    - 奖励是团队共享的。
    - 接收最精确的团队存活信息进行计算。
    """
    KILL_REWARD = 2.0
    CRASH_PENALTY = -2.0
    WIN_REWARD = 5.0
    LOSE_PENALTY = -5.0
    
    def __init__(self):
        self.last_enemy_alive_count = 2
        self.last_ally_alive_count = 2

    def reset(self):
        self.last_enemy_alive_count = 2
        self.last_ally_alive_count = 2

    # <<< 核心改动：修改方法签名，使其接收更直接的信息 >>>
    def calculate_reward(self, current_ally_count, current_enemy_count, result):
        step_reward = 0.0

        # --- 击杀奖励 ---
        if self.last_enemy_alive_count > current_enemy_count:
            kills = self.last_enemy_alive_count - current_enemy_count
            step_reward += self.KILL_REWARD * kills
        self.last_enemy_alive_count = current_enemy_count

        # --- 我方坠毁惩罚 ---
        if self.last_ally_alive_count > current_ally_count:
            crashes = self.last_ally_alive_count - current_ally_count
            step_reward += self.CRASH_PENALTY * crashes
            # print(f"--------- 我方成员数量从 {self.last_ally_alive_count} 减少到 {current_ally_count} -----------")
        self.last_ally_alive_count = current_ally_count

        # --- 终局奖励 ---
        terminal_reward = 0.0
        if result != 0:
            if result == 1:
                terminal_reward = self.WIN_REWARD
            else:
                terminal_reward = self.LOSE_PENALTY

        return step_reward + terminal_reward
