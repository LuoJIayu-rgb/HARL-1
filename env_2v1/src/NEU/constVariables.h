#pragma once


const int MAX_MISSILE_NUM = 12;                           // 无人机装载导弹量
const int MAX_TARGET_NUMBER = 12;                           // 探测到敌方最大目标数 
const int MAX_MISSILEWARNING_NUM = 12;                           // 导弹告警最大目标数量 4 + 4 
const double radarMaxDis = 120000;                       // 雷达传感器最大探测距离
const double radarMaxPhiA = 60;							 // 雷达传感器最大探测方位角度 最大范围 [-60, 60]