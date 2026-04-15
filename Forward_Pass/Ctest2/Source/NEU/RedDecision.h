#pragma once
#ifndef RedDECISION_H
#define RedDECISION_H


#include<vector>
#include "uavsInterface.h"
#include "../Tools/extern.h"
#include <math.h>
#include <time.h>
#include "../NEU/Control.h"
#include "Control.h"
#include"../BlueDecision/BlueDecison.h"
#include <fstream>


class RedAirplaneUnit
{
public:

	//RedAirplaneUnit();
	~RedAirplaneUnit();
	void RedResetData();
	//void RedInit(const DecInit& RedDecison_Plane);
	int RedMemberID[2] = { 20010,20011 };
	void RedGetInitData(const RedDecInit& RedData);
	void RedGetInputData(/*DecInput& RedData, */PlaneState_S* p, int num);
	void RedReInit();
	// 宏动作选择
	int  RedGetModeRelay();						// 制导机模式选择（10010）
	int  RedGetModeAttack();					// 攻击机模式选择（10011）
	// 宏动作执行
	void RedSearchDec(const RedDecInput& RedInput, RedDecOutput& RedOutput);             // 搜索主函数
	void RedMidGuidanceDec(const RedDecInput& RedInput, RedDecOutput& RedOutput);        // 中制导主函数
	void RedAttackDec(const RedDecInput& RedInput, RedDecOutput& RedOutput);             // 攻击主函数
	void oneFireAndoneRelay(const RedDecInput& RedInput, RedDecOutput& RedOutput, PlaneState_S* p);							// 接力制导
	void oneFireAndoneRelay_10011(const RedDecInput& RedInput, RedDecOutput& RedOutput, PlaneState_S* p);		// 接力制导主函数
	void RedZhanWeiDec(const RedDecInput& RedInput, RedDecOutput& RedOutput, PlaneState_S* p);		// 制导后占位
	void RedEvadeDec(const RedDecInput& RedInput, RedDecOutput& RedOutput);              // 躲避主函数
	void RedDetourDec(const RedDecInput& RedInput, RedDecOutput& RedOutput);			  // 迂回主函数
	void RedRolloutDec(const RedDecInput& RedInput, RedDecOutput& RedOutput);             // 转出主函数
	// 火控判断
	bool RedIsPosRight(const RedDecInput& RedInput, RedDecOutput& RedOutput);            // 发射姿态判断
	bool RedIsNeedShoot(const RedDecInput& RedInput, RedDecOutput& RedOutput);           // 导弹重复发射判断
	void RedFireControl(const RedDecInput& RedInput, RedDecOutput& RedOutput);                 // 火控函数
	int  RedGetAttackSituation(const RedDecInput& RedInput);                             // 获得交战态势，0—迎击；1—侧击；2—追击
	void RedGetProcessedData(const RedDecInput& RedInput, RedDecOutput& RedOutput); // 二次处理赋初值
	/*	void RedGetTgtRadarWarningTimes();    */                               // 获取雷达告警时间
	bool RedIsNeedAgainShoot(const RedDecInput& RedInput);
	// 躲避动作
	void Evade39(RedEvadeVariables& evs, const RedDecInput& RedInput, Control& RedControlCommand);
	void Evade848(RedEvadeVariables& evs, const RedDecInput& RedInput, Control& RedControlCommand);
	void EvadeBack(RedEvadeVariables& evs, const RedDecInput& RedInput, Control& RedControlCommand);
	// 决策执行
	void DecisionInit(const RedDecInit& RedDecison_Plane);
	void RedDecMaking(PlaneState_S* p, const int mode, int num);
	void RedOutputData(PlaneState_S* p, int num);
	void RedDecisionRun(PlaneState_S* p , const int mode, int num);

	PlaneState_S MyRedPlane[4];
	RedDecInit RedInitData;         // 决策初始化信息 （正常）
	RedDecInput RedInData;          // 决策输入信息
	RedDecOutput RedOutData;        // 决策输出信息 （正常），导弹接口是否可用未知
	RedDecProcess RedDataProcess;   //决策输入信息二次处理
	RedSearchVariables sVs;
	RedEvadeVariables eVs;
	RedMidVariables mVs;
	RedDetourVariables dVs;
	RedAttackVariables aVs;
	RedFireAndRelayVariables frVs1;
	RedFireAndRelayVariables frVs2;
	RedZhanWeiVariables zVs;
	RedRolloutVariables rVs;
	Control RedControlCommand;
};
extern RedAirplaneUnit	PlaneRed1; //攻击机，规则逻辑
extern RedAirplaneUnit	PlaneRed2; //引诱机，选模式
extern BlueAirplaneUnit	PlaneBlue1;


#endif