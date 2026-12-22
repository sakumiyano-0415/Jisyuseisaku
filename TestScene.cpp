
#include "TestScene.h"
#include "Engine/Model.h"
#include "Engine/Camera.h"
#include "Engine/Input.h"
#include <mmsystem.h>
#include <cstdlib>
#include <ctime>
#include "Engine/Debug.h"
#include <algorithm>
#include <cstdio>
#include <cmath>

namespace
{
	// カメラの初期設定
	constexpr float CAMERA_INITIAL_YAW = 1.5707963f;
	constexpr float CAMERA_INITIAL_PITCH = 8.5f;
	constexpr float CAMERA_DISTANCE = 3.8f;

	// カメラの注視点
	constexpr XMFLOAT3 CAMERA_TARGET(0.0f, 1.1f, 0.85f);

	// カメラの回転速度
	constexpr float CAMERA_ROTATION_SPEED = 0.005f;

	// カメラの垂直回転制限
	constexpr float CAMERA_MIN_PITCH = -10.0f;
	constexpr float CAMERA_MAX_PITCH = 80.0f;

	// マウスの右ボタン
	constexpr int MOUSE_BUTTON_RIGHT = 1;

	// モデルの設定
	constexpr float MODEL_SCALE = 0.3f;

	// Player 1の配置
	constexpr XMFLOAT3 PLAYER1_POSITION(0.0f, 0.0f, 0.0f);
	constexpr XMFLOAT3 PLAYER1_ROTATION(-90.0f, 0.0f, 0.0f);

	// Player 2の配置
	constexpr XMFLOAT3 PLAYER2_POSITION(0.05f, 0.0f, 0.8f);
	constexpr XMFLOAT3 PLAYER2_ROTATION(-90.0f, 180.0f, 0.0f);

	// 親指の初期回転設定
	constexpr XMFLOAT3 THUMB_INITIAL_ROTATION(0.0f, 0.0f, 0.0f);

	// 親指のボーン名
	constexpr const char* THUMB_BONE_1 = "LeftHandThumb1";
	constexpr const char* THUMB_BONE_2 = "LeftHandThumb2";

	// 親指の左右回転速度（度/秒）
	constexpr float THUMB_YAW_SPEED = 90.0f;

	// 親指の攻撃回転速度（度/秒）
	constexpr float THUMB_ATTACK_SPEED = 250.0f;

	// 親指の左右回転制限
	constexpr float THUMB_YAW_LIMIT = 40.0f;

	// 親指の攻撃回転制限
	constexpr float THUMB_ATTACK_LIMIT = 80.0f;

	// 親指の初期回転角度
	constexpr float THUMB_INITIAL_ANGLE = 0.0f;

	// デルタタイムの最大値（秒）
	constexpr float MAX_DELTA_TIME = 0.1f;

	// 時間をミリ秒から秒に変換する値
	constexpr float MILLISECONDS_TO_SECONDS = 0.001f;

	// 親指の接触判定距離
	constexpr float THUMB_CONTACT_DISTANCE = 0.12f;
	constexpr float COLLIDER_MOVE_SPEED = 0.5f;
	constexpr float COLLIDER_RADIUS_SPEED = 0.05f;
	constexpr float COLLIDER_RADIUS_MIN = 0.01f;
	constexpr float COLLIDER_RADIUS_MAX = 1.0f;

	// 通常攻撃が成功する確率
	constexpr int PINNING_SUCCESS_PERCENT = 20;

