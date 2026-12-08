#include "GameScene.h"


void GameScene::Initialize()
{
	//==============================================================================
	//  Fade
	//==============================================================================
	fade_ = new Fade();
	fade_->Initialize();
	fade_->Start(Fade::Status::FadeIn, 1.0f);

	phase_ = Phase::kFadeIn;

	//==============================================================================
	//  MapChip Data
	//==============================================================================
	mapChipField_ = new MapChip3D();
	mapChipField_->ResetMapChipData(); // Reset the map chip data to default values
	mapChipField_->LoadMapChipData("./Resources/stage.csv");

	//==============================================================================
	//  Sound
	//==============================================================================
	
	clearSE_ = Audio::GetInstance()->LoadWave("sounds/clear.wav");
	gameOver_ = Audio::GetInstance()->LoadWave("sounds/gameOver.wav");

	alertBGM_ = Audio::GetInstance()->LoadWave("sounds/ninja.wav");
	sneakyBGM_ = Audio::GetInstance()->LoadWave("sounds/sneaky.wav");

	bgmVoiceHandle_ = Audio::GetInstance()->PlayWave(sneakyBGM_, true, 0.5f);
	currentBGM_ = BGMState::kSneaky;

	//==============================================================================
	//  HUD
	//==============================================================================

	key0_ = TextureManager::Load("./Resources/key0.png");
	key1_ = TextureManager::Load("./Resources/key1.png");
	jewel0_ = TextureManager::Load("./Resources/jewel0.png");
	jewel1_ = TextureManager::Load("./Resources/jewel1.png");
	attack0_ = TextureManager::Load("./Resources/attack0.png");
	attack1_ = TextureManager::Load("./Resources/attack1.png");
	look0_ = TextureManager::Load("./Resources/look0.png");
	look1_ = TextureManager::Load("./Resources/look1.png");

	key0Sprite_ = Sprite::Create(key0_, { 0.0f, 318.0f }, { 1.0f, 1.0f, 1.0f, 0.25f });
	key1Sprite_ = Sprite::Create(key1_, { 0.0f, 318.0f });
	jewel0Sprite_ = Sprite::Create(jewel0_, { 0.0f, 414.0f }, { 1.0f, 1.0f, 1.0f, 0.25f });
	jewel1Sprite_ = Sprite::Create(jewel1_, { 0.0f, 414.0f });
	attack0Sprite_ = Sprite::Create(attack0_, { 0.0f, 126.0f }, {1.0f, 1.0f, 1.0f, 0.25f});
	attack1Sprite_ = Sprite::Create(attack1_, { 0.0f, 126.0f });
	look0Sprite_ = Sprite::Create(look0_, { 0.0f, 222.0f }, { 1.0f, 1.0f, 1.0f, 0.25f });
	look1Sprite_ = Sprite::Create(look1_, { 0.0f, 222.0f });


	key0Sprite_->SetSize({96.0f, 96.0f});
	key1Sprite_->SetSize({96.0f, 96.0f});
	jewel0Sprite_->SetSize({96.0f, 96.0f});
	jewel1Sprite_->SetSize({96.0f, 96.0f});
	attack0Sprite_->SetSize({96.0f, 96.0f});
	attack1Sprite_->SetSize({96.0f, 96.0f});
	look0Sprite_->SetSize({96.0f, 96.0f});
	look1Sprite_->SetSize({96.0f, 96.0f});

	//==============================================================================
	//  Camera
	//==============================================================================
	camera_ = new Camera();
	camera_->Initialize();
	//camera_->rotation_ = { -18.0f, 0.0f, 0.0f };
	//camera_->translation_ = { 12.0f, 10.0f, -5.0f };
	camera_->nearZ = 0.1f;
	camera_->farZ = 20000.0f;

	PrimitiveDrawer::GetInstance()->SetCamera(camera_);

	GenerateFieldObjects();

	targetCamera_ = new CameraController();
	targetCamera_->Initialize(camera_);
	targetCamera_->SetTarget(player_);
	targetCamera_->Reset();

	//CenterCameraOnPlayer(); or
	//Initiate Camera target


	modelSkydome_.Initialize();
}

