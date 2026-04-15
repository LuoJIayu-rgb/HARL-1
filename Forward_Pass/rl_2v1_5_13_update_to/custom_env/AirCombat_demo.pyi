#
# Automatically generated file, do not edit!
#

from __future__ import annotations
import AirCombat_demo
import typing

__all__ = [
    "CEnvInit",
    "GetInData_Red1",
    "GetInData_Red2",
    "RedDecInput",
    "RedDecOutput",
    "RedElectronicMissileDecInput",
    "RedElectronicPlaneDecInput",
    "RedEnemyDecInput",
    "RedMissileDecInput",
    "RedMissileDecOutput",
    "RedRadarDecInput",
    "RedRadarDecOutput",
    "RedUAVDecInput",
    "RedUAVFriInput",
    "get_result",
    "step"
]


class RedDecInput():
    def __init__(self) -> None: ...
    @property
    def electronicMissileInput(self) -> RedElectronicMissileDecInput:
        """
        :type: RedElectronicMissileDecInput
        """
    @electronicMissileInput.setter
    def electronicMissileInput(self, arg0: RedElectronicMissileDecInput) -> None:
        pass
    @property
    def electronicPlaneInput(self) -> typing.Annotated[list[RedElectronicPlaneDecInput], pybind11_stubgen.typing_ext.FixedSize(2)]:
        """
        :type: typing.Annotated[list[RedElectronicPlaneDecInput], pybind11_stubgen.typing_ext.FixedSize(2)]
        """
    @electronicPlaneInput.setter
    def electronicPlaneInput(self, arg0: typing.Annotated[list[RedElectronicPlaneDecInput], pybind11_stubgen.typing_ext.FixedSize(2)]) -> None:
        pass
    @property
    def missileInput(self) -> RedMissileDecInput:
        """
        :type: RedMissileDecInput
        """
    @missileInput.setter
    def missileInput(self, arg0: RedMissileDecInput) -> None:
        pass
    @property
    def radarInput(self) -> RedRadarDecInput:
        """
        :type: RedRadarDecInput
        """
    @radarInput.setter
    def radarInput(self, arg0: RedRadarDecInput) -> None:
        pass
    @property
    def targetInput(self) -> typing.Annotated[list[RedEnemyDecInput], pybind11_stubgen.typing_ext.FixedSize(2)]:
        """
        :type: typing.Annotated[list[RedEnemyDecInput], pybind11_stubgen.typing_ext.FixedSize(2)]
        """
    @targetInput.setter
    def targetInput(self, arg0: typing.Annotated[list[RedEnemyDecInput], pybind11_stubgen.typing_ext.FixedSize(2)]) -> None:
        pass
    @property
    def uavFriInput(self) -> RedUAVFriInput:
        """
        :type: RedUAVFriInput
        """
    @uavFriInput.setter
    def uavFriInput(self, arg0: RedUAVFriInput) -> None:
        pass
    @property
    def uavInput(self) -> RedUAVDecInput:
        """
        :type: RedUAVDecInput
        """
    @uavInput.setter
    def uavInput(self, arg0: RedUAVDecInput) -> None:
        pass
    pass
class RedDecOutput():
    def __init__(self) -> None: ...
    @property
    def missileCtrl(self) -> RedMissileDecOutput:
        """
        :type: RedMissileDecOutput
        """
    @missileCtrl.setter
    def missileCtrl(self, arg0: RedMissileDecOutput) -> None:
        pass
    @property
    def radarCtrl(self) -> RedRadarDecOutput:
        """
        :type: RedRadarDecOutput
        """
    @radarCtrl.setter
    def radarCtrl(self, arg0: RedRadarDecOutput) -> None:
        pass
    pass
class RedElectronicMissileDecInput():
    def __init__(self) -> None: ...
    @property
    def MisslesWarnCnt(self) -> int:
        """
        :type: int
        """
    @MisslesWarnCnt.setter
    def MisslesWarnCnt(self, arg0: int) -> None:
        pass
    @property
    def distance_to_target(self) -> float:
        """
        :type: float
        """
    @distance_to_target.setter
    def distance_to_target(self, arg0: float) -> None:
        pass
    @property
    def hTargetAngle(self) -> typing.Annotated[list[float], pybind11_stubgen.typing_ext.FixedSize(6)]:
        """
        :type: typing.Annotated[list[float], pybind11_stubgen.typing_ext.FixedSize(6)]
        """
    @hTargetAngle.setter
    def hTargetAngle(self, arg0: typing.Annotated[list[float], pybind11_stubgen.typing_ext.FixedSize(6)]) -> None:
        pass
    pass
