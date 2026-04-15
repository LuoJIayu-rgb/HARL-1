#include "../Tools/interface.h"
#include "../Control/flyPID.h"
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <array>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <cstring>
#include <string>
#include <cstdio>
#include <vector>

namespace py = pybind11;

namespace {
constexpr int kPlaneCount = 3;
constexpr int kRedCount = 2;
constexpr int kObsDim = 18;
constexpr int kPerPlaneStateDim = 12;
constexpr int kGlobalStateDim = kPlaneCount * kPerPlaneStateDim + 1;
constexpr double kPi = 3.14159265358979323846;

PlaneState_S g_planes[kPlaneCount];
std::array<FlightController, kPlaneCount> g_controllers;
std::array<double, kPlaneCount> g_lastFireTime;

enum class BlueMode {
    Search = 0,
    Attack = 1,
    MediumGuidance = 2,
    Evade = 3,
    Detour = 4,
};

struct BlueSituation {
    bool hasTarget = false;
    int targetIdx = -1;
    double targetDist = 1e18;
    double targetBearing = 0.0;
    int missileWarnCnt = 0;
    double nearestMissileDist = 1e18;
    double nearestMissileBearing = 0.0;
};

std::array<BlueMode, kPlaneCount> g_blueModes;
std::array<double, kPlaneCount> g_blueModeUntil;
std::array<int, kPlaneCount> g_blueDetourSide;
std::array<double, kPlaneCount> g_blueLastSeenLon;
std::array<double, kPlaneCount> g_blueLastSeenLat;
std::array<bool, kPlaneCount> g_blueHasLastSeen;
std::array<double, kPlaneCount> g_blueTrackDwellSec;
std::array<double, kPlaneCount> g_blueLastDecisionTime;

constexpr double kTrackRangeM = 85000.0;
constexpr double kFireRangeM = 70000.0;
constexpr double kBlueForceFireRangeM = 80000.0;
constexpr double kRedFireAngleDeg = 30.0;
constexpr double kBlueFireAngleDeg = 30.0;
constexpr double kBlueMidcourseLockMinSec = 1.5;
constexpr double kBlueTrackAngleGateDeg = 40.0;
constexpr double kForcedRadarHBeamWidthDeg = 30.0;

std::array<int, kPlaneCount> kPlaneIds = {10010, 10011, 20010};

bool IsAlive(const PlaneState_S &p) {
    return p._isAlive > 0;
}

double DegToRad(double deg) {
    return deg * kPi / 180.0;
}

double NormalizeAngle180(double angleDeg) {
    while (angleDeg > 180.0) {
        angleDeg -= 360.0;
    }
    while (angleDeg < -180.0) {
        angleDeg += 360.0;
    }
    return angleDeg;
}

double Clamp(double value, double low, double high) {
    return (std::max)(low, (std::min)(high, value));
}

std::string MakeDefaultAcmiPath() {
    std::time_t now = std::time(nullptr);
    std::tm tmUtc;
#ifdef _WIN32
    gmtime_s(&tmUtc, &now);
#else
    gmtime_r(&now, &tmUtc);
#endif

    char timeBuf[64] = {0};
    std::snprintf(timeBuf, sizeof(timeBuf),
                  "st2v1_%04d%02d%02d_%02d%02d%02d.acmi",
                  tmUtc.tm_year + 1900,
                  tmUtc.tm_mon + 1,
                  tmUtc.tm_mday,
                  tmUtc.tm_hour,
                  tmUtc.tm_min,
                  tmUtc.tm_sec);
    return std::string(timeBuf);
}

std::pair<double, double> ProjectLonLat(double lon, double lat, double headingDeg, double distanceM) {
    const double latRad = DegToRad(lat);
    const double eastM = std::sin(DegToRad(headingDeg)) * distanceM;
    const double northM = std::cos(DegToRad(headingDeg)) * distanceM;

    const double dLat = (northM / EARTH_RADIUS) * (180.0 / kPi);
    const double dLon = (eastM / (EARTH_RADIUS * (std::max)(0.2, std::cos(latRad)))) * (180.0 / kPi);

    return {lon + dLon, lat + dLat};
}

double BearingDeg(double lon1, double lat1, double lon2, double lat2) {
    const double y = std::sin(DegToRad(lon2 - lon1)) * std::cos(DegToRad(lat2));
    const double x = std::cos(DegToRad(lat1)) * std::sin(DegToRad(lat2)) -
                     std::sin(DegToRad(lat1)) * std::cos(DegToRad(lat2)) * std::cos(DegToRad(lon2 - lon1));
    return std::atan2(y, x) * 180.0 / kPi;
}

double DistanceMeters(const PlaneState_S &a, const PlaneState_S &b) {
    return GetDistance(a._longitude, a._latitude, b._longitude, b._latitude);
}

bool HasLiveMissile(const PlaneState_S &p) {
    for (int i = 0; i < Max_Missile_Count; ++i) {
        if (p._missileState[i]._missile_live == 1) {
            return true;
        }
    }
    return false;
}

bool HasMidcourseMissile(const PlaneState_S &p) {
    for (int i = 0; i < Max_Missile_Count; ++i) {
        const MissileState_S &m = p._missileState[i];
        if (m._missile_live == 1 && m._radar_state == 0) {
            return true;
        }
    }
    return false;
}

bool HasOpenEyeMissile(const PlaneState_S &p) {
    for (int i = 0; i < Max_Missile_Count; ++i) {
        const MissileState_S &m = p._missileState[i];
        if (m._missile_live == 1 && m._radar_state == 1) {
            return true;
        }
    }
    return false;
}

bool HasLiveMissileOnTarget(const PlaneState_S &p, int targetId) {
    for (int i = 0; i < Max_Missile_Count; ++i) {
        const MissileState_S &m = p._missileState[i];
        if (m._missile_live == 1 && m._targetID == targetId) {
            return true;
        }
    }
    return false;
}

bool HasRadarContactOnTarget(const PlaneState_S &p, int targetId) {
    for (int i = 0; i < p._raderCaptureCount; ++i) {
        if (p._raderCapturePlanesID[i] == targetId) {
            return true;
        }
    }
    return false;
}

void ForceRadarHorizontalBeamWidth(PlaneState_S &p) {
    p._radar_hBeamWidth = kForcedRadarHBeamWidthDeg;
}

void ForceAllRadarHorizontalBeamWidth() {
    for (int i = 0; i < kPlaneCount; ++i) {
        ForceRadarHorizontalBeamWidth(g_planes[i]);
    }
}

void InitOnePlane(PlaneState_S &p,
                  int planeId,
                  int team,
                  double lon,
                  double lat,
                  double alt,
                  double yaw) {
    std::memset(&p, 0, sizeof(PlaneState_S));
    p.init(MAV_RED_2);
    p._planeID = planeId;
    p._team = team;
    p._longitude = lon;
    p._latitude = lat;
    p._altitude = alt;
    p._yaw = yaw;
    p._roll = 0.0;
    p._pitch = 0.0;
    p._targetID = -1;
    p._radarState = 1;
    p._radarMode = RadarMode_E::RM_Normal;
    p._roll_ctrl = 0.2;
    p._pitch_ctrl = 0.2;
    p._yaw_ctrl = 0.2;
    p._throttle = 80;
    p.TAS = 0.0;
    p._isAlive = 1;
    p._equipmentType = FIGHTER_J15;
    p._radar_range = 80000.0;
    p._radar_view_range = 80000.0;
    p._radar_hBeamWidth = kForcedRadarHBeamWidthDeg;
    p._radar_vBeamWidth = 40;
    p._radar_vBeamWidth_upper = 40;
    p._radar_vBeamWidth_below = 40;
    p._radar_all_range = 80000.0;
    p._radar_all_hBeamWidth = 120;
    p._radar_all_vBeamWidth = 0;
    std::strcpy(p._pilot, std::to_string(p._planeID).c_str());
}

void SyncPlanesFromEngine() {
    for (int i = 0; i < kPlaneCount; ++i) {
        const PlaneState_S *p = GetPlaneState(kPlaneIds[i]);
        if (p != nullptr) {
            std::memcpy(&g_planes[i], p, sizeof(PlaneState_S));
        }
    }
}

int FindClosestEnemyIndex(int selfIndex) {
    const int selfTeam = g_planes[selfIndex]._team;
    int bestIdx = -1;
    double bestDist = 1e18;

    for (int i = 0; i < kPlaneCount; ++i) {
        if (i == selfIndex || g_planes[i]._team == selfTeam || !IsAlive(g_planes[i])) {
            continue;
        }
        const double d = DistanceMeters(g_planes[selfIndex], g_planes[i]);
        if (d < bestDist) {
            bestDist = d;
            bestIdx = i;
        }
    }
    return bestIdx;
}

double ComputeBlueTargetThreatScore(int selfIndex, int enemyIndex) {
    const PlaneState_S &self = g_planes[selfIndex];
    const PlaneState_S &enemy = g_planes[enemyIndex];
    const double d = DistanceMeters(self, enemy);
    if (d <= 0.0) {
        return -1e9;
    }

    const double bearing = BearingDeg(self._longitude, self._latitude, enemy._longitude, enemy._latitude);
    const double rel = std::fabs(NormalizeAngle180(bearing - self._yaw));

    // Legacy-like preference: valid BVR distance + small off-boresight.
    const double distScore = std::exp(-std::fabs(d - 50000.0) / 25000.0);
    const double angleScore = (std::max)(0.0, 1.0 - rel / 180.0);
    const double aliveBonus = IsAlive(enemy) ? 0.15 : 0.0;
    return 0.65 * distScore + 0.35 * angleScore + aliveBonus;
}

int SelectBlueTargetByThreat(int selfIndex) {
    int bestIdx = -1;
    double bestScore = -1e18;
    const int selfTeam = g_planes[selfIndex]._team;
    for (int i = 0; i < kPlaneCount; ++i) {
        if (i == selfIndex || g_planes[i]._team == selfTeam || !IsAlive(g_planes[i])) {
            continue;
        }
        const double score = ComputeBlueTargetThreatScore(selfIndex, i);
        if (score > bestScore) {
            bestScore = score;
            bestIdx = i;
        }
    }
    return bestIdx;
}

BlueSituation BuildBlueSituation(int selfIndex) {
    BlueSituation s;
    const PlaneState_S &self = g_planes[selfIndex];

    s.targetIdx = SelectBlueTargetByThreat(selfIndex);
    if (s.targetIdx < 0) {
        s.targetIdx = FindClosestEnemyIndex(selfIndex);
    }
    if (s.targetIdx >= 0) {
        s.hasTarget = true;
        const PlaneState_S &target = g_planes[s.targetIdx];
        s.targetDist = DistanceMeters(self, target);
        s.targetBearing = BearingDeg(self._longitude, self._latitude, target._longitude, target._latitude);
    }

    for (int i = 0; i < kPlaneCount; ++i) {
        if (i == selfIndex || g_planes[i]._team == self._team) {
            continue;
        }
        const PlaneState_S &enemy = g_planes[i];
        for (int m = 0; m < Max_Missile_Count; ++m) {
            const MissileState_S &ms = enemy._missileState[m];
            if (ms._missile_live != 1 || ms._targetID != self._planeID) {
                continue;
            }
            s.missileWarnCnt += 1;
            const double md = GetDistance(self._longitude, self._latitude, ms._longitude, ms._latitude);
            if (md < s.nearestMissileDist) {
                s.nearestMissileDist = md;
                s.nearestMissileBearing = BearingDeg(self._longitude, self._latitude, ms._longitude, ms._latitude);
            }
        }
    }
    return s;
}

void UpdateBlueTrackDwell(int selfIndex, const BlueSituation &s, double nowTime) {
    double dt = nowTime - g_blueLastDecisionTime[selfIndex];
    if (dt < 0.0 || dt > 2.0) {
        dt = 0.0;
    }
    g_blueLastDecisionTime[selfIndex] = nowTime;

    bool trackStable = false;
    if (s.hasTarget) {
        const PlaneState_S &self = g_planes[selfIndex];
        const PlaneState_S &target = g_planes[s.targetIdx];
        const double rel = std::fabs(NormalizeAngle180(
            BearingDeg(self._longitude, self._latitude, target._longitude, target._latitude) - self._yaw));
        trackStable = (s.targetDist <= kTrackRangeM && rel <= kBlueTrackAngleGateDeg);
    }

    if (trackStable) {
        g_blueTrackDwellSec[selfIndex] += dt;
    } else {
        g_blueTrackDwellSec[selfIndex] = 0.0;
    }
}

BlueMode SelectBlueMode(int selfIndex, const BlueSituation &s, double nowTime) {
    const BlueMode cur = g_blueModes[selfIndex];
    const PlaneState_S &self = g_planes[selfIndex];
    if (nowTime < g_blueModeUntil[selfIndex]) {
        return cur;
    }

    if (s.missileWarnCnt > 0) {
        g_blueModeUntil[selfIndex] = nowTime + 4.0;
        return BlueMode::Evade;
    }
    if (!s.hasTarget) {
        if (cur == BlueMode::Detour) {
            g_blueModeUntil[selfIndex] = nowTime + 2.0;
            return BlueMode::Detour;
        }
        return BlueMode::Search;
    }

    if (HasOpenEyeMissile(self)) {
        g_blueModeUntil[selfIndex] = nowTime + 3.0;
        return BlueMode::Detour;
    }

    if (HasMidcourseMissile(self)) {
        // Keep legacy-like datalink behavior: hold stable track for a minimum dwell.
        g_blueModeUntil[selfIndex] = nowTime + 2.0;
        return BlueMode::MediumGuidance;
    }

    return BlueMode::Attack;
}

void UpdateAttackAndFire(int selfIndex, int targetIndex, double nowTime, bool enableFire, double fireAngleDeg) {
    PlaneState_S &self = g_planes[selfIndex];
    self._targetID = -1;
    self._isShoot = false;
    self._radarMode = RadarMode_E::RM_Normal;
    self._radarState = RadarState_E::Scan;

    if (targetIndex < 0 || !IsAlive(self) || !IsAlive(g_planes[targetIndex])) {
        return;
    }

    const double d = DistanceMeters(self, g_planes[targetIndex]);
    self._targetID = g_planes[targetIndex]._planeID;

    const double rel = std::fabs(NormalizeAngle180(
        BearingDeg(self._longitude, self._latitude, g_planes[targetIndex]._longitude, g_planes[targetIndex]._latitude) - self._yaw));

    if (d <= kTrackRangeM) {
        self._radarState = RadarState_E::Track;
    }

    if (self._team == 2) {
        if (!enableFire || self._missileCount <= 0) {
            return;
        }

        if (HasRadarContactOnTarget(self, self._targetID) && d <= kBlueForceFireRangeM) {
            self._radarState = RadarState_E::Track;
            self._isShoot = true;
            g_lastFireTime[selfIndex] = nowTime;
        }
        return;
    }

    // Legacy-style fire gate: range + off-boresight angle.
    if (!enableFire || self._missileCount <= 0 || d > kFireRangeM || rel > fireAngleDeg) {
        return;
    }

    // If blue still has a midcourse missile, require a minimum lock dwell before allowing follow-up shots.
    if (self._team == 2 && HasMidcourseMissile(self) && g_blueTrackDwellSec[selfIndex] < kBlueMidcourseLockMinSec) {
        return;
    }

    // Avoid duplicate shots if a live missile is already guiding to this target.
    if (HasLiveMissileOnTarget(self, self._targetID)) {
        return;
    }

    // Keep the fire cadence conservative to avoid unrealistic missile spam.
    if (nowTime - g_lastFireTime[selfIndex] >= 8.0) {
        self._isShoot = true;
        g_lastFireTime[selfIndex] = nowTime;
    }
}

void ApplyRedAction(int index, double headingDeg, double altitudeM, double tasMps) {
    PlaneState_S &self = g_planes[index];
    if (!IsAlive(self)) {
        return;
    }

    auto target = ProjectLonLat(self._longitude, self._latitude, headingDeg, 12000.0);
    g_controllers[index].run_control(self, target.first, target.second, altitudeM, tasMps, 0.1);
}

void ApplyBluePolicy(int index) {
    PlaneState_S &self = g_planes[index];
    if (!IsAlive(self)) {
        return;
    }

    const double nowTime = self._battleTime;
    const BlueSituation sit = BuildBlueSituation(index);
    UpdateBlueTrackDwell(index, sit, nowTime);
    const BlueMode mode = SelectBlueMode(index, sit, nowTime);
    g_blueModes[index] = mode;

    if (!sit.hasTarget) {
        if (g_blueHasLastSeen[index]) {
            const double toLastSeen = BearingDeg(self._longitude, self._latitude, g_blueLastSeenLon[index], g_blueLastSeenLat[index]);
            if (mode == BlueMode::Detour) {
                const double detourHeading = toLastSeen + g_blueDetourSide[index] * 50.0;
                auto p = ProjectLonLat(self._longitude, self._latitude, detourHeading, 10000.0);
                g_controllers[index].run_control(self, p.first, p.second, 8600.0, 340.0, 0.1);
            } else {
                auto p = ProjectLonLat(self._longitude, self._latitude, toLastSeen, 9000.0);
                g_controllers[index].run_control(self, p.first, p.second, 8500.0, 330.0, 0.1);
            }
        } else {
            auto patrol = ProjectLonLat(self._longitude, self._latitude, self._yaw, 8000.0);
            g_controllers[index].run_control(self, patrol.first, patrol.second, 8500.0, 320.0, 0.1);
        }
        return;
    }

    const PlaneState_S &target = g_planes[sit.targetIdx];
    g_blueHasLastSeen[index] = true;
    g_blueLastSeenLon[index] = target._longitude;
    g_blueLastSeenLat[index] = target._latitude;

    if (mode == BlueMode::Attack) {
        auto chasePoint = ProjectLonLat(self._longitude, self._latitude, sit.targetBearing, 10000.0);
        g_controllers[index].run_control(self, chasePoint.first, chasePoint.second, target._altitude, 340.0, 0.1);
        return;
    }

    if (mode == BlueMode::MediumGuidance) {
        // Keep target near nose and stay stable for datalink-like support.
        auto guidePoint = ProjectLonLat(self._longitude, self._latitude, sit.targetBearing, 9000.0);
        const double guideAlt = Clamp(target._altitude, 5000.0, 11000.0);
        g_controllers[index].run_control(self, guidePoint.first, guidePoint.second, guideAlt, 330.0, 0.1);
        return;
    }

    if (mode == BlueMode::Evade) {
        // Turn out from incoming missile bearing and gain altitude for kinematic defense.
        const double relM = NormalizeAngle180(sit.nearestMissileBearing - self._yaw);
        const double evadeHeading = NormalizeAngle180(self._yaw + (relM >= 0.0 ? -120.0 : 120.0));
        auto evadePoint = ProjectLonLat(self._longitude, self._latitude, evadeHeading, 14000.0);
        const double evadeAlt = Clamp(self._altitude + 1200.0, 3500.0, 12000.0);
        g_controllers[index].run_control(self, evadePoint.first, evadePoint.second, evadeAlt, 380.0, 0.1);
        return;
    }

    // Detour mode: offset heading around target to avoid pure nose-on chases.
    if (g_blueDetourSide[index] == 0) {
        g_blueDetourSide[index] = 1;
    }
    double baseBearing = sit.targetBearing;
    if (!sit.hasTarget && g_blueHasLastSeen[index]) {
        baseBearing = BearingDeg(self._longitude, self._latitude, g_blueLastSeenLon[index], g_blueLastSeenLat[index]);
    }
    const double detourHeading = baseBearing + g_blueDetourSide[index] * 60.0;
    auto detourPoint = ProjectLonLat(self._longitude, self._latitude, detourHeading, 12000.0);
    g_controllers[index].run_control(self, detourPoint.first, detourPoint.second, 9000.0, 350.0, 0.1);
}

std::vector<double> BuildObsArray(int selfIndex) {
    std::vector<double> obs(kObsDim, 0.0);
    auto *out = obs.data();

    const PlaneState_S &self = g_planes[selfIndex];
    const int friendIndex = (selfIndex == 0) ? 1 : 0;

    const int enemyIndex = FindClosestEnemyIndex(selfIndex);
    const bool hasEnemy = enemyIndex >= 0;

    double targetDist = 0.0;
    double targetBearing = 0.0;
    double targetAlive = 0.0;
    if (hasEnemy) {
        const PlaneState_S &enemy = g_planes[enemyIndex];
        targetAlive = IsAlive(enemy) ? 1.0 : 0.0;
        targetDist = DistanceMeters(self, enemy);
        targetBearing = NormalizeAngle180(BearingDeg(self._longitude, self._latitude, enemy._longitude, enemy._latitude) - self._yaw);
    }

    const PlaneState_S &friendPlane = g_planes[friendIndex];
    const bool friendAlive = IsAlive(friendPlane);
    const double friendDist = friendAlive ? DistanceMeters(self, friendPlane) : 0.0;
    const double friendBearing = friendAlive
                                     ? NormalizeAngle180(BearingDeg(self._longitude, self._latitude, friendPlane._longitude, friendPlane._latitude) - self._yaw)
                                     : 0.0;

    out[0] = IsAlive(self) ? 1.0 : 0.0;
    out[1] = self._longitude;
    out[2] = self._latitude;
    out[3] = self._altitude;
    out[4] = self._yaw;
    out[5] = self._pitch;
    out[6] = self._roll;
    out[7] = self.TAS;
    out[8] = static_cast<double>(self._missileCount);
    out[9] = static_cast<double>(self._raderCaptureCount);
    out[10] = targetAlive;
    out[11] = targetDist;
    out[12] = targetBearing;
    out[13] = friendAlive ? 1.0 : 0.0;
    out[14] = friendDist;
    out[15] = friendBearing;
    out[16] = static_cast<double>(self._recvRadarWarnCount);
    out[17] = self._battleTime;

    return obs;
}

std::vector<double> BuildGlobalStateArray() {
    std::vector<double> state(kGlobalStateDim, 0.0);
    auto *out = state.data();

    int off = 0;
    for (int i = 0; i < kPlaneCount; ++i) {
        const PlaneState_S &p = g_planes[i];
        out[off++] = static_cast<double>(p._planeID);
        out[off++] = static_cast<double>(p._team);
        out[off++] = IsAlive(p) ? 1.0 : 0.0;
        out[off++] = p._longitude;
        out[off++] = p._latitude;
        out[off++] = p._altitude;
        out[off++] = p._yaw;
        out[off++] = p._pitch;
        out[off++] = p._roll;
        out[off++] = p.TAS;
        out[off++] = static_cast<double>(p._missileCount);
        out[off++] = static_cast<double>(p._raderCaptureCount);
    }
    out[off] = g_planes[0]._battleTime;

    return state;
}

int ComputeResult() {
    const bool redAlive = IsAlive(g_planes[0]) || IsAlive(g_planes[1]);
    const bool blueAlive = IsAlive(g_planes[2]);

    if (redAlive && !blueAlive && !HasLiveMissile(g_planes[2])) {
        return 1;
    }

    if (!redAlive && blueAlive) {
        return -1;
    }

    if (!redAlive && !blueAlive) {
        return -2;
    }

    if (g_planes[0]._battleTime > 800.0 || g_planes[1]._battleTime > 800.0) {
        return -3;
    }

    return 0;
}

std::tuple<std::vector<double>, std::vector<double>> Init2v1(bool recordFile, const std::string &recordPath) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    const double redLon0 = 118.5 + static_cast<double>(std::rand()) / static_cast<double>(RAND_MAX) * 0.3;
    const double redLat0 = 24.0 + static_cast<double>(std::rand()) / static_cast<double>(RAND_MAX) * 0.4;
    const double redLon1 = redLon0 + static_cast<double>(std::rand()) / static_cast<double>(RAND_MAX) * 0.12;
    const double redLat1 = redLat0 + (static_cast<double>(std::rand()) / static_cast<double>(RAND_MAX) * 0.08 - 0.04);