void GameScene::Update()
{

	//==============================================================================
	//  Update Sound
	//==============================================================================
	// Determine whether any active enemy is in the alert/chasing phase
	bool isAnyEnemyAlert = false;
	if (phase_ == Phase::kPlay || phase_ == Phase::kGoalReveal) {
		for (Enemy3D* enemy : enemies_) {
			if (enemy && enemy->IsChasingPlayer()) {
				isAnyEnemyAlert = true;
				break;
			}
		}
	}

	BGMState desiredBGM = isAnyEnemyAlert ? BGMState::kAlert : BGMState::kSneaky;
	if (desiredBGM != currentBGM_) {
		Audio::GetInstance()->StopWave(bgmVoiceHandle_);
		uint32_t nextSound = (desiredBGM == BGMState::kAlert) ? alertBGM_ : sneakyBGM_;

		bgmVoiceHandle_ = Audio::GetInstance()->PlayWave(nextSound, true, 0.5f);
		currentBGM_ = desiredBGM;

		//if (gameOver_) {
		//	Audio::GetInstance()->StopWave(bgmVoiceHandle_);
		//}
	}

	// 
	//==============================================================================
	//  Update Phase
	//==============================================================================
	ChangePhase();

	switch (phase_) {
	case GameScene::Phase::kFadeIn:
		fade_->Update();
		break;
	case GameScene::Phase::kPlay:
	{
		fade_->Update();

		//==============================================================================
		//  Update Player
		//==============================================================================
		player_->Update();
		player_->TryMeleeAttack(enemies_);

		//==============================================================================
		//  Update Enemies + Items
		//==============================================================================

		bool anyEnemyChasing = false;
		for (Enemy3D* enemy : enemies_) {
			if (!enemy || enemy->IsDead() || enemy->IsStunned()) {
				continue;
			}
			if (enemy->CanSeePlayer()) {
				anyEnemyChasing = true;
				break;
			}
		}
		for (Enemy3D* enemy : enemies_) {
			if (!enemy || enemy->IsDead()) {
				continue;
			}
			bool isThisEnemyChasing = !enemy->IsStunned() && enemy->CanSeePlayer();
			enemy->SetRedAlert(anyEnemyChasing && !isThisEnemyChasing);
			enemy->Update();
		}

		for (Key* key : keys_) {
			if (key) {
				key->Update();
			}
		}
		for (Jewel* jewel : jewels_) {
			if (jewel) {
				jewel->Update();
			}
		}

		//==============================================================================
		//  Update Camera
		//==============================================================================
		targetCamera_->Update();

		//==============================================================================
		//  Update MapChip Data
		//==============================================================================

		for (size_t i = 0; i < worldTransformBlocks_.size(); ++i) {
			std::vector<WorldTransform*>& worldTransformBlockLine = worldTransformBlocks_[i];
			for (size_t j = 0; j < worldTransformBlockLine.size(); ++j) {
				WorldTransform* worldTransformBlock = worldTransformBlockLine[j];
				if (!worldTransformBlock)
					continue;

				worldUpdater_.Update(*worldTransformBlock);
			}
		}
		/// collision
		CheckAllCollisions();

		break;
	}
	//==============================================================================
	//  Update Goal Reveal
	//==============================================================================

	case GameScene::Phase::kGoalReveal:
		targetCamera_->Update();
		if (hasGoal_) {
			worldUpdater_.Update(goalTransform_);
		}
		break;

	//==============================================================================
	//  Update Death Phase
	//==============================================================================
	case GameScene::Phase::kDeath:
		for (size_t i = 0; i < worldTransformBlocks_.size(); ++i) {
			std::vector<WorldTransform*>& worldTransformBlockLine = worldTransformBlocks_[i];
			for (size_t j = 0; j < worldTransformBlockLine.size(); ++j) {
				WorldTransform* worldTransformBlock = worldTransformBlockLine[j];
				if (!worldTransformBlock)
					continue;
		
				worldUpdater_.Update(*worldTransformBlock);
			}
		}
		break;
	case GameScene::Phase::kFadeOut:
		fade_->Update();
		break;
	}


#ifdef _DEBUG
	//==============================================================================
	//  Update ImGui
	//==============================================================================
	
	ImGui::Begin("Camera");

	const char* modeNames[] = { "Follow", "Aim", "Objective", "Debug" };
	int currentMode = static_cast<int>(targetCamera_->GetMode());
	if (ImGui::Combo("Camera Mode", &currentMode, modeNames, IM_ARRAYSIZE(modeNames))) {
		targetCamera_->SetMode(static_cast<CameraMode>(currentMode));
	}


	//if (Input::GetInstance()->TriggerKey(DIK_RSHIFT)) {
	//	isDebugCameraActive_ = true;
	//}
	//if (isDebugCameraActive_) {
	//	debugCamera_->Update();
	//	AxisIndicator::GetInstance()->SetVisible(true);
	//	camera_->matView = debugCamera_->GetCamera().matView;
	//	camera_->matProjection = debugCamera_->GetCamera().matProjection;
	//	camera_->TransferMatrix();
	//
	//	if (Input::GetInstance()->TriggerKey(DIK_RETURN)) {
	//		isDebugCameraActive_ = false;
	//		//PrimitiveDrawer::GetInstance()->SetCamera(camera_);
	//	}
	//}
	//else {
	//	camera_->UpdateMatrix();
	//}

	ImGui::Separator();
	ImGui::DragFloat3("Camera Rotate", &targetCamera_->GetTargetRotation().x, 0.01f, -10.0f, 10.0f);
	ImGui::DragFloat3("Target Offset", &targetCamera_->GetTargetOffset().x, 0.1f, -100.0f, 100.0f);
	if (ImGui::Button("Reset Camera")) {
		targetCamera_->Reset();
	}
	
	ImGui::End();

	ImGui::Begin("Player");
	WorldTransform& playerTransform = player_->GetTransform();
	ImGui::DragFloat3("Player Scale", &playerTransform.scale_.x, 0.01f, 0.01f, 10.0f);
	ImGui::DragFloat3("Player Rotate", &playerTransform.rotation_.x, 0.01f, -10.0f, 10.0f);
	ImGui::DragFloat3("Player Translate", &playerTransform.translation_.x, 0.05f, -100.0f, 100.0f);
	if (ImGui::Button("Reset Transform")) {
		playerTransform.scale_ = { 0.5f, 0.5f, 0.5f };
		playerTransform.rotation_ = { 0.0f, 0.0f, 0.0f };
		playerTransform.translation_ = { 0.0f, 0.0f ,0.0f };
	}

	ImGui::End();

	ImGui::Begin("Mouse");
	ImVec2 mousePos = ImGui::GetMousePos();
	ImGui::Text("Mouse Position: (%.1f, %.1f)", mousePos.x, mousePos.y);
	ImGui::End();

	ImGui::Render();

#endif
	

}

