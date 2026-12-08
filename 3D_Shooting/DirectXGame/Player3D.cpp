#include "Player3D.h"
#include "MapChip3D.h"
#include "Enemy3D.h"
#include "Key.h"

void Player3D::Initialize(Camera* camera, const Vector3& position)
{
	Entity::Initialize(camera, position);
	
	transform_.scale_ = { 0.4f, 0.4f, 0.4f };

	model_ = Model::CreateFromOBJ("player", true);
	//modelAttack_ = Model::CreateFromOBJ("attack", true);
	//wtAttack_.Initialize();

	objectColor_.SetColor(normalColor_);

	//isAiming_ = false;

	karateChopSE_ = Audio::GetInstance()->LoadWave("sounds/karateChop.wav");
	openGateSE_ = Audio::GetInstance()->LoadWave("sounds/openGate.wav");

	UpdateWorldMatrix();
}

void Player3D::Update()
{

	CollisionMapInfo info;
	info.move = velocity_;

	//==============================================================================
	//  Floor Check
	//==============================================================================
	if (transform_.translation_.y <= 0.5f) {
		transform_.translation_.y = 0.5f;
		velocity_.y = 0.0f;
		//onGround_ = true;
		//canDash_ = true;
		//canAirDash_ = true;
		//velocity_.x *= (1.0f - kAttenuationLanding);
	}

	//==============================================================================
	//	  [1] movement input	 
	//==============================================================================
	
	Vector3 inputDir = { 0.0f, 0.0f ,0.0f };

	if (Input::GetInstance()->PushKey(DIK_D)) inputDir.x += 1.0f;
	if (Input::GetInstance()->PushKey(DIK_A)) inputDir.x -= 1.0f;
	if (Input::GetInstance()->PushKey(DIK_W)) inputDir.z += 1.0f;
	if (Input::GetInstance()->PushKey(DIK_S)) inputDir.z -= 1.0f;

	if (inputDir.x != 0.0f || inputDir.z != 0.0f) {
		// Normalize so diagonal is not faster
		float len = std::sqrt(inputDir.x * inputDir.x + inputDir.z * inputDir.z);
		aimDirection_.x = inputDir.x / len;
		aimDirection_.y = 0.0f;
		aimDirection_.z = inputDir.z / len;

		velocity_.x += aimDirection_.x * kAcceleration;
		velocity_.z += aimDirection_.z * kAcceleration;
	}


	if (velocity_.x != 0) {
		velocity_.x *= (1.0f - kAttenuation);
	}
	if (velocity_.z != 0) {
		velocity_.z *= (1.0f - kAttenuation);
	}

	ClampHorizontalSpeed(kLimitRunSpeed);

////------------------------------------////
//	[2]collision detection with movement  //
////------------------------------------////

	MoveAndCollide(info);

	//if (info.ceilingFlag) {
	//	velocity_.y = 0;
	//	DebugText::GetInstance()->ConsolePrintf("hit ceiling\n");
	//}
	//if (info.landingFlag) {
	//	velocity_.y = 0;
	//	onGround_ = true;
	//	canDash_ = true;
	//	DebugText::GetInstance()->ConsolePrintf("landing\n");
	//}

	const float horizSpeed = GetHorizontalSpeed();
	const float moveThreshold = 0.01f;

	Vector3 facingDir = aimDirection_;
	if (horizSpeed > moveThreshold) {
		facingDir.x = velocity_.x;
		facingDir.z = velocity_.z;
		float len = std::sqrt(facingDir.x * facingDir.x + facingDir.z * facingDir.z);
		if (len > 0.0001f) {
			facingDir.x /= len;
			facingDir.z /= len;
		}
	}

	if (horizSpeed > moveThreshold || inputDir.x || inputDir.z != 0.0f) {
		float targetYaw = std::atan2(facingDir.x, facingDir.z);

		float currentYaw = transform_.rotation_.y;
		float delta = targetYaw - currentYaw;
		while (delta > pi) delta -= 2.0f * pi;
		while (delta < -pi) delta += 2.0f * pi;
		transform_.rotation_.y = currentYaw + delta * kTurnSpeed;
	}

	// Pitch: lean forward proportional to speed
	float speedT = std::clamp(horizSpeed / kLimitRunSpeed, 0.0f, 1.0f);
	float targetPitch = kForwardTiltMax * speedT;
	transform_.rotation_.x += (targetPitch - transform_.rotation_.x) * kTiltLerpSpeed;


	//==============================================================================
	//  Phase Update
	//==============================================================================


	//==============================================================================
	//  World Transform
	//==============================================================================
	UpdateWorldMatrix();
}