    InitOnePlane(g_planes[0], 10010, 1, redLon0, redLat0, 8000.0, 90.0);
    InitOnePlane(g_planes[1], 10011, 1, redLon1, redLat1, 8000.0, 90.0);

    const double blueLon = redLon0 + 1.0 + static_cast<double>(std::rand()) / static_cast<double>(RAND_MAX) * 0.2;
    const double blueLat = redLat0 + (static_cast<double>(std::rand()) / static_cast<double>(RAND_MAX) * 0.2 - 0.1);
    InitOnePlane(g_planes[2], 20010, 2, blueLon, blueLat, 8000.0, -90.0);

    for (int i = 0; i < kPlaneCount; ++i) {
        g_lastFireTime[i] = -999.0;
        g_blueModes[i] = BlueMode::Search;
        g_blueModeUntil[i] = -1.0;
        g_blueDetourSide[i] = (i % 2 == 0) ? 1 : -1;
        g_blueLastSeenLon[i] = 0.0;
        g_blueLastSeenLat[i] = 0.0;
        g_blueHasLastSeen[i] = false;
        g_blueTrackDwellSec[i] = 0.0;
        g_blueLastDecisionTime[i] = 0.0;
    }

    if (recordFile) {
        const std::string acmiPath = recordPath.empty() ? MakeDefaultAcmiPath() : recordPath;
        InitEnv(acmiPath.c_str(), g_planes, kPlaneCount);
    } else {
        InitEnv(nullptr, g_planes, kPlaneCount);
    }