	// 親指の第2関節の位置を取得する
	XMFLOAT3 GetThumbJointPosition(
		int modelHandle,
		float attackAngle,
		float yawAngle)
	{
		// 親指の付け根と第2関節の初期位置を取得する
		XMFLOAT3 basePosition =
			Model::GetBonePosition(modelHandle, THUMB_BONE_1);

		XMFLOAT3 jointPosition =
			Model::GetBonePosition(modelHandle, THUMB_BONE_2);

		// モデルのワールド行列を取得する
		XMMATRIX worldMatrix = Model::GetMatrix(modelHandle);

		// ワールド行列の逆行列を取得する
		XMMATRIX inverseWorldMatrix =
			XMMatrixInverse(nullptr, worldMatrix);

		// ワールド座標からモデルのローカル座標へ変換する
		XMVECTOR baseLocal =
			XMVector3TransformCoord(
				XMLoadFloat3(&basePosition),
				inverseWorldMatrix
			);

		XMVECTOR jointLocal =
			XMVector3TransformCoord(
				XMLoadFloat3(&jointPosition),
				inverseWorldMatrix
			);

		// 付け根から第2関節までのベクトルを取得する
		XMVECTOR direction = XMVectorSubtract(
			jointLocal,
			baseLocal
		);

		// 回転角度をラジアンに変換する
		float attackRadians = XMConvertToRadians(attackAngle);
		float yawRadians = XMConvertToRadians(yawAngle);

		// 親指の回転を計算する
		XMMATRIX rotationMatrix =
			XMMatrixRotationRollPitchYaw(
				attackRadians,
				yawRadians,
				0.0f
			);

		// 回転後のベクトルを計算する
		direction = XMVector3TransformNormal(
			direction,
			rotationMatrix
		);

		// 回転後の関節位置を計算する
		XMVECTOR resultLocal = XMVectorAdd(
			baseLocal,
			direction
		);

		// ワールド座標へ戻す
		XMVECTOR resultWorld =
			XMVector3TransformCoord(
				resultLocal,
				worldMatrix
			);

		XMFLOAT3 result;
		XMStoreFloat3(&result, resultWorld);

		return result;
	}

	// 2つの親指が接触しているか判定する
	// メデルのローカルオフセットをワール変換して時って
	XMFLOAT3 ApplyLocalColliderOffset(
		int modelHandle,
		const XMFLOAT3& worldPosition,
		const XMFLOAT3& localOffset)
	{
		XMMATRIX worldMatrix = Model::GetMatrix(modelHandle);
		XMVECTOR offset = XMVector3TransformNormal(
			XMLoadFloat3(&localOffset),
			worldMatrix
		);
		XMVECTOR position = XMVectorAdd(
			XMLoadFloat3(&worldPosition),
			offset
		);
		XMFLOAT3 result;
		XMStoreFloat3(&result, position);
		return result;
	}

	// 座標確認用のログを出力する
	void LogVector3(const char* label, const XMFLOAT3& value)
	{
		char message[256];
		sprintf_s(
			message,
			"%s X: %.4f, Y: %.4f, Z: %.4f\n",
			label, value.x, value.y, value.z
		);
		Debug::Log(message);
	}


	// 4x4行列の各行を出力する
	void LogMatrix4x4(const char* label, FXMMATRIX matrix)
	{
		XMFLOAT4X4 value;
		XMStoreFloat4x4(&value, matrix);

		char message[256];
		sprintf_s(message, "%s\n", label);
		Debug::Log(message);

		sprintf_s(message, "[%.4f, %.4f, %.4f, %.4f]\n", value._11, value._12, value._13, value._14);
		Debug::Log(message);
		sprintf_s(message, "[%.4f, %.4f, %.4f, %.4f]\n", value._21, value._22, value._23, value._24);
		Debug::Log(message);
		sprintf_s(message, "[%.4f, %.4f, %.4f, %.4f]\n", value._31, value._32, value._33, value._34);
		Debug::Log(message);
		sprintf_s(message, "[%.4f, %.4f, %.4f, %.4f]\n", value._41, value._42, value._43, value._44);
		Debug::Log(message);
	}

	bool IsThumbContact(
		const XMFLOAT3& position1,
		const XMFLOAT3& position2, float radius1, float radius2)
	{
		float x = position1.x - position2.x;
		float y = position1.y - position2.y;
		float z = position1.z - position2.z;

		float distanceSquared =
			x * x + y * y + z * z;

		float contactDistance = radius1 + radius2;
		return distanceSquared <= contactDistance * contactDistance;
	}
}