void GameScene::Draw()
{

	Model::PreDraw();

	//==============================================================================
	//  Draw Sky + Backgrounds
	//==============================================================================
	if (hasGoal_ && isGoalActive_ && modelGoal_) {
		modelGoal_->Draw(goalTransform_, *camera_);
	}
	//==============================================================================
	//  Draw MapChip Data + Grid
	//==============================================================================
	//draw blocks
	for (uint32_t i = 0; i < worldTransformBlocks_.size(); ++i) {
		for (uint32_t j = 0; j < worldTransformBlocks_[i].size(); ++j) {
			WorldTransform* worldTransformBlock = worldTransformBlocks_[i][j];

			if (!worldTransformBlock || !isVisible_[i][j]) {
				continue;
			}
			MapChipType type = mapChipField_->GetMapChipTypeByIndex(j, i);
			if (type == MapChipType::kBlock) {
				modelBlock_->Draw(*worldTransformBlock, *camera_);
			}
			else if (MapChip3D::IsKeyGateType(type)) {
				modelGate_->Draw(*worldTransformBlock, *camera_);
			}
		}
	}

	for (int i = 0; i < 200; i++) {
		PrimitiveDrawer::GetInstance()->DrawLine3d({ (-100.0f + (float)i * 1.0f), 0, -100.0f }, { (-100.0f + (float)i * 1.0f), 0, 100.0f }, { 1.0f, 1.0f, 1.0f, 0.1f }); // start, end, color
	
		PrimitiveDrawer::GetInstance()->DrawLine3d({ -100, 0, (-100.0f + (float)i * 1.0f) }, { 100, 0, (-100.0f + (float)i * 1.0f) }, { 1.0f, 1.0f, 1.0f, 0.1f }); // start, end, color
	}

	Model::PostDraw();

	
	//==============================================================================
	//  Draw Models + Player + Enemies + Items
	//==============================================================================
	modelSkydome_.Draw(*camera_);

	for (Enemy3D* enemy : enemies_) {
		if (enemy && !enemy->IsDead()) {
			enemy->Draw(*camera_);
		}
	}
	player_->Draw(*camera_);
	for (Key* key : keys_) {
		if (key && !key->IsDead()) {
			key->Draw(*camera_);
		}
	}
	for (Jewel* jewel : jewels_) {
		if (jewel && !jewel->IsDead()) {
			jewel->Draw(*camera_);
		}
	}

	Sprite::PreDraw();
	//==============================================================================
	//  Draw HUD
	//==============================================================================

	
	if (player_->HasKey()) {
		key1Sprite_->Draw();
	}
	else {
		key0Sprite_->Draw();
	}
	
	if (player_->HasJewel()) {
		jewel1Sprite_->Draw();
	}
	else {
		jewel0Sprite_->Draw();
	}
	
	if (player_->IsAttackReady()) {
		attack1Sprite_->Draw();
	}
	else {
		attack0Sprite_->Draw();
	}
	
	//look0Sprite_->Draw();
	look1Sprite_->Draw();

	fade_->Draw();
	Sprite::PostDraw();
}

