
#pragma once
#include "Engine/GameObject.h"
#include "Engine/SphereCollider.h"
#include "Engine/Text.h"

//テストシーンを管理するクラス
class TestScene : public GameObject
{
private:
	//表示するFBXモデルのハンドル
	int modelHandle_;

	//Player 2のFBXモデルのハンドル
	int modelHandle2_;

	// カメラの水平回転角度
	float cameraYaw_;

	// カメラの垂直回転角度
	float cameraPitch_;

	// カメラと注視点の距離
	float cameraDistance_;

	// 親指の左右回転角度
	float thumbYaw_;

	// 親指の攻撃回転角度
	float thumbAttack_;

	// Player 2の親指の左右回転角度
	float thumbYaw2_;

	// Player 2の親指の攻撃回転角度
	float thumbAttack2_;

	// 押さえ込み状態かどうか
	bool isPinning_;

	// Player 1が押さえ込まれているか
	bool isPlayer1Pinned_;

	// Player 2が押さえ込まれているか
	bool isPlayer2Pinned_;

	// Player 1の攻撃で接触判定を実行済みか
	bool isPlayer1AttackChecked_;

	// Player 2の攻撃で接触判定を実行済みか
	bool isPlayer2AttackChecked_;

	// コライダーエディターの表示状態
	bool isColliderEditorEnabled_;

	// エディターで調整するプレイヤー番号
	int selectedColliderPlayer_;

	// それぞれのプレイヤーの当たり判定半径
	float colliderRadius1_;
	float colliderRadius2_;
	XMFLOAT3 colliderOffset1_;
	XMFLOAT3 colliderOffset2_;

	// 親指の当たり判定を表示する球体コライダー
	SphereCollider* thumbCollider1_;
	SphereCollider* thumbCollider2_;

	// エディターの操作説明と数値を表示するテキスト
	Text colliderEditorText_;

	// 押さえ込みからの脱出進行度
	float escapeProgress_;

	// 押さえ込み開始からの経過時間
	float pinningElapsed_;

	// 勝者（0:未決定、1:Player 1、2:Player 2）
	int winner_;

public:
	//コンストラクタ
	//引数：parent  親オブジェクト（SceneManager）
	TestScene(GameObject* parent);

	//初期化S
	void Initialize() override;

	//更新
	void Update() override;

	//描画
	void Draw() override;

	//解放
	void Release() override;
};