//コンストラクタ
TestScene::TestScene(GameObject* parent)
	: GameObject(parent, "TestScene")
	, modelHandle_(-1)
	, modelHandle2_(-1)
	, cameraYaw_(CAMERA_INITIAL_YAW)
	, cameraPitch_(XMConvertToRadians(CAMERA_INITIAL_PITCH))
	, cameraDistance_(CAMERA_DISTANCE)
	, thumbYaw_(THUMB_INITIAL_ANGLE)
	, thumbAttack_(THUMB_INITIAL_ANGLE)
	, thumbYaw2_(THUMB_INITIAL_ANGLE)
	, thumbAttack2_(THUMB_INITIAL_ANGLE)
	, isPinning_(false)
	, isPlayer1Pinned_(false)
	, isPlayer2Pinned_(false)
	, isPlayer1AttackChecked_(false)
	, isPlayer2AttackChecked_(false)
	, isColliderEditorEnabled_(false)
	, selectedColliderPlayer_(1)
	, colliderRadius1_(0.12f)
	, colliderRadius2_(0.12f)
	, colliderOffset1_(0.0f, 0.0f, 0.0f)
	, colliderOffset2_(0.0f, 0.0f, 0.0f)
	, thumbCollider1_(nullptr)
	, thumbCollider2_(nullptr)
	, escapeProgress_(0.0f)
	, pinningElapsed_(0.0f)
	, winner_(0)
{
}

//初期化
void TestScene::Initialize()
{
	// 乱数の初期化
	static bool randomInitialized = false;

	if (!randomInitialized)
	{
		srand(static_cast<unsigned int>(time(nullptr)));
		randomInitialized = true;
	}

	// Player 1のFBXモデルを読み込む
	modelHandle_ = Model::Load("character3.fbx");

	// Player 1の読み込みに成功した場合
	if (modelHandle_ >= 0)
	{
		Debug::Log("Player 1のモデル読み込みに成功しました。", true);

		// アニメーションを0フレームに固定する
		Model::SetAnimFrame(modelHandle_, 0, 0, 0.0f);

		// モデルの位置・回転・大きさを設定する
		Transform modelTransform;

		modelTransform.position_ = PLAYER1_POSITION;
		modelTransform.rotate_ = PLAYER1_ROTATION;

		modelTransform.scale_ = XMFLOAT3(
			MODEL_SCALE,
			MODEL_SCALE,
			MODEL_SCALE
		);

		// モデルに変換情報を反映する
		Model::SetTransform(modelHandle_, modelTransform);
	}
	else
	{
		Debug::Log("Player 1のモデル読み込みに失敗しました。", true);
	}

	// Player 2のFBXモデルを読み込む
	modelHandle2_ = Model::Load("character4.fbx");

	// Player 2の読み込みに成功した場合
	if (modelHandle2_ >= 0)
	{
		Debug::Log("Player 2のモデル読み込みに成功しました。", true);

		// アニメーションを0フレームに固定する
		Model::SetAnimFrame(modelHandle2_, 0, 0, 0.0f);

		// モデルの位置・回転・大きさを設定する
		Transform modelTransform;

		modelTransform.position_ = PLAYER2_POSITION;
		modelTransform.rotate_ = PLAYER2_ROTATION;

		modelTransform.scale_ = XMFLOAT3(
			MODEL_SCALE,
			MODEL_SCALE,
			MODEL_SCALE
		);

		// モデルに変換情報を反映する
		Model::SetTransform(modelHandle2_, modelTransform);
	}
	else
	{
		Debug::Log("Player 2のモデル読み込みに失敗しました。", true);
	}

	// カメラを2人のキャラクターが見える位置に設定する
	float cosPitch = cosf(cameraPitch_);
	float sinPitch = sinf(cameraPitch_);

	XMFLOAT3 cameraPosition;

	cameraPosition.x = CAMERA_TARGET.x
		+ sinf(cameraYaw_) * cosPitch * cameraDistance_;

	cameraPosition.y = CAMERA_TARGET.y
		+ sinPitch * cameraDistance_;

	cameraPosition.z = CAMERA_TARGET.z
		+ cosf(cameraYaw_) * cosPitch * cameraDistance_;

	Camera::SetPosition(cameraPosition);
	Camera::SetTarget(CAMERA_TARGET);
	// 親指の当たり判定を表示する球体コライダーを作成
	thumbCollider1_ = new SphereCollider(XMFLOAT3(0.0f, 0.0f, 0.0f), colliderRadius1_);
	thumbCollider2_ = new SphereCollider(XMFLOAT3(0.0f, 0.0f, 0.0f), colliderRadius2_);
	colliderEditorText_.Initialize();

}