void GameScene::ChangePhase()
{
	switch (phase_) {
	case GameScene::Phase::kFadeIn:
		if (fade_->IsFinished()) {
			phase_ = GameScene::Phase::kPlay;
		}
		break;
	case Phase::kPlay: 
	{
		if (hasGoal_ && !hasTriggeredGoalReveal_ && player_->HasJewel()) {
			hasTriggeredGoalReveal_ = true;
			isGoalActive_ = true;
			targetCamera_->StartObjectivePan(goalTransform_.translation_, 1.0f);
			phase_ = Phase::kGoalReveal;
			break;
		}

		int spottingEnemies = 0;
		for (Enemy3D* enemy : enemies_) {
			if (!enemy || enemy->IsDead() || enemy->IsStunned()) {
				continue;
			}

			if (enemy->CanSeePlayer()) {
				spottingEnemies++;
			}
		}

		if (player_->IsDead() || spottingEnemies >= 2) {
			gameOverFreezeTimer_ = kGameOverFreezeDuration;
			
			Audio::GetInstance()->PlayWave(gameOver_, false, 0.8f);
			phase_ = Phase::kDeath;
		}

		break;
	}
	case Phase::kGoalReveal:
		if (targetCamera_->IsObjectivePanFinished()) {
			phase_ = Phase::kPlay;
		}
		break;

	case Phase::kDeath:
		Audio::GetInstance()->StopWave(bgmVoiceHandle_);
		gameOverFreezeTimer_ -= 1.0f / 60.0f;
		if (gameOverFreezeTimer_ <= 0.0f) {
			fade_->Start(Fade::Status::FadeOut, 1.0f);
			phase_ = Phase::kFadeOut;
		}
		break;
	case Phase::kFadeOut:
		if (fade_->IsFinished()) {
			finished_ = true;
		}
		break;
	}
}

void GameScene::CheckAllCollisions()
{
	if (!player_ || player_->IsDead()) return;

	AABB playerAABB = player_->GetAABB();

	for (Enemy3D* enemy : enemies_) {
		if (!enemy || enemy->IsDead() || enemy->IsCollisionDisabled()) {
			continue;
		}
	
		AABB enemyAABB = enemy->GetAABB();
		if (IsCollisionAABB(playerAABB, enemyAABB)) {
			player_->EnemyCollision(enemy);
			enemy->OnCollision(player_, this);

			playerAABB = player_->GetAABB(); // Update player's AABB for multiple collisions in the same frame
		}
	}

	for (Key* key : keys_) {
		if (key && !key->IsDead()) {
			player_->KeyCollision(key);
		}
	}
	for (Jewel* jewel : jewels_) {
		if (jewel && !jewel->IsDead()) {
			player_->JewelCollision(jewel);
		}
	}
	////remove fully dead enemies here

	if (hasGoal_ && isGoalActive_) {
		AABB goalAABB;
		goalAABB.min = { goalTransform_.translation_.x - 0.5f, goalTransform_.translation_.y - 0.5f, goalTransform_.translation_.z - 0.5f };
		goalAABB.max = { goalTransform_.translation_.x + 0.5f, goalTransform_.translation_.y + 0.5f, goalTransform_.translation_.z + 0.5f };

		if (IsCollisionAABB(playerAABB, goalAABB)) {
			Audio::GetInstance()->PlayWave(clearSE_, false, 0.8f);
			fade_->Start(Fade::Status::FadeOut, 1.0f);
			phase_ = Phase::kFadeOut;
		}
	}
}

