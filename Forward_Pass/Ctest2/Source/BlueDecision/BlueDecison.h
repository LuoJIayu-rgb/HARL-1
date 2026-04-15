#ifndef BLUEDECISION_H
#define BLUEDECISION_H


#include<vector>
#include "blueInterface.h"
#include "../Tools/extern.h"
#include <math.h>
#include <time.h>
#include "../NEU/Control.h"
#include "Control.h"
#include <fstream>


class BlueAirplaneUnit
{
public:

	//BlueAirplaneUnit();
	~BlueAirplaneUnit();
	void BlueResetData();
	//void BlueInit(const DecInit& BlueDecison_Plane);
	int BlueMemberID[2] = { 20010,20011 };
	void BlueGetInitData(const BLUEDecInit& BlueData);
	void BlueGetInputData(/*DecInput& BlueData, */const PlaneState_S* p);
	void BlueReInit();

	int  BlueGetMode();
	void BlueSearchDec(const BLUEDecInput& BlueInput, BLUEDecOutput& BlueOutput);             // 搜索主函数
	void BlueMidGuidanceDec(const BLUEDecInput& BlueInput, BLUEDecOutput& BlueOutput);        // 中制导主函数
	void BlueAttackDec(const BLUEDecInput& BlueInput, BLUEDecOutput& BlueOutput);             // 攻击主函数
	void BlueEvadeDec(const BLUEDecInput& BlueInput, BLUEDecOutput& BlueOutput);              // 躲避主函数void BlueDecisionRun();
	void BlueDetourDec(const BLUEDecInput& BlueInput, BLUEDecOutput& BlueOutput);			  // 迂回主函数

	// 火控函数
	bool BlueIsPosRight(const BLUEDecInput& BlueInput, BLUEDecOutput& BlueOutput);            // 发射姿态判断
	bool BlueIsNeedShoot(const BLUEDecInput& BlueInput, BLUEDecOutput& BlueOutput);           // 导弹重复发射判断
	void BlueFireControl(const BLUEDecInput& BlueInput, BLUEDecOutput& BlueOutput);                 // 火控函数
	void BlueFireControl_new(const BLUEDecInput& BlueInput, BLUEDecOutput& BlueOutput);
	int  BlueGetAttackSituation(const BLUEDecInput& BlueInput);                             // 获得交战态势，0—迎击；1—侧击；2—追击
	void BlueGetProcessedData(const BLUEDecInput& BlueInput, BLUEDecOutput& BlueOutput); // 二次处理赋初值
	/*	void BlueGetTgtRadarWarningTimes();    */                               // 获取雷达告警时间
	bool BlueIsNeedAgainShoot(const BLUEDecInput& BlueInput);

	void BlueEvade39(BlueEvadeVariables& evs, const BLUEDecInput& BlueInput,Control &BlueControlCommand);
	void BlueEvade848(BlueEvadeVariables& evs, const BLUEDecInput& BlueInput, Control& BlueControlCommand);
	void BlueEvadeBack(BlueEvadeVariables& evs, const BLUEDecInput& BlueInput, Control& BlueControlCommand);


	void DecisionInit(const BLUEDecInit& BlueDecison_Plane);
	void BlueDecMaking();
	void BlueOutputData(PlaneState_S*p);
	void BlueDecisionRun(PlaneState_S* p);


	PlaneState_S MyBluePlane[4];
	BLUEDecInit BlueInitData;         // 决策初始化信息 （正常）
	BLUEDecInput BlueInData;          // 决策输入信息
	BLUEDecOutput BlueOutData;        // 决策输出信息 （正常），导弹接口是否可用未知
	BlueDecProcess BlueDataProcess;   //决策输入信息二次处理
	BlueSearchVariables sVs;
	BlueEvadeVariables eVs;
	BlueMidVariables mVs;
	BlueDetourVariables dVs;
	BlueAttackVariables aVs;
	Control BlueControlCommand;
};
double attack_grade(Point& mine, Point& enemy);   //计算总的攻击得分
double ang_superiority(Point& mine, Point& enemy);
double dis_superiority(Point& mine, Point& enemy);
double tar_ang_superiority(Point& mine, Point& enemy);
double vel_superiority(Point& mine, Point& enemy);
double height_superiority(Point& mine, Point& enemy);

double attack_grade1(Point& mine, Point& enemy);   //计算总的攻击得分
double ang_superiority1(Point& mine, Point& enemy);
double dis_superiority1(Point& mine, Point& enemy);
double tar_ang_superiority1(Point& mine, Point& enemy);
double vel_superiority1(Point& mine, Point& enemy);
double height_superiority1(Point& mine, Point& enemy);

#endif