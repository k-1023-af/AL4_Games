#pragma once
#include "Formula.h"
#include "WorldUpdate.h"
#include "KamataEngine.h"
#include "Entity.h"
#define NOMINMAX
#include "Windows.h"
#include <algorithm>
#include <numbers>
#include <array>
#include <vector>

using namespace KamataEngine;

//class MapChip3D;
class Enemy3D;
class Key;

class Player3D : public Entity {
public:
	Player3D() = default;
	~Player3D() override = default;

	void Initialize(Camera* camera, const Vector3& position) override;
	void Update() override;
	void Draw(Camera& camera) override;

	void EnemyCollision(Enemy3D* enemy);
	void KeyCollision(Key* key);

	bool CanBackAttack(const Enemy3D* enemy) const;
	void TryMeleeAttack(const std::list<Enemy3D*>& enemies);

	bool HasKey() const { return hasKey_; }
	void SetHasKey(bool hasKey) { hasKey_ = hasKey; }

private:

	Vector4 normalColor_ = { 0.0f, 0.0f, 1.0f, 1.0f };
	//Vector4 aimColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };

	bool hasKey_ = false;
	bool canBackAttack_ = false;

	//==============================================================================
	//  Constants
	//==============================================================================
	static inline const float kAcceleration = 0.015f;
	static inline const float kLimitRunSpeed = 4.0f;
	static inline const float kAttenuation = 0.15f;
	static inline const float kArrowLength = 2.8f;

	static inline const float kKnockbackForce = 0.25f;			// tune to match kAttenuation
	static inline const float kBackAttackDotThreshold = -0.5f;	// ~120 degree rear cone

protected:
	bool CanUnlockBlocks() const override { return hasKey_; }
	void OnUnlockBlock(uint32_t xIndex, uint32_t zIndex) override {
		(void)xIndex;
		(void)zIndex;
		hasKey_ = false;	// consumed key
	}
};