void GameScene::GenerateFieldObjects()
{
	uint32_t numBlockZAxis = mapChipField_->GetNumBlockZAxis();
	uint32_t numBlockXAxis = mapChipField_->GetNumBlockXAxis();

	worldTransformBlocks_.resize(numBlockZAxis);
	isVisible_.resize(numBlockZAxis);

	for (uint32_t i = 0; i < numBlockZAxis; ++i) {
		worldTransformBlocks_[i].resize(numBlockXAxis);
		isVisible_[i].resize(numBlockXAxis, false);
	}

	for (uint32_t i = 0; i < numBlockZAxis; ++i) {
		for (uint32_t j = 0; j < numBlockXAxis; ++j) {
			//if (mapChipField_->GetMapChipTypeByIndex(j, i) == MapChipType::kBlock) {
			//	WorldTransform* worldTransform = new WorldTransform();
			//	worldTransform->Initialize();
			//	worldTransform->scale_ = { 1.0f, 1.0f, 1.0f };
			//	worldTransform->rotation_ = { 0.0f, 0.0f, 0.0f };
			//	worldTransform->translation_ = mapChipField_->GetMapChipPositionByIndex(j, i);
			//
			//	worldTransformBlocks_[i][j] = worldTransform;
			//	isVisible_[i][j] = true;
			//}

			Vector3 mapPosition = mapChipField_->GetMapChipPositionByIndex(j, i);
			MapChipType type = mapChipField_->GetMapChipTypeByIndex(j, i);

			switch (type) {
				case MapChipType::kBlock:
				{
					WorldTransform* worldTransform = new WorldTransform();
					worldTransform->Initialize();
					worldTransform->scale_ = { 1.0f, 1.0f, 1.0f };
					worldTransform->rotation_ = { 0.0f, 0.0f, 0.0f };
					worldTransform->translation_ = mapPosition;

					worldTransformBlocks_[i][j] = worldTransform;
					isVisible_[i][j] = true;
					break;
				}
				case MapChipType::kKeyGateX:
				case MapChipType::kKeyGateZ:
				{
					WorldTransform* worldTransform = new WorldTransform();
					worldTransform->Initialize();
					worldTransform->scale_ = { 1.0f, 1.0f, 1.0f };
					worldTransform->rotation_ = {
						0.0f,
						(type == MapChipType::kKeyGateZ) ? std::numbers::pi_v<float> *0.5f : 0.0f,
						0.0f
					};
					worldTransform->translation_ = mapPosition;

					worldTransformBlocks_[i][j] = worldTransform;
					isVisible_[i][j] = true;
					break;
				}
				case MapChipType::kPlayer:
				{
					// stop multiple instances of player from spawning
					//assert(player_ == nullptr && "自キャラを二重に配置しようとしています");

					player_ = new Player3D();
					Vector3 playerPosition = mapPosition;
					player_->Initialize(camera_, playerPosition);
					player_->SetMapChipField(mapChipField_);
					break;
				}
				case MapChipType::kEnemy1:
				case MapChipType::kEnemyUp:
				case MapChipType::kEnemyDown:
				case MapChipType::kEnemyLeft:
				case MapChipType::kEnemyRight:
				{
					float yaw = std::numbers::pi_v<float>; // Default: Down (-Z)
					if (type == MapChipType::kEnemyUp) {
						yaw = 0.0f;
					}
					else if (type == MapChipType::kEnemyRight) {
						yaw = std::numbers::pi_v<float> *0.5f;
					}
					else if (type == MapChipType::kEnemyLeft) {
						yaw = -std::numbers::pi_v<float> *0.5f;
					}

					Enemy3D* enemy = new Enemy3D();
					enemy->Initialize(camera_, mapPosition);
					enemy->SetMapChipField(mapChipField_);
					enemy->SetInitialRotationY(yaw);
					enemies_.push_back(enemy);
					break;
				}
				case MapChipType::kEnemyKey:
				case MapChipType::kEnemyKeyUp:
				case MapChipType::kEnemyKeyDown:
				case MapChipType::kEnemyKeyLeft:
				case MapChipType::kEnemyKeyRight:
				{
					float yaw = 0.0f; // Default: +Z (Up)
					if (type == MapChipType::kEnemyRight || type == MapChipType::kEnemyKeyRight) {
						yaw = std::numbers::pi_v<float> *0.5f;
					}
					else if (type == MapChipType::kEnemyDown || type == MapChipType::kEnemy1 || type == MapChipType::kEnemyKeyDown) {
						yaw = std::numbers::pi_v<float>;
					}
					else if (type == MapChipType::kEnemyLeft || type == MapChipType::kEnemyKeyLeft) {
						yaw = -std::numbers::pi_v<float> *0.5f;
					}

					Vector3 spawnPos = mapChipField_->GetMapChipPositionByIndex(j, i);
					spawnPos.y = 0.5f;

					Enemy3D* enemy = new Enemy3D();
					enemy->Initialize(camera_, mapPosition);
					enemy->SetMapChipField(mapChipField_);
					enemy->SetInitialRotationY(yaw);

					Key* key = new Key();
					key->Initialize(camera_, spawnPos);

					enemy->SetHeldKey(key);

					enemies_.push_back(enemy);
					keys_.push_back(key);
					
					break;
				}
				case MapChipType::kKey:
				{
					Key* key = new Key();
					Vector3 spawnPos = mapChipField_->GetMapChipPositionByIndex(j, i);
					spawnPos.y = 0.5f;
					key->Initialize(camera_, spawnPos);
					keys_.push_back(std::move(key));
					break;
				}
				case MapChipType::kJewel:
				{
					Jewel* jewel = new Jewel();
					Vector3 spawnPos = mapChipField_->GetMapChipPositionByIndex(j, i);
					spawnPos.y = 0.5f;
					jewel->Initialize(camera_, spawnPos);
					jewels_.push_back(std::move(jewel));
					break;
				}
				case MapChipType::kGoal:
				{
					goalTransform_.Initialize();
					goalTransform_.scale_ = { 0.5f, 0.5f, 0.5f };
					goalTransform_.rotation_ = { 0.0f, 0.0f, 0.0f };
					goalTransform_.translation_ = mapPosition;
					worldUpdater_.Update(goalTransform_);
					hasGoal_ = true;
					isGoalActive_ = false;
					break;
				}
				//case MapChipType::kBlank:
				//default:
				//	// nothing to spawn
				//	break;
			}

		}
	}
	modelBlock_ = Model::CreateFromOBJ("block", true);
	modelGate_ = Model::CreateFromOBJ("gate", true);
	modelGoal_ = Model::CreateFromOBJ("glassBox", true);

	for (Enemy3D* enemy : enemies_) {
		enemy->SetTarget(player_);
	}

}

void GameScene::CreateHitEffect(const Vector3& position)
{
	(void)position;

}

//void GameScene::CreateHitEffect(const Vector3& position)
//{
//	//HitEffect* newHitEffect = HitEffect::Create(position);
//	//hitEffects_.push_back(newHitEffect);
//}

GameScene::GameScene() { }

GameScene::~GameScene()
{
	Audio::GetInstance()->StopWave(bgmVoiceHandle_);

	for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformBlocks_) {
		for (WorldTransform* worldTransformBlock : worldTransformBlockLine) {
			delete worldTransformBlock;
		}
	}
	worldTransformBlocks_.clear();
	//
	////for (HitEffect* newHitEffect : hitEffects_) {
	////	delete newHitEffect;
	////}
	//
	for (Jewel* jewel : jewels_) {
		delete jewel;
	}
	jewels_.clear();
	for (Key* key : keys_) {
		delete key;
	}
	keys_.clear();

	for (Enemy3D* enemy : enemies_) {
		delete enemy;
	}
	enemies_.clear();
	
	delete player_;
	delete modelGate_;
	delete modelGoal_;
	delete modelBlock_;
	//
	delete mapChipField_;
	delete targetCamera_;
	//delete debugCamera_;
	delete camera_;
	delete fade_;
}