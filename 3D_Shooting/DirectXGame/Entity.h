#pragma once
#include "KamataEngine.h"
#include "Formula.h"
#include "WorldUpdate.h"
#include "MapChip3D.h"
#include <array>

using namespace KamataEngine;

class Entity
{
public:
	enum class LookDirection {
		kLeft,
		kRight,
		kFront,
		kBack,
		kNone
	};

	Entity() = default;
	virtual ~Entity() = default;

	virtual void Initialize(Camera* camera, const Vector3& position) = 0;
	virtual void Update() = 0;
	virtual void Draw(Camera& camera);

	//==============================================================================
	//  Getters
	//==============================================================================
	virtual Vector3 GetWorldPosition() const;
	virtual AABB GetAABB() const;
	const WorldTransform& GetTransform() const { return transform_; }
	WorldTransform& GetTransform() { return transform_; }
	const Vector3& GetVelocity() const { return velocity_; }
	void SetVelocity(const Vector3& velocity) { velocity_ = velocity; }
	//Vector3 GetScale();
	//Vector3 GetRotation();
	LookDirection GetLookDirection() const { return lookDirection_; }
	
	bool IsDead() const { return isDead_; }
	bool IsCollisionDisabled() const { return isCollisionDisabled_; }
	bool IsAttack() const { return isAttack_; }
	bool IsAiming() const { return isAiming_; }

	void SetMapChipField(MapChip3D* mapChipField) { mapChipField_ = mapChipField; }

protected:
	WorldTransform transform_;
	WorldUpdate worldUpdater_;
	Model* model_ = nullptr;
	ObjectColor objectColor_;
	Camera* camera_ = nullptr;
	MapChip3D* mapChipField_ = nullptr;

	LookDirection lookDirection_ = LookDirection::kFront;
	Vector3 velocity_ = { 0.0f, 0.0f, 0.0f };
	Vector3 aimDirection_ = { 0.0f, 0.0f, -1.0f };
	bool isDead_ = false;
	bool isCollisionDisabled_ = false;
	bool isAttack_ = false;
	bool isAiming_ = false;

	//==============================================================================
	// Constants(can be overridden or made virtual)
	//==============================================================================
	static inline const float kWidth	= 0.8f;
	static inline const float kHeight	= 0.8f;
	static inline const float kDepth	= 0.8f;
	static inline const float kBlank = 0.01f;
	static inline const float pi = std::numbers::pi_v<float>;
	//static inline const float kArrowLength = 2.8f;

	//==============================================================================
	//  Collision
	//==============================================================================
	enum Corner {
		//kRightBottom,	// (+kWidth/2.0f, -kHeight/2.0f, 0.0f)
		//kLeftBottom,	// (-kWidth/2.0f, -kHeight/2.0f, 0.0f)
		//kRightTop,	// (+kWidth/2.0f, +kHeight/2.0f, 0.0f)
		//kLeftTop,		// (-kWidth/2.0f, +kHeight/2.0f, 0.0f)

		kRightFront,	// (+kWidth/2.0f, 0.0f, -kDepth/2.0f)
		kLeftFront,		// (-kWidth/2.0f, 0.0f, -kDepth/2.0f)
		kRightBack,		// (+kWidth/2.0f, 0.0f, +kDepth/2.0f)
		kLeftBack,		// (-kWidth/2.0f, 0.0f, +kDepth/2.0f)

		//kBottomFront,	// (0.0f, -kHeight/2.0f, -kDepth/2.0f)
		//kTopFront,	// (0.0f, +kHeight/2.0f, -kDepth/2.0f)
		//kBottomBack,	// (0.0f, -kHeight/2.0f, +kDepth/2.0f)
		//kTopBack,		// (0.0f, +kHeight/2.0f, +kDepth/2.0f)

		kNumCorner,		// Offset number
	};
	struct CollisionMapInfo {
		//bool landingFlag = false;
		bool xWallLeft = false;
		bool xWallRight = false;
		bool zWallFront = false;
		bool zWallBack = false;
		Vector3 move;
	};

	//==============================================================================
	// Helpers for derived classes
	//==============================================================================
	void UpdateWorldMatrix();
	void MoveAndCollide(CollisionMapInfo& info);
	void MapCollisionX(CollisionMapInfo& info);
	void MapCollisionZ(CollisionMapInfo& info);
	void ClampHorizontalSpeed(float maxSpeed);
	float GetHorizontalSpeed() const;
	bool ResolveCornerCollision(const Vector3& oldPos, const Vector3& newPos, bool checkX, bool checkZ);
	Vector3 GetCornerPosition(const Vector3& center, Corner corner) const;

	virtual bool CanUnlockBlocks() const { return false; }
	virtual void OnUnlockBlock(uint32_t xIndex, uint32_t zIndex) { (void)xIndex; (void)zIndex; }
};

