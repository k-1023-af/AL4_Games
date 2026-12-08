#pragma once
#include "WorldUpdate.h"
#include "Player3D.h"
#include "Enemy3D.h"
#include "Key.h"
#include "Jewel.h"
#include "MapChip3D.h"
#include "CameraController.h"
#include "Fade.h"
#include "Skydome.h"
#include "KamataEngine.h"

using namespace KamataEngine;

class WorldUpdate;

class GameScene {
public:

	GameScene();
	~GameScene();

	void Initialize();
	void Update();
	void Draw();
	void ChangePhase();
	void CheckAllCollisions();
	void GenerateFieldObjects();
	void CreateHitEffect(const Vector3& position);

	bool IsFinished() const { return finished_; }

	enum class Phase {
		kFadeIn,
		kPlay,
		kGoalReveal,
		kDeath,
		kFadeOut,
	};

private:
	Phase phase_ = Phase::kFadeIn;

	//==============================================================================
	//  Lists
	//==============================================================================
	std::list<Enemy3D*> enemies_;
	//std::list<HitEffect*> hitEffects_;
	std::list<Key*> keys_;
	std::list<Jewel*> jewels_;
	std::vector<std::vector<bool>> isVisible_;
	std::vector<std::vector<WorldTransform*>> worldTransformBlocks_;

	//==============================================================================
	//  Entities
	//==============================================================================
	Player3D* player_ = nullptr;
	WorldUpdate worldUpdater_;
	Skydome modelSkydome_;
	MapChip3D* mapChipField_ = nullptr;
	Fade* fade_ = nullptr;
	WorldTransform goalTransform_;

	//==============================================================================
	//  Models / Sprites
	//==============================================================================

	Model* modelBlock_ = nullptr;
	Model* modelGate_ = nullptr;
	Model* modelGoal_ = nullptr;

	uint32_t key0_ = 0;
	uint32_t key1_ = 0;
	uint32_t jewel0_ = 0;
	uint32_t jewel1_ = 0;
	uint32_t attack0_ = 0;
	uint32_t attack1_ = 0;
	uint32_t look0_ = 0;
	uint32_t look1_ = 0;

	Sprite* key0Sprite_ = nullptr;
	Sprite* key1Sprite_ = nullptr;
	Sprite* jewel0Sprite_ = nullptr;
	Sprite* jewel1Sprite_ = nullptr;
	Sprite* attack0Sprite_ = nullptr;
	Sprite* attack1Sprite_ = nullptr;
	Sprite* look0Sprite_ = nullptr;
	Sprite* look1Sprite_ = nullptr;

	//==============================================================================
	//  Sound
	//==============================================================================

	enum class BGMState {
		kNone,
		kSneaky,
		kAlert,
	};
	BGMState currentBGM_ = BGMState::kNone;

	bool hasSoundPlayed_ = false;
	
	uint32_t sneakyBGM_;
	uint32_t alertBGM_;
	uint32_t clearSE_;
	uint32_t gameOver_;

	uint32_t bgmVoiceHandle_ = 0;

	//==============================================================================
	//  Camera and Debug
	//==============================================================================
	CameraController* targetCamera_;
	Camera* camera_ = nullptr;
	//DebugCamera* debugCamera_ = nullptr;
	PrimitiveDrawer* primitiveDrawer_ = PrimitiveDrawer::GetInstance();

	//==============================================================================
	//  Flags
	//==============================================================================
	//bool isDebugCameraActive_ = false;
	bool finished_ = false;
	bool hasGoal_ = false;
	bool isGoalActive_ = false;
	bool hasTriggeredGoalReveal_ = false;

	float gameOverFreezeTimer_ = 0.0f;
	static inline const float kGameOverFreezeDuration = 1.0f;
};