class RedElectronicPlaneDecInput():
    def __init__(self) -> None: ...
    @property
    def hTargetAngle(self) -> float:
        """
        :type: float
        """
    @hTargetAngle.setter
    def hTargetAngle(self, arg0: float) -> None:
        pass
    @property
    def tID(self) -> int:
        """
        :type: int
        """
    @tID.setter
    def tID(self, arg0: int) -> None:
        pass
    pass
class RedEnemyDecInput():
    def __init__(self) -> None: ...
    @property
    def infoType(self) -> int:
        """
        :type: int
        """
    @infoType.setter
    def infoType(self, arg0: int) -> None:
        pass
    @property
    def tAltitutde(self) -> float:
        """
        :type: float
        """
    @tAltitutde.setter
    def tAltitutde(self, arg0: float) -> None:
        pass
    @property
    def tID(self) -> int:
        """
        :type: int
        """
    @tID.setter
    def tID(self, arg0: int) -> None:
        pass
    @property
    def tIsAlive(self) -> bool:
        """
        :type: bool
        """
    @tIsAlive.setter
    def tIsAlive(self, arg0: bool) -> None:
        pass
    @property
    def tLatitude(self) -> float:
        """
        :type: float
        """
    @tLatitude.setter
    def tLatitude(self, arg0: float) -> None:
        pass
    @property
    def tLongitude(self) -> float:
        """
        :type: float
        """
    @tLongitude.setter
    def tLongitude(self, arg0: float) -> None:
        pass
    @property
    def tPitch(self) -> float:
        """
        :type: float
        """
    @tPitch.setter
    def tPitch(self, arg0: float) -> None:
        pass
    @property
    def tRoll(self) -> float:
        """
        :type: float
        """
    @tRoll.setter
    def tRoll(self, arg0: float) -> None:
        pass
    @property
    def tVE(self) -> float:
        """
        :type: float
        """
    @tVE.setter
    def tVE(self, arg0: float) -> None:
        pass
    @property
    def tVN(self) -> float:
        """
        :type: float
        """
    @tVN.setter
    def tVN(self, arg0: float) -> None:
        pass
    @property
    def tVS(self) -> float:
        """
        :type: float
        """
    @tVS.setter
    def tVS(self, arg0: float) -> None:
        pass
    @property
    def tYaw(self) -> float:
        """
        :type: float
        """
    @tYaw.setter
    def tYaw(self, arg0: float) -> None:
        pass
    @property
    def tmAzi(self) -> float:
        """
        :type: float
        """
    @tmAzi.setter
    def tmAzi(self, arg0: float) -> None:
        pass
    @property
    def tmDict(self) -> float:
        """
        :type: float
        """
    @tmDict.setter
    def tmDict(self, arg0: float) -> None:
        pass
    @property
    def tmPitch(self) -> float:
        """
        :type: float
        """
    @tmPitch.setter
    def tmPitch(self, arg0: float) -> None:
        pass
    pass
class RedMissileDecInput():
    def __init__(self) -> None: ...
    @property
    def mState(self) -> typing.Annotated[list[int], pybind11_stubgen.typing_ext.FixedSize(6)]:
        """
        :type: typing.Annotated[list[int], pybind11_stubgen.typing_ext.FixedSize(6)]
        """
    @mState.setter
    def mState(self, arg0: typing.Annotated[list[int], pybind11_stubgen.typing_ext.FixedSize(6)]) -> None:
        pass
    @property
    def misIsLive(self) -> typing.Annotated[list[int], pybind11_stubgen.typing_ext.FixedSize(6)]:
        """
        :type: typing.Annotated[list[int], pybind11_stubgen.typing_ext.FixedSize(6)]
        """
    @misIsLive.setter
    def misIsLive(self, arg0: typing.Annotated[list[int], pybind11_stubgen.typing_ext.FixedSize(6)]) -> None:
        pass
    @property
    def misIsOpenEye(self) -> typing.Annotated[list[bool], pybind11_stubgen.typing_ext.FixedSize(6)]:
        """
        :type: typing.Annotated[list[bool], pybind11_stubgen.typing_ext.FixedSize(6)]
        """
    @misIsOpenEye.setter
    def misIsOpenEye(self, arg0: typing.Annotated[list[bool], pybind11_stubgen.typing_ext.FixedSize(6)]) -> None:
        pass
    @property
    def targetID(self) -> typing.Annotated[list[int], pybind11_stubgen.typing_ext.FixedSize(6)]:
        """
        :type: typing.Annotated[list[int], pybind11_stubgen.typing_ext.FixedSize(6)]
        """
    @targetID.setter
    def targetID(self, arg0: typing.Annotated[list[int], pybind11_stubgen.typing_ext.FixedSize(6)]) -> None:
        pass
    pass
