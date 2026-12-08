#pragma once
#include "WorldUpdate.h"
#include "MapChip3D.h"
#include <3d/Camera.h>
#include "Player3D.h"

using namespace KamataEngine;

class Player3D;		// forward
class GameScene;	// forward

class Enemy3D : public Entity {

public:
	enum class Behavior {
		kWalk,
		kUnknown,
		kAlert,
		kReturn,
		kDeath,
	};

	enum class DeathPhase {
		kBefore,
		kAnimation,
		kLayThere,
		kDisappear,
	};
	enum class ReturnPhase {
		kPause,
		kWalkBack,
		kDisappear,
		kReappear,
	};

	Enemy3D() = default;
	~Enemy3D() override { delete model_; }

	void Initialize(Camera* camera, const Vector3& position) override;
	void Update() override;
	void Draw(Camera& camera) override;

	void OnCollision(const Player3D* player, GameScene* gamescene);
	void SetTarget(const Player3D* target) { target_ = target; }
	void SetInitialRotationY(float rotationY) {
		spawnRotationY_ = rotationY;
		transform_.rotation_.y = rotationY;
		UpdateWorldMatrix();
	}

	Vector3 GetForwardDirection() const;
	void ApplyKnockback(const Vector3& direction, float force);

	void SetHeldKey(Key* key);
	void DropKey();
	bool IsStunned() const { return isStunned_; }
	void SetStunned(bool stunned);

	bool CanSeePlayer() const;
	bool IsChasingPlayer() const {
		return !isDead_ && !isStunned_ && behavior_ == Behavior::kAlert;
	}
	void SetRedAlert(bool redAlert) { isRedAlert_ = redAlert; }
	
	Behavior behavior_ = Behavior::kWalk;
	Behavior behaviorRequest_ = Behavior::kUnknown;
	DeathPhase deathPhase_ = DeathPhase::kBefore;

private:

	const Player3D* target_ = nullptr;
	Key* heldKey_ = nullptr;

	//=========================================================================
	// Behavior
	//=========================================================================
	void BehaviorWalkInitialize();
	void BehaviorWalkUpdate();
	void BehaviorAlertInitialize();
	void BehaviorAlertUpdate();
	void BehaviorReturnInitialize();
	void BehaviorReturnUpdate();
	void BehaviorDeathInitialize();
	void BehaviorDeathUpdate();

	void ResolveEnemyCollision(Enemy3D* other);

	
	bool HasLineOfSightTo(const Vector3& targetPosition) const;
	
	ReturnPhase returnPhase_ = ReturnPhase::kPause;

	Vector3 spawnPosition_ = { 0.0f, 0.0f, 0.0f };
	Vector3 prevPosition_ = { 0.0f, 0.0f, 0.0f };
	float spawnRotationY_ = 0.0f;
	float returnPauseTimer_ = 0.0f;
	float returnTimer_ = 0.0f;
	float stuckTimer_ = 0.0f;


	float alertTimer_ = 0.0f;
	float walkTimer_ = 0.0f;
	float animDuration_ = 20.0f;
	float lingerDuration_ = 20.0f;
	uint32_t deathParameter_ = 0;

	bool isRedAlert_ = false;
	bool isStunned_ = false;
	float stunTimer_ = 0.0f;

	//=========================================================================
	// Constants
	//=========================================================================
	//static inline const float kWalkSpeed_ = 0.05f;
	static inline const float kWalkMotionAngleStart = 60.0f;
	static inline const float kWalkMotionAngleEnd = 90.0f;
	//static inline const float kWalkMotionTime = 1.0f;

	static inline const float kAlertLoseSightTime = 2.0f; // Time in seconds before losing sight of the player

	static inline const float kReturnPauseTime = 1.0f;
	static inline const float kReturnTeleportTime = 0.25f;
	static inline const float kDefaultScale = 0.5f;
	static inline const float kStuckTimeLimit = 2.0f;	// Triggers teleport return
	static inline const float kReturnSpeed = 0.03f;		// reutning walk speed

	static inline const float kSightRange = 4.0f;
	static inline const float kSightAngle = 0.52360f; // Half-angle of vision cone (~30 deg, total 60 deg)
	static inline const float kChaseSpeed = 0.04f;
	static inline const float kTurnSpeed = 0.1f;

};

