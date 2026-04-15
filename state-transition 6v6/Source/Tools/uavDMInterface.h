#pragma once
// uavDMInterface.h Ϊ�ӿ��ļ�

#include "eigen337/Eigen/Dense"
/**********************************************************
*  ��������������г���
****************************************************************/
const int MAX_MISSILE_NUM = 6;                           // ���˻�װ�ص�����
const int MAX_TARGET_NUMBER = 12;                           // ̽�⵽�з����Ŀ���� 
const int MAX_WARNING_NUM = 7;                           // �澯���Ŀ������ 1 + 6 
const double radarMaxDis = 120000;                       // �״ﴫ�������̽�����
const double radarMaxPhiA = 60;							 // �״ﴫ�������̽�ⷽλ�Ƕ� ���Χ [-60, 60]  


/**********************************************************Inint****************************************************************/

// ���˻����߳�ʼ���ӿ�
struct DecInit {
	int planeType;                                      // �췽���˻� 0 �� �������˻� 1 ��...
	int planeNum;										// �ҷ��ɻ����
	int misNum;											// �ҷ���ʼ�ص���
	int planeCnt;                                       // �ҷ��ɻ����� �� 1V1��ʱ�ò���
};

/**********************************************************Input****************************************************************/

// ���˻�״̬��Ϣ����ӿ�
struct UAVDecInput {
	int planeNum;                                       // �ҷ��ɻ����
	bool mIsCrash;      							    // �������Ƿ�׹�� , true  �ٻ�, false ����  
	float mYawRad;                                     // ������λ�ǣ�ƫ���ǣ�,ȡֵ��Χ[-pi, pi]
    float mRollRad;                                    // ������ת�ǣ���ת�ǣ�,ȡֵ��Χ[-pi, pi]
	float mPitchRad;                                   // ������б�ǣ������ǣ�,ȡֵ��Χ[-pi/2, pi/2]
	float mVE;                                         // ��������ϵ�£��ɻ��Ķ����ٶ�
	float mVN;                                         // ��������ϵ�£��ɻ��ı����ٶ�
	float mVS;                                         // ��������ϵ�£��ɻ��������ٶ�
	float mTAS;                                        // �����
	double mLongitude;                                  // �ɻ��ľ��ȣ���Χ[-180, 180]
	double mLatitude;								    // �ɻ���γ�ȣ���Χ[-90, 90]
	double mAltitude;								    // �ɻ�����
	//unsigned long long timeStp;                                  // ʱ��  11.19
};

// Ŀ��״̬��Ϣ����ӿ�,�������ںϻ�ȡĿ������                
struct EnemyDecInput {
	int cnt;                                            // ̽�⵽�з��ɻ�����
	int planeNum[MAX_TARGET_NUMBER];					    // �з��ɻ��ı��
	float tVE[MAX_TARGET_NUMBER];						    // ��������ϵ�£��з��������Ķ����ٶ�
	float tVN[MAX_TARGET_NUMBER];						    // ��������ϵ�£��з��������ı����ٶ�
	float tVS[MAX_TARGET_NUMBER];						    // ��������ϵ�£��з��������������ٶ�
	float tYawRad[MAX_TARGET_NUMBER];					    // ������λ�ǣ�ƫ���ǣ���ȡֵ��Χ[-pi, pi]
	float tPitchRad[MAX_TARGET_NUMBER];				    // ������б�ǣ������ǣ���ȡֵ��Χ[-pi/2, pi/2]
	double tLongitude[MAX_TARGET_NUMBER];				    // �з��ɻ��ľ��ȣ���Χ[-180, 180]
	double tLatitude[MAX_TARGET_NUMBER];				    // �з��ɻ���γ�ȣ���Χ[-90, 90]
	double tAltitutde[MAX_TARGET_NUMBER];				    // �з��ɻ�����
};

// �����Ϣ����ӿ�
struct FireCtrlDecInput {
	float D_PI[MAX_MISSILE_NUM];                                      // ���ʽػ����,��ʵ����120000m    
	float D_MKmax[MAX_MISSILE_NUM];									// ������������󹥻�����,��ʵ����30000m
	float D_MKmin[MAX_MISSILE_NUM];									// ������������С��������,��ʵ����20000m
	float Phi_MKmax[MAX_MISSILE_NUM];									// ����������Բ׶��,��Χ [-pi, pi]��2.0944��120�㣩
	float Phi_Mmax[MAX_MISSILE_NUM];									// ������ᷢ���,��Χ [-pi, pi]��0.610865��35�㣩
};

struct MissileDecInput {

	bool misIsOpenEye[MAX_MISSILE_NUM];                 // �����Ƿ���ĩ�Ƶ��� true ������false δ����
	bool misIsLive[MAX_MISSILE_NUM];                    // �����Ƿ��� 
	//double misDistance[MAX_MISSILE_NUM];                 // ������Ŀ��
	//double tVE[MAX_MISSILE_NUM];						    // ��������ϵ�£������Ķ����ٶ�
	//double tVN[MAX_MISSILE_NUM];						    // ��������ϵ�£������ı����ٶ�
	//double tVS[MAX_MISSILE_NUM];						    // ��������ϵ�£������������ٶ�
	//double tLongitude[MAX_MISSILE_NUM];				    // �����ľ��ȣ���Χ[-180, 180]
	//double tLatitude[MAX_MISSILE_NUM];				    // ������γ�ȣ���Χ[-90, 90]
	//double tAltitutde[MAX_MISSILE_NUM];				    // ��������

	//double TarMissleHeading[MAX_MISSILE_NUM];            //�з��������ҷ�λ��
	/*double EnemyMissleLon[MAX_MISSILE_NUM];
	double EnemyMissleLat[MAX_MISSILE_NUM];
	double EnemyMissleAlt[MAX_MISSILE_NUM];
	double EnemyMissleTAS[MAX_MISSILE_NUM];
*/



};

// �״���Ϣ����ӿ�
struct RadarDecInput {

};

// ����ս��Ϣ����ӿڣ������Ŀ��״̬��Ϣ��ʲô���𣿾���Ŀ��Դ����Ϊ0��ʱ������Ĭ��ֻ��ȡ����ĩ�Ƶ��澯��Ϣ,������Ĭ��Ŀ��Դ����Ϊ1��
struct ElectronicDecInput {
	int warnCnt;                                        // ����Ŀ������
	int type[MAX_WARNING_NUM];                          // Ŀ��Դ���ͣ�0 �з��ɻ� ��1 ����
	double hTargetAngle[MAX_WARNING_NUM];				// Ŀ�귽λ����Ϣ   0-360
};

// ���˻���������ӿ�
struct DecInput {
	UAVDecInput uavInput; //����
	EnemyDecInput targetInput; //
	FireCtrlDecInput fireInput; // ��Ϊ����������
	MissileDecInput missileInput;
	ElectronicDecInput electronicInput;
	Eigen::Matrix4d					craft_state;							//!< �ɻ�״̬
	double d_time;
	//Eigen::Vector4d					craft_handle;							//!< �ɻ����Ʋ���
};

/******************************************************Output********************************************************************/

// ���˻�����ӿ�
struct UAVDecOutput {
	short cmdIndex;                                   // ������� ��1��ʼ�ۼӣ��������ͱ仯֮��Ҫ�ۼ�
	unsigned short cmdID;                             // �������
	short iTurnDirection;                             // ת�䷽�� 1 ��ת��-1��ת 0Ĭ�Ͼͽ�ת��
	float  fCmdNyC;                                   // �������  -4~8g
	double eHeadingPath_rad;                          // ����������λ�ǣ�ƫ���ǣ��� �����Χ[-pi, pi]
	double ePitchPath_rad;                            // ����������б�ǣ������ǣ��� �����Χ[-pi/2, pi/2]
	double eRollPath_rad;                             // ����������ת�ǣ���ת�ǣ��� �����Χ[-pi, pi]
	double eSpeed;                                    // Ӧ���ٶȣ������� m/s���������� 1.6Ma
	double eHeight;                                   // Ӧ�ɸ߶�  
	double eCmdTrust;                                 // ������С 
};

// ��������ӿ�
struct MissileDecOutput {
	bool isLaunch[MAX_MISSILE_NUM];                   // �ҷ��������ĵ�iö�����Ƿ���,  true ���䣬false δ���䣨�ܲ���ȡ���������Ƿ������Ĭ����ȡ���������ٸı�����
	int lockOn[MAX_MISSILE_NUM];                      // �ҷ��������ĵ�iö����������Ŀ��id 
};


// �״�����ӿ�
struct RadarDecOutput {
	bool isOpen;									 // �Ƿ����״ true ������false �ر�
};

// ���˻���������ӿ�
struct DecOutput {
	UAVDecOutput uavCtrl;                                            //���û����
	MissileDecOutput missileCtrl;
	RadarDecOutput radarCtrl;
	Eigen::Vector4d			craft_handle;							//!< �ɻ����Ʋ���
};


//���ȫ�ֱ���
struct evadeVariables {
	bool IsFirst = true; //��������
	int nStep = -1;
	double Estimate_Dist[6] = { 0, 0, 0, 0, 0, 0 };
	int Enemy_Missile_number = 0;
	double desire_Speed = 0; //����̬�Ƽ���
	double desire_Height = 0; //����̬�Ƽ���
	double desire_angle = 0; //���������
	bool Done = false;
	int Done1 = 0;  //�ҵ�
	bool Done2 = false;
	int LR = -1;
	int type = -1;
	double Dist = -1;
	int Missile_Warning_Number = 0;
	bool Escaping = false;
	int Maneuver = -1; //��ܻ���
	bool finish_flag = false;
	double t1 = 0;//�ҵļ�ʱ
};

struct searchVariables {
	double Desire_Angle = 0;
	int done1 = 0;
	int done2 = 0;
	bool finish_flag = false;
	int  searchState = -1; // 0ֱ��  1ת��  2תȦ
};
struct midVariables {

	double Desire_Angle = 0;
	int done1 = 0;
	bool finish_flag = false;
};

struct detourVariables {
	double Desire_Angle = 0;
	int done1 = 0;
	bool finish_flag = false;
};

struct attackVariables {
	double Desire_Angle = 0;
	int done1 = 0;
	bool manneuver = false;
	bool finish_flag = false;
};