void Player3D::Draw(Camera& camera)
{
	Entity::Draw(camera);

	////////////// --- Debug Wireframe Box ---
	////////////Vector3 pos = transform_.translation_;
	////////////float hx = kWidth / 2.0f;
	////////////float hy = kHeight / 2.0f;
	////////////float hz = kDepth / 2.0f;
	////////////Vector4 color = { 0.0f, 1.0f, 0.0f, 1.0f }; // Bright green
	////////////
	////////////// 8 corners of the box
	////////////Vector3 p[8] = {
	////////////	{ pos.x - hx, pos.y - hy, pos.z - hz }, // 0: bottom-left-front
	////////////	{ pos.x + hx, pos.y - hy, pos.z - hz }, // 1: bottom-right-front
	////////////	{ pos.x + hx, pos.y - hy, pos.z + hz }, // 2: bottom-right-back
	////////////	{ pos.x - hx, pos.y - hy, pos.z + hz }, // 3: bottom-left-back
	////////////	{ pos.x - hx, pos.y + hy, pos.z - hz }, // 4: top-left-front
	////////////	{ pos.x + hx, pos.y + hy, pos.z - hz }, // 5: top-right-front
	////////////	{ pos.x + hx, pos.y + hy, pos.z + hz }, // 6: top-right-back
	////////////	{ pos.x - hx, pos.y + hy, pos.z + hz }, // 7: top-left-back
	////////////};
	////////////
	////////////auto* drawer = PrimitiveDrawer::GetInstance();
	////////////for (int i = 0; i < 4; ++i) {
	////////////	int next = (i + 1) % 4;
	////////////	drawer->DrawLine3d(p[i], p[next], color);         // Bottom face
	////////////	drawer->DrawLine3d(p[i + 4], p[next + 4], color); // Top face
	////////////	drawer->DrawLine3d(p[i], p[i + 4], color);        // Vertical pillars
	////////////}

	//==============================================================================
	//  Aiming Reticle
	//==============================================================================

	//if (isAiming_) {

	float inputX = 0.0f;
	float inputZ = 0.0f;

	if (Input::GetInstance()->PushKey(DIK_D)) inputX += 1.0f;
	if (Input::GetInstance()->PushKey(DIK_A)) inputX -= 1.0f;
	if (Input::GetInstance()->PushKey(DIK_W)) inputZ += 1.0f;
	if (Input::GetInstance()->PushKey(DIK_S)) inputZ -= 1.0f;

	if (inputX != 0.0f || inputZ != 0.0f) {
		// Normalize so diagonal is not faster
		float len = std::sqrt(inputX * inputX + inputZ * inputZ);
		aimDirection_.x = inputX / len;
		aimDirection_.y = 0.0f;
		aimDirection_.z = inputZ / len;

		//if (aimDirection_.x > 0.01f)
		//	lrDirection_ = LRDirection::kRight;
		//else if (aimDirection_.x < -0.01f)
		//	lrDirection_ = LRDirection::kLeft;
	}
		Vector3 start = transform_.translation_;
		//start.y += 0.3f;
	//
	//	// Full-length faint guide
		Vector3 fullEnd = Add(start, Multiply(aimDirection_, kArrowLength));
		Vector4 arrowColor = canBackAttack_ 
			? Vector4{1.0f, 0.8f, 0.0f, 1.0f}		// Yellow: can Attack!
			: Vector4{ 0.4f, 0.4f, 0.4f, 0.6f };	// Grey: can see range

		PrimitiveDrawer::GetInstance()->DrawLine3d(
			start, fullEnd, arrowColor);   // grey guide
	
	//==============================================================================
	//  Player Attack
	//==============================================================================


}

void Player3D::EnemyCollision(Enemy3D* enemy)
{
	//if (IsAttack()) { return; }
	//
	//DebugText::GetInstance()->ConsolePrintf("HIT!\n");
	//(void)enemy;
	//transform_.translation_.y += 2.0f;
	//isDead_ = true;

	if (!enemy || enemy->IsDead()) { return; }

	AABB playerBox = GetAABB();
	AABB enemyBox = enemy->GetAABB();

	float overlapLeft = playerBox.max.x - enemyBox.min.x;	//player pushing from -x to +x
	float overlapRight = enemyBox.max.x - playerBox.min.x;	//player pushing from +x to -x
	float overlapFront = playerBox.max.z - enemyBox.min.z;	//player pushing from -z to +z
	float overlapBack = enemyBox.max.z - playerBox.min.z;	//player pushing from +z to -z

	// minimum overlap on each axis
	float minOverlapX = (overlapLeft < overlapRight) ? -overlapLeft : overlapRight;
	float minOverlapZ = (overlapFront < overlapBack) ? -overlapFront : overlapBack;

	// Resolve collision along the axis with the least penetration
	if (std::abs(minOverlapX) < std::abs(minOverlapZ)) {
		transform_.translation_.x += minOverlapX;
		velocity_.x = 0.0f; // Stop horizontal movement
	}
	else {
		transform_.translation_.z += minOverlapZ;
		velocity_.z = 0.0f; // Stop depth movement
	}

	// Prevent the enemy from pushing the player insde the map blocks
	CollisionMapInfo info;
	MapCollisionX(info);
	MapCollisionZ(info);

	UpdateWorldMatrix();
}

