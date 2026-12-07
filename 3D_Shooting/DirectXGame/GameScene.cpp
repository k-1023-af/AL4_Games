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
	
	//getKeySE_ = Audio::GetInstance()->LoadWave("sounds/getChime.wav");
	//openGateSE_ = Audio::GetInstance()->LoadWave("sounds/openGate.wav");
	//stageBGM_ = Audio::GetInstance()->LoadWave("sounds/sneaky.wav");
	//alertBGM_ = Audio::GetInstance()->LoadWave("sounds/ninja.wav");

	//==============================================================================
	//  Player
	//==============================================================================
	//player_ = new Player3D();
	//Vector3 playerPosition = mapChipField_->GetMapChipPositionByIndex(1, 10);
	//player_->Initialize(camera_, playerPosition);
	//player_->SetMapChipField(mapChipField_);

	//==============================================================================
	//  Enemy Data
	//==============================================================================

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

	key0Sprite_ = Sprite::Create(key0_, { 0.0f, 192.0f }, { 1.0f, 1.0f, 1.0f, 0.5f });
	key1Sprite_ = Sprite::Create(key1_, { 0.0f, 192.0f });
	jewel0Sprite_ = Sprite::Create(jewel0_, { 0.0f, 288.0f }, { 1.0f, 1.0f, 1.0f, 0.5f });
	jewel1Sprite_ = Sprite::Create(jewel1_, { 0.0f, 288.0f });
	attack0Sprite_ = Sprite::Create(attack0_, { 0.0f, 0.0f }, {1.0f, 1.0f, 1.0f, 0.5f});
	attack1Sprite_ = Sprite::Create(attack1_, { 0.0f, 0.0f });
	look0Sprite_ = Sprite::Create(look0_, { 0.0f, 96.0f }, { 1.0f, 1.0f, 1.0f, 0.5f });
	look1Sprite_ = Sprite::Create(look1_, { 0.0f, 96.0f });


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
	/*debugCamera_ = new DebugCamera(1280, 720);
	debugCamera_->SetNearZ(0.1f);
	debugCamera_->SetFarZ(20000.0f);
	AxisIndicator::GetInstance()->SetVisible(false);
	AxisIndicator::GetInstance()->SetTargetCamera(&debugCamera_->GetCamera());*/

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
	//  Update MapChip Data
	//==============================================================================

	//==============================================================================
	//  Update Sky + Background
	//==============================================================================

	//==============================================================================
	//  Update HUD
	//==============================================================================

	//==============================================================================
	//  Update Player
	//==============================================================================

	//==============================================================================
	//  Update Enemies
	//==============================================================================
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
		fade_->Update();
		player_->Update();
		player_->TryMeleeAttack(enemies_);
		//modelSkydome_.Update();
		for (Enemy3D* enemy : enemies_) {
			if (enemy){
				enemy->Update();
			}
		}
		for (Key* key : keys_) {
			if (key) {
				key->Update();
			}
		}
		targetCamera_->Update();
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
	case GameScene::Phase::kDeath:
		//modelSkydome_.Update();
		for (Enemy3D* newEnemy : enemies_) {
			newEnemy->Update();
		}
		//targetCamera_->Update();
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
	//==============================================================================
	//  Update Camera
	//==============================================================================

}

void GameScene::Draw()
{

	Model::PreDraw();

	//==============================================================================
	//  Draw Sky + Backgrounds
	//==============================================================================
	//modelSkydome_.Draw(*camera_);
	//==============================================================================
	//  Draw MapChip Data
	//==============================================================================
	//draw blocks
	for (uint32_t i = 0; i < worldTransformBlocks_.size(); ++i) {
		for (uint32_t j = 0; j < worldTransformBlocks_[i].size(); ++j) {
			WorldTransform* worldTransformBlock = worldTransformBlocks_[i][j];

			if (!worldTransformBlock || !isVisible_[i][j]) {
				continue;
			}
			modelBlock_->Draw(*worldTransformBlock, *camera_); // Use camera_, not debugCamera_
		}
	}

	for (int i = 0; i < 50; i++) {
		PrimitiveDrawer::GetInstance()->DrawLine3d({ (-25.0f + (float)i * 1.0f), 0, -25.0f }, { (-25.0f + (float)i * 1.0f), 0, 25.0f }, { 0.0f, 0.0f, 1.0f, 1.0f }); // start, end, color

		PrimitiveDrawer::GetInstance()->DrawLine3d({ -25, 0, (-25.0f + (float)i * 1.0f) }, { 25, 0, (-25.0f + (float)i * 1.0f) }, { 1.0f, 0.0f, 0.0f, 1.0f }); // start, end, color
	}

	Model::PostDraw();

	modelSkydome_.Draw(*camera_);
	//==============================================================================
	//  Draw Player + Enemies
	//==============================================================================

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
		if (player_->IsDead()) {
			phase_ = Phase::kDeath;

			//const Vector3& deathParticlesPosition = player_->GetWorldPosition();
			//
			//deathParticles_->Initialize(deathModel_, camera_, deathParticlesPosition);
		}
		break;
	case Phase::kDeath:
		//if (deathParticles_ && deathParticles_->IsFinished()) {
			fade_->Start(Fade::Status::FadeOut, 1.0f);
			phase_ = Phase::kFadeOut;
		//}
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
	////remove fully dead enemies here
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
				case MapChipType::kPlayer:
				{
					// stop multiple instances of player from spawning
					assert(player_ == nullptr && "自キャラを二重に配置しようとしています");

					player_ = new Player3D();
					Vector3 playerPosition = mapPosition;
					player_->Initialize(camera_, playerPosition);
					player_->SetMapChipField(mapChipField_);
					break;
				}
				case MapChipType::kEnemy1:
				{
					Enemy3D* enemy = new Enemy3D();
					enemy->Initialize(camera_, mapPosition);
					enemy->SetMapChipField(mapChipField_);
					enemies_.push_back(enemy);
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
				case MapChipType::kEnemyKey:
				{
					Vector3 spawnPos = mapChipField_->GetMapChipPositionByIndex(j, i);
					spawnPos.y = 0.5f;

					Enemy3D* enemy = new Enemy3D();
					enemy->Initialize(camera_, spawnPos);
					enemy->SetMapChipField(mapChipField_);

					Key* key = new Key();
					key->Initialize(camera_, spawnPos);

					enemy->SetHeldKey(key);

					enemies_.push_back(std::move(enemy));
					keys_.push_back(std::move(key));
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

	for (Key* key : keys_) {
		delete key;
	}
	keys_.clear();

	for (Enemy3D* enemy : enemies_) {
		delete enemy;
	}
	enemies_.clear();
	
	delete player_;
	delete modelBlock_;
	//
	delete mapChipField_;
	delete targetCamera_;
	//delete debugCamera_;
	delete camera_;
	delete fade_;
}