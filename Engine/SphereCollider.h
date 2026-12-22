#pragma once
#include "Collider.h"


//-----------------------------------------------------------
//球体の当たり判定
//-----------------------------------------------------------
class SphereCollider : public Collider
{
	//Colliderクラスのprivateメンバにアクセスできるようにする
	friend class Collider;

public:
	//コンストラクタ（当たり判定の作成）
	//引数：basePos	当たり判定の中心位置（ゲームオブジェクトの原点から見た位置）
	//引数：radius	当たり判定のサイズ（半径）
	SphereCollider(XMFLOAT3 center, float radius);

	// エディターから当たり判定の中心位置を変更する
	void SetCenter(XMFLOAT3 center) { center_ = center; }
	XMFLOAT3 GetCenter() const { return center_; }

	// エディターから当たり判定の半径を変更する
	void SetRadius(float radius) { size_ = XMFLOAT3(radius, radius, radius); }

private:
	//接触判定
	//引数：target	相手の当たり判定
	//戻値：接触してればtrue
	bool IsHit(Collider* target) override;
};