//更新
void TestScene::Update()
{
	// 両方のモデルが正常に読み込まれていない場合は更新しない
	if (modelHandle_ < 0 || modelHandle2_ < 0)
	{
		return;
	}

	// 前回の更新時刻を保持
	static DWORD previousUpdateTime = timeGetTime();

	// 現在の時刻を取得
	DWORD currentTime = timeGetTime();

	// 前回の更新から経過した時間を秒単位で取得
	float deltaTime = (currentTime - previousUpdateTime)
		* MILLISECONDS_TO_SECONDS;

	// 次回更新用に現在時刻を保存
	previousUpdateTime = currentTime;

	// フレーム停止などによる急激な動きを防ぐ
	if (deltaTime > MAX_DELTA_TIME)
	{
		deltaTime = MAX_DELTA_TIME;
	}

	// 右クリック中だけカメラを回転させる
	if (Input::IsMouseButton(MOUSE_BUTTON_RIGHT))
	{
		// マウスの移動量を取得
		XMFLOAT3 mouseMove = Input::GetMouseMove();

		// マウスの移動量に応じてカメラの角度を変更
		cameraYaw_ += mouseMove.x * CAMERA_ROTATION_SPEED;
		cameraPitch_ -= mouseMove.y * CAMERA_ROTATION_SPEED;

		// カメラが真上や真下を向かないように制限
		const float minPitch = XMConvertToRadians(CAMERA_MIN_PITCH);
		const float maxPitch = XMConvertToRadians(CAMERA_MAX_PITCH);

		if (cameraPitch_ < minPitch)
		{
			cameraPitch_ = minPitch;
		}

		if (cameraPitch_ > maxPitch)
		{
			cameraPitch_ = maxPitch;
		}
	}

	// カメラの注視点
	XMFLOAT3 cameraTarget = CAMERA_TARGET;

	// カメラの回転角度から位置を計算
	float cosPitch = cosf(cameraPitch_);
	float sinPitch = sinf(cameraPitch_);

	XMFLOAT3 cameraPosition;

	cameraPosition.x = cameraTarget.x
		+ sinf(cameraYaw_) * cosPitch * cameraDistance_;

	cameraPosition.y = cameraTarget.y
		+ sinPitch * cameraDistance_;

	cameraPosition.z = cameraTarget.z
		+ cosf(cameraYaw_) * cosPitch * cameraDistance_;

	// カメラに位置と注視点を設定
	Camera::SetPosition(cameraPosition);
	Camera::SetTarget(cameraTarget);

	// 押さえ込み中は通常操作を行わない
	// F1キーでコライダーエディターの表示を切り替える
	if (Input::IsKeyDown(DIK_F1)) isColliderEditorEnabled_ = !isColliderEditorEnabled_;
	if (isColliderEditorEnabled_)
	{
		if (Input::IsKeyDown(DIK_1)) selectedColliderPlayer_ = 1;
		if (Input::IsKeyDown(DIK_2)) selectedColliderPlayer_ = 2;
		float moveX = 0.0f, moveY = 0.0f, moveZ = 0.0f;
		if (Input::IsKey(DIK_NUMPAD4)) moveX -= COLLIDER_MOVE_SPEED * deltaTime;
		if (Input::IsKey(DIK_NUMPAD6)) moveX += COLLIDER_MOVE_SPEED * deltaTime;
		if (Input::IsKey(DIK_NUMPAD8)) moveY += COLLIDER_MOVE_SPEED * deltaTime;
		if (Input::IsKey(DIK_NUMPAD2)) moveY -= COLLIDER_MOVE_SPEED * deltaTime;
		if (Input::IsKey(DIK_NUMPAD7)) moveZ -= COLLIDER_MOVE_SPEED * deltaTime;
		if (Input::IsKey(DIK_NUMPAD9)) moveZ += COLLIDER_MOVE_SPEED * deltaTime;
		SphereCollider* selected = selectedColliderPlayer_ == 1 ? thumbCollider1_ : thumbCollider2_;
		float& radius = selectedColliderPlayer_ == 1 ? colliderRadius1_ : colliderRadius2_;
		XMFLOAT3& offset = selectedColliderPlayer_ == 1 ? colliderOffset1_ : colliderOffset2_;
		if (selected != nullptr)
		{
			offset.x += moveX; offset.y += moveY; offset.z += moveZ;
			if (Input::IsKey(DIK_ADD)) radius += COLLIDER_RADIUS_SPEED * deltaTime;
			if (Input::IsKey(DIK_SUBTRACT)) radius -= COLLIDER_RADIUS_SPEED * deltaTime;
			radius = (std::max)(COLLIDER_RADIUS_MIN, (std::min)(COLLIDER_RADIUS_MAX, radius));
			selected->SetRadius(radius);

			// 選択中のプレイヤーの調整値を初期状態に戻す
			if (Input::IsKeyDown(DIK_NUMPAD0))
			{
				offset = XMFLOAT3(0.0f, 0.0f, 0.0f);
				radius = 0.12f;
				selected->SetRadius(radius);
			}
		}

		// 両プレイヤーの調整値を初期状態に戻す
		if (Input::IsKeyDown(DIK_HOME))
		{
			colliderOffset1_ = XMFLOAT3(0.0f, 0.0f, 0.0f);
			colliderOffset2_ = XMFLOAT3(0.0f, 0.0f, 0.0f);
			colliderRadius1_ = 0.12f;
			colliderRadius2_ = 0.12f;
			if (thumbCollider1_ != nullptr) thumbCollider1_->SetRadius(colliderRadius1_);
			if (thumbCollider2_ != nullptr) thumbCollider2_->SetRadius(colliderRadius2_);
		}

		// エディター操作中も、調整したオフセットをコライダーの中心位置へ反映する
		// エディターでも通常プレイと同じ簡易座標を使用する
		const float editorAttackRatio1 = thumbAttack_ / THUMB_ATTACK_LIMIT;
		const float editorAttackRatio2 = thumbAttack2_ / THUMB_ATTACK_LIMIT;
		XMFLOAT3 editorColliderPosition1(
			PLAYER1_POSITION.x + colliderOffset1_.x,
			1.0f + colliderOffset1_.y,
			0.25f + 0.12f * editorAttackRatio1 + colliderOffset1_.z
		);
		XMFLOAT3 editorColliderPosition2(
			PLAYER2_POSITION.x + colliderOffset2_.x,
			1.0f + colliderOffset2_.y,
			0.55f - 0.12f * editorAttackRatio2 + colliderOffset2_.z
		);

		if (thumbCollider1_ != nullptr) thumbCollider1_->SetCenter(editorColliderPosition1);
		if (thumbCollider2_ != nullptr) thumbCollider2_->SetCenter(editorColliderPosition2);
		return;
	}


	// Rキーで試合を最初からやり直す
	if (Input::IsKeyDown(DIK_R))
	{
		thumbYaw_ = THUMB_INITIAL_ANGLE;
		thumbAttack_ = THUMB_INITIAL_ANGLE;
		thumbYaw2_ = THUMB_INITIAL_ANGLE;
		thumbAttack2_ = THUMB_INITIAL_ANGLE;
		isPinning_ = false;
		isPlayer1Pinned_ = false;
		isPlayer2Pinned_ = false;
		isPlayer1AttackChecked_ = false;
		isPlayer2AttackChecked_ = false;
		escapeProgress_ = 0.0f;
		pinningElapsed_ = 0.0f;
		winner_ = 0;
	}

	// 勝敗が決まった後は、Rキーによる再戦だけを受け付ける
	if (winner_ != 0) return;

	// 押さえ込み中は、押さえ込まれた側の脱出操作を優先する
	if (isPinning_)
	{
		pinningElapsed_ += deltaTime;
		bool isEscaping = false;
		if (isPlayer1Pinned_ && Input::IsKey(DIK_S)) isEscaping = true;
		if (isPlayer2Pinned_ && Input::IsKey(DIK_DOWN)) isEscaping = true;
		if (isEscaping) escapeProgress_ += deltaTime;
		else escapeProgress_ = (std::max)(0.0f, escapeProgress_ - deltaTime * 0.5f);

		if (escapeProgress_ >= 1.0f)
		{
			isPinning_ = false;
			isPlayer1Pinned_ = false;
			isPlayer2Pinned_ = false;
			escapeProgress_ = 0.0f;
			pinningElapsed_ = 0.0f;
			isPlayer1AttackChecked_ = Input::IsKey(DIK_W);
			isPlayer2AttackChecked_ = Input::IsKey(DIK_UP);
		}
		else if (pinningElapsed_ >= 3.0f)
		{
			winner_ = isPlayer1Pinned_ ? 2 : 1;
		}
		return;
	}

	// Player 1の操作

	// Wキーで攻撃中か判定
	bool isAttacking = Input::IsKey(DIK_W);

	// 攻撃中でなければ左右操作を受け付ける
	if (!isAttacking)
	{
		// Aキーで親指を左方向に回転
		if (Input::IsKey(DIK_A))
		{
			thumbYaw_ -= THUMB_YAW_SPEED * deltaTime;
		}

		// Dキーで親指を右方向に回転
		if (Input::IsKey(DIK_D))
		{
			thumbYaw_ += THUMB_YAW_SPEED * deltaTime;
		}
	}

	// 親指の左右回転角度を制限
	if (thumbYaw_ < -THUMB_YAW_LIMIT)
	{
		thumbYaw_ = -THUMB_YAW_LIMIT;
	}

	if (thumbYaw_ > THUMB_YAW_LIMIT)
	{
		thumbYaw_ = THUMB_YAW_LIMIT;
	}

	// Wキーで攻撃、離すと初期姿勢に戻す
	if (isAttacking)
	{
		thumbAttack_ += THUMB_ATTACK_SPEED * deltaTime;
	}
	else
	{
		thumbAttack_ -= THUMB_ATTACK_SPEED * deltaTime;
	}

	// 攻撃回転角度を制限
	if (thumbAttack_ < THUMB_INITIAL_ANGLE)
	{
		thumbAttack_ = THUMB_INITIAL_ANGLE;
	}

	if (thumbAttack_ > THUMB_ATTACK_LIMIT)
	{
		thumbAttack_ = THUMB_ATTACK_LIMIT;
	}

	// Player 1の親指の付け根に回転を適用
	Model::SetBoneRotation(
		modelHandle_,
		THUMB_BONE_1,
		XMFLOAT3(thumbAttack_, thumbYaw_, 0.0f)
	);

	// Player 1の親指の第2関節は初期姿勢を維持
	Model::SetBoneRotation(
		modelHandle_,
		THUMB_BONE_2,
		THUMB_INITIAL_ROTATION
	);

	// Player 2の操作

	// 上矢印キーで攻撃中か判定
	bool isAttacking2 = Input::IsKey(DIK_UP);

	// 攻撃中でなければ左右操作を受け付ける
	if (!isAttacking2)
	{
		// 左矢印キーで親指を左方向に回転
		if (Input::IsKey(DIK_LEFT))
		{
			thumbYaw2_ -= THUMB_YAW_SPEED * deltaTime;
		}

		// 右矢印キーで親指を右方向に回転
		if (Input::IsKey(DIK_RIGHT))
		{
			thumbYaw2_ += THUMB_YAW_SPEED * deltaTime;
		}
	}

	// Player 2の親指の左右回転角度を制限
	if (thumbYaw2_ < -THUMB_YAW_LIMIT)
	{
		thumbYaw2_ = -THUMB_YAW_LIMIT;
	}

	if (thumbYaw2_ > THUMB_YAW_LIMIT)
	{
		thumbYaw2_ = THUMB_YAW_LIMIT;
	}

	// 上矢印キーで攻撃、離すと初期姿勢に戻す
	if (isAttacking2)
	{
		thumbAttack2_ += THUMB_ATTACK_SPEED * deltaTime;
	}
	else
	{
		thumbAttack2_ -= THUMB_ATTACK_SPEED * deltaTime;
	}

	// Player 2の攻撃回転角度を制限
	if (thumbAttack2_ < THUMB_INITIAL_ANGLE)
	{
		thumbAttack2_ = THUMB_INITIAL_ANGLE;
	}

	if (thumbAttack2_ > THUMB_ATTACK_LIMIT)
	{
		thumbAttack2_ = THUMB_ATTACK_LIMIT;
	}

	// Player 2の親指に回転を適用
	Model::SetBoneRotation(
		modelHandle2_,
		THUMB_BONE_1,
		XMFLOAT3(thumbAttack2_, thumbYaw2_, 0.0f)
	);

	// Player 2の親指の第2関節は初期姿勢を維持
	Model::SetBoneRotation(
		modelHandle2_,
		THUMB_BONE_2,
		THUMB_INITIAL_ROTATION
	);

	// ボーン座標はFBX内部の座標系が異なるため、プロトタイプではモデル間の中央に固定基準点を置く
	// 攻撃角度に応じて相手側へ移動させ、親指同士が接触したときに判定する
	const float attackRatio1 = thumbAttack_ / THUMB_ATTACK_LIMIT;
	const float attackRatio2 = thumbAttack2_ / THUMB_ATTACK_LIMIT;

	XMFLOAT3 colliderPosition1(PLAYER1_POSITION.x, 1.0f, 0.25f + 0.12f * attackRatio1);
	XMFLOAT3 colliderPosition2(PLAYER2_POSITION.x, 1.0f, 0.55f - 0.12f * attackRatio2);

	// エディターで調整した値をワールド座標へ直接加算する
	colliderPosition1.x += colliderOffset1_.x;
	colliderPosition1.y += colliderOffset1_.y;
	colliderPosition1.z += colliderOffset1_.z;
	colliderPosition2.x += colliderOffset2_.x;
	colliderPosition2.y += colliderOffset2_.y;
	colliderPosition2.z += colliderOffset2_.z;

	if (thumbCollider1_ != nullptr) thumbCollider1_->SetCenter(colliderPosition1);
	if (thumbCollider2_ != nullptr) thumbCollider2_->SetCenter(colliderPosition2);

	bool isContact = IsThumbContact(
		colliderPosition1,
		colliderPosition2,
		colliderRadius1_,
		colliderRadius2_
	);

	// Player 1の攻撃による判定
	if (!isAttacking)
	{
		isPlayer1AttackChecked_ = false;
	}
	else if (isContact && !isPlayer1AttackChecked_)
	{
		isPlayer1AttackChecked_ = true;

		Debug::Log("Player 1の攻撃が接触しました。", true);

		// Player 2も攻撃中なら確定で押さえ込み
		if (isAttacking2)
		{
			isPinning_ = true;
			escapeProgress_ = 0.0f;
			pinningElapsed_ = 0.0f;
			isPlayer2Pinned_ = true;

			Debug::Log("Player 1がPlayer 2を押さえ込みました。", true);
		}
		// Player 2が攻撃していない場合は20％で成功
		else if (rand() % 100 < PINNING_SUCCESS_PERCENT)
		{
			isPinning_ = true;
			escapeProgress_ = 0.0f;
			pinningElapsed_ = 0.0f;
			isPlayer2Pinned_ = true;

			Debug::Log("Player 1の通常攻撃が成功しました。", true);
		}
		else
		{
			Debug::Log("Player 1の通常攻撃は失敗しました。", true);
		}
	}

	// Player 2の攻撃による判定
	if (!isAttacking2)
	{
		isPlayer2AttackChecked_ = false;
	}
	else if (isContact && !isPlayer2AttackChecked_ && !isPinning_)
	{
		isPlayer2AttackChecked_ = true;

		Debug::Log("Player 2の攻撃が接触しました。", true);

		// Player 1も攻撃中なら確定で押さえ込み
		if (isAttacking)
		{
			isPinning_ = true;
			escapeProgress_ = 0.0f;
			pinningElapsed_ = 0.0f;
			isPlayer1Pinned_ = true;

			Debug::Log("Player 2がPlayer 1を押さえ込みました。", true);
		}
		// Player 1が攻撃していない場合は20％で成功
		else if (rand() % 100 < PINNING_SUCCESS_PERCENT)
		{
			isPinning_ = true;
			escapeProgress_ = 0.0f;
			pinningElapsed_ = 0.0f;
			isPlayer1Pinned_ = true;

			Debug::Log("Player 2の通常攻撃が成功しました。", true);
		}
		else
		{
			Debug::Log("Player 2の通常攻撃は失敗しました。", true);
		}
	}
}