class RedMissileDecOutput():
    def __init__(self) -> None: ...
    @property
    def isLaunch(self) -> typing.Annotated[list[bool], pybind11_stubgen.typing_ext.FixedSize(6)]:
        """
        :type: typing.Annotated[list[bool], pybind11_stubgen.typing_ext.FixedSize(6)]
        """
    @isLaunch.setter
    def isLaunch(self, arg0: typing.Annotated[list[bool], pybind11_stubgen.typing_ext.FixedSize(6)]) -> None:
        pass
    @property
    def lockOn(self) -> typing.Annotated[list[int], pybind11_stubgen.typing_ext.FixedSize(6)]:
        """
        :type: typing.Annotated[list[int], pybind11_stubgen.typing_ext.FixedSize(6)]
        """
    @lockOn.setter
    def lockOn(self, arg0: typing.Annotated[list[int], pybind11_stubgen.typing_ext.FixedSize(6)]) -> None:
        pass
    pass
class RedRadarDecInput():
    def __init__(self) -> None: ...
    @property
    def targetCnt(self) -> int:
        """
        :type: int
        """
    @targetCnt.setter
    def targetCnt(self, arg0: int) -> None:
        pass
    @property
    def warnCnt(self) -> int:
        """
        :type: int
        """
    @warnCnt.setter
    def warnCnt(self, arg0: int) -> None:
        pass
    pass
class RedRadarDecOutput():
    def __init__(self) -> None: ...
    @property
    def isOpen(self) -> bool:
        """
        :type: bool
        """
    @isOpen.setter
    def isOpen(self, arg0: bool) -> None:
        pass
    pass
class RedUAVDecInput():
    def __init__(self) -> None: ...
    @property
    def battlefieldtime(self) -> float:
        """
        :type: float
        """
    @battlefieldtime.setter
    def battlefieldtime(self, arg0: float) -> None:
        pass
    @property
    def mAltitude(self) -> float:
        """
        :type: float
        """
    @mAltitude.setter
    def mAltitude(self, arg0: float) -> None:
        pass
    @property
    def mIsCrash(self) -> bool:
        """
        :type: bool
        """
    @mIsCrash.setter
    def mIsCrash(self, arg0: bool) -> None:
        pass
    @property
    def mLatitude(self) -> float:
        """
        :type: float
        """
    @mLatitude.setter
    def mLatitude(self, arg0: float) -> None:
        pass
    @property
    def mLongitude(self) -> float:
        """
        :type: float
        """
    @mLongitude.setter
    def mLongitude(self, arg0: float) -> None:
        pass
    @property
    def mPitchRad(self) -> float:
        """
        :type: float
        """
    @mPitchRad.setter
    def mPitchRad(self, arg0: float) -> None:
        pass
    @property
    def mRollRad(self) -> float:
        """
        :type: float
        """
    @mRollRad.setter
    def mRollRad(self, arg0: float) -> None:
        pass
    @property
    def mTAS(self) -> float:
        """
        :type: float
        """
    @mTAS.setter
    def mTAS(self, arg0: float) -> None:
        pass
    @property
    def mVE(self) -> float:
        """
        :type: float
        """
    @mVE.setter
    def mVE(self, arg0: float) -> None:
        pass
    @property
    def mVN(self) -> float:
        """
        :type: float
        """
    @mVN.setter
    def mVN(self, arg0: float) -> None:
        pass
    @property
    def mVS(self) -> float:
        """
        :type: float
        """
    @mVS.setter
    def mVS(self, arg0: float) -> None:
        pass
    @property
    def mYawRad(self) -> float:
        """
        :type: float
        """
    @mYawRad.setter
    def mYawRad(self, arg0: float) -> None:
        pass
    @property
    def planeNum(self) -> int:
        """
        :type: int
        """
    @planeNum.setter
    def planeNum(self, arg0: int) -> None:
        pass
    pass
class RedUAVFriInput():
    def __init__(self) -> None: ...
    @property
    def MissileLive(self) -> int:
        """
        :type: int
        """
    @MissileLive.setter
    def MissileLive(self, arg0: int) -> None:
        pass
    @property
    def radar_state(self) -> int:
        """
        :type: int
        """
    @radar_state.setter
    def radar_state(self, arg0: int) -> None:
        pass
    pass
def CEnvInit() -> RedDecInput:
    """
    CEnvInit
    """
def GetInData_Red1() -> RedDecInput:
    pass
def GetInData_Red2() -> RedDecInput:
    pass
def get_result() -> int:
    """
    get_result
    """
def step(arg0: int) -> RedDecInput:
    """
    step
    """