void Player3D::KeyCollision(Key* key)
{
	if (hasKey_ || !key || key->IsDead() || key->IsHeld()) { return; }

	AABB playerBox = GetAABB();
	AABB keyBox = key->GetAABB();

	bool isOverlapping = 
		(playerBox.min.x <= keyBox.max.x && playerBox.max.x >= keyBox.min.x) &&
		(playerBox.min.y <= keyBox.max.y && playerBox.max.y >= keyBox.min.y) &&
		(playerBox.min.z <= keyBox.max.z && playerBox.max.z >= keyBox.min.z);

	if (isOverlapping) {
		hasKey_ = true;
		key->OnPickup();
	}
}

void Player3D::JewelCollision(Jewel* jewel)
{
	if (!jewel || jewel->IsDead() || jewel->IsHeld()) { return; }

	AABB playerBox = GetAABB();
	AABB jewelBox = jewel->GetAABB();

	bool isOverlapping =
		(playerBox.min.x <= jewelBox.max.x && playerBox.max.x >= jewelBox.min.x) &&
		(playerBox.min.y <= jewelBox.max.y && playerBox.max.y >= jewelBox.min.y) &&
		(playerBox.min.z <= jewelBox.max.z && playerBox.max.z >= jewelBox.min.z);

	if (isOverlapping) {
		hasJewel_ = true;
		jewel->OnPickup();
	}
}

//void Player3D::GateCollision(KeyGate* gate)
//{
//	if (!gate || gate->IsDead()) { return; }
//
//	AABB playerBox = GetAABB();
//	AABB gateBox = gate->GetAABB();
//
//	bool isOverlapping =
//		(playerBox.min.x <= gateBox.max.x && playerBox.max.x >= gateBox.min.x) &&
//		(playerBox.min.y <= gateBox.max.y && playerBox.max.y >= gateBox.min.y) &&
//		(playerBox.min.z <= gateBox.max.z && playerBox.max.z >= gateBox.min.z);
//
//	if (isOverlapping) {
//		hasJewel_ = true;
//		gate->OnContact();
//	}
//}

bool Player3D::CanBackAttack(const Enemy3D* enemy) const
{
	
	if (!enemy || enemy->IsDead()) { return false; }

	Vector3 playerPos = transform_.translation_;
	Vector3 enemyPos = enemy->GetTransform().translation_;

	Vector3 enemyToPlayer = {		// line from enemy to player
		playerPos.x - enemyPos.x, 
		0.0f, 
		playerPos.z - enemyPos.z 
	};

	float distanceSquared = (enemyToPlayer.x * enemyToPlayer.x) + (enemyToPlayer.z * enemyToPlayer.z);
	if (distanceSquared > (kArrowLength * kArrowLength) || distanceSquared < 0.0001f) {
		return false;
	}

	float length = std::sqrt(distanceSquared);
	Vector3 directionToPlayer = { enemyToPlayer.x / length, 0.0f, enemyToPlayer.z / length };
	Vector3 enemyForward = enemy->GetForwardDirection();

	// is behind enemy check
	float behindDot = (enemyForward.x * directionToPlayer.x) + (enemyForward.z * directionToPlayer.z);
	if (behindDot > kBackAttackDotThreshold) {
		return false;
	}

	// is player aiming at enemy
	Vector3 directionToEnemy = { -directionToPlayer.x, 0.0f, -directionToPlayer.z };
	float aimDot = (aimDirection_.x * directionToEnemy.x) + (aimDirection_.z * directionToEnemy.z);
	return aimDot > 0.5f;
}

void Player3D::TryMeleeAttack(const std::list<Enemy3D*>& enemies)
{
	canBackAttack_ = false;
	for (Enemy3D* enemy : enemies) {
		if (CanBackAttack(enemy)) {
			canBackAttack_ = true;
			break;
		}
	}

	bool isAttackPressed = Input::GetInstance()->IsTriggerMouse(0);

	if (!isAttackPressed) { return; }

	for (const auto& enemy : enemies) {
		if (CanBackAttack(enemy)) {
			Vector3 strikeDirection = {
				enemy->GetTransform().translation_.x - transform_.translation_.x, 0.0f, enemy->GetTransform().translation_.z - transform_.translation_.z
			};
			float len = std::sqrtf(strikeDirection.x * strikeDirection.x + strikeDirection.z * strikeDirection.z);
			if (len > 0.0001f) {
				strikeDirection.x /= len;
				strikeDirection.z /= len;
			}
			Audio::GetInstance()->PlayWave(karateChopSE_, false, 0.8f);

			enemy->ApplyKnockback(strikeDirection, kKnockbackForce);
			break;			// remove break in order to be able to strike multiple foes
		}
	}
}