    SyncPlanesFromEngine();
    ForceAllRadarHorizontalBeamWidth();
    return std::make_tuple(BuildObsArray(0), BuildObsArray(1));
}

std::tuple<std::vector<double>, std::vector<double>> Step2v1(double heading1,
                                                              double altitude1,
                                                              double tas1,
                                                              double heading2,
                                                              double altitude2,
                                                              double tas2) {
    ApplyRedAction(0, heading1, altitude1, tas1);
    ApplyRedAction(1, heading2, altitude2, tas2);
    ApplyBluePolicy(2);

    const int redTarget0 = FindClosestEnemyIndex(0);
    const int redTarget1 = FindClosestEnemyIndex(1);
    const int blueTarget = FindClosestEnemyIndex(2);

    const double nowTime = g_planes[0]._battleTime;
    UpdateAttackAndFire(0, redTarget0, nowTime, true, kRedFireAngleDeg);
    UpdateAttackAndFire(1, redTarget1, nowTime, true, kRedFireAngleDeg);
    UpdateAttackAndFire(2, blueTarget, nowTime, true, kBlueFireAngleDeg);

    ForceAllRadarHorizontalBeamWidth();

    EnvStep(0.1, g_planes);
    RadarStep(4);
    SyncPlanesFromEngine();

    return std::make_tuple(BuildObsArray(0), BuildObsArray(1));
}

} // namespace

PYBIND11_MODULE(AirCombat_demo_st2v1_fp, m) {
    m.doc() = "state-transition 6v6 backend adapter for HARL 2v1";

    m.def("CEnvInit", &Init2v1,
          py::arg("record_file") = false,
          py::arg("record_path") = "");
    m.def("step", &Step2v1,
          py::arg("heading_1"), py::arg("altitude_1"), py::arg("tas_1"),
          py::arg("heading_2"), py::arg("altitude_2"), py::arg("tas_2"));
    m.def("get_result", &ComputeResult);
    m.def("GetGlobalStateArray", &BuildGlobalStateArray);
    m.def("get_obs_size", []() { return kObsDim; });
    m.def("get_state_size", []() { return kGlobalStateDim; });
    m.def("set_missile_log_enabled", &SetMissileLogEnabled, py::arg("enabled"));
    m.def("close_env", &CloseEnv);
}


