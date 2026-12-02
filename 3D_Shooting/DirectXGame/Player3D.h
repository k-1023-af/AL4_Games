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

class Player3D : public Entity {
public:
	Player3D() = default;
	~Player3D() override = default;

	void Initialize(Camera* camera, const Vector3& position) override;
	void Update() override;
	void Draw(Camera& camera) override;

	void EnemyCollision(Enemy3D* enemy);

private:

	Vector4 normalColor_ = { 0.0f, 0.0f, 1.0f, 1.0f };
	//Vector4 aimColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };

	//==============================================================================
	//  Constants
	//==============================================================================
	static inline const float kAcceleration = 0.01f;
	static inline const float kLimitRunSpeed = 3.0f;
	static inline const float kAttenuation = 0.15f;
	static inline const float kArrowLength = 2.8f;
};