//描画
void TestScene::Draw()
{
	// Player 1のモデルが正常に読み込まれている場合
	if (modelHandle_ >= 0)
	{
		// FBXモデルを描画する
		Model::Draw(modelHandle_);
	}

	// Player 2のモデルが正常に読み込まれている場合
	if (modelHandle2_ >= 0)
	{
		// FBXモデルを描画する
		Model::Draw(modelHandle2_);
	}
	// コライダーエディターが有効な場合は当たり判定を3D表示する
	if (isColliderEditorEnabled_)
	{
		if (thumbCollider1_ != nullptr) thumbCollider1_->Draw(XMFLOAT3(0.0f, 0.0f, 0.0f));
		if (thumbCollider2_ != nullptr) thumbCollider2_->Draw(XMFLOAT3(0.0f, 0.0f, 0.0f));
		char editorInfo[256];
		float dx = thumbCollider1_->GetCenter().x - thumbCollider2_->GetCenter().x;
		float dy = thumbCollider1_->GetCenter().y - thumbCollider2_->GetCenter().y;
		float dz = thumbCollider1_->GetCenter().z - thumbCollider2_->GetCenter().z;
		float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
		bool isContact = distance <= colliderRadius1_ + colliderRadius2_;
		sprintf_s(editorInfo, "COLLIDER EDITOR PLAYER: %d", selectedColliderPlayer_);
		colliderEditorText_.Draw(20, 145, editorInfo);
		sprintf_s(editorInfo, "P1 OFFSET %.2f %.2f %.2f R %.2f", colliderOffset1_.x, colliderOffset1_.y, colliderOffset1_.z, colliderRadius1_);
		colliderEditorText_.Draw(20, 175, editorInfo);
		sprintf_s(editorInfo, "P2 OFFSET %.2f %.2f %.2f R %.2f", colliderOffset2_.x, colliderOffset2_.y, colliderOffset2_.z, colliderRadius2_);
		colliderEditorText_.Draw(20, 205, editorInfo);
		sprintf_s(editorInfo, "DISTANCE %.3f CONTACT %s", distance, isContact ? "YES" : "NO");
		colliderEditorText_.Draw(20, 235, editorInfo);
		colliderEditorText_.Draw(20, 265, "1/2 SELECT NUM4/6 X NUM8/2 Y NUM7/9 Z");
		colliderEditorText_.Draw(20, 295, "NUM+/- RADIUS NUM0 RESET HOME RESET ALL");
	}

	// 試合中の操作方法と状態を常時表示する
	char statusText[256];
	colliderEditorText_.Draw(20, 20, "P1: W ATTACK / A,D TURN / S ESCAPE");
	colliderEditorText_.Draw(20, 45, "P2: UP ATTACK / LEFT,RIGHT TURN / DOWN ESCAPE");
	colliderEditorText_.Draw(20, 70, "R: RESTART   F1: COLLIDER EDITOR");
	if (winner_ == 0 && isPinning_)
	{
		sprintf_s(statusText, "PINNING! ESCAPE: %.0f%%", (std::min)(100.0f, escapeProgress_ * 100.0f));
		colliderEditorText_.Draw(20, 100, statusText);
	}
	else if (winner_ == 1) colliderEditorText_.Draw(20, 100, "PLAYER 1 WIN! PRESS R TO RESTART");
	else if (winner_ == 2) colliderEditorText_.Draw(20, 100, "PLAYER 2 WIN! PRESS R TO RESTART");
	else colliderEditorText_.Draw(20, 100, "FIGHT! ATTACK TO TOUCH OPPONENT THUMB");

}

//開放
void TestScene::Release()
{
	// Player 1のモデルを解放する
	if (modelHandle_ >= 0)
	{
		Model::Release(modelHandle_);
		modelHandle_ = -1;
	}

	// Player 2のモデルを解放する
	if (modelHandle2_ >= 0)
	{
		Model::Release(modelHandle2_);
		modelHandle2_ = -1;
	}
	delete thumbCollider1_;
	thumbCollider1_ = nullptr;
	delete thumbCollider2_;
	thumbCollider2_ = nullptr;
	colliderEditorText_.Release();

}
