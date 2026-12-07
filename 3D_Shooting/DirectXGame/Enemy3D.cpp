#include "Enemy3D.h"
#include "Player3D.h"
#include "GameScene.h"
#include "Key.h"

void Enemy3D::Initialize(Camera* camera, const Vector3& position)
{
	Entity::Initialize(camera, position);

	model_ = Model::CreateFromOBJ("enemy1", true);
	transform_.scale_ = { 0.5f, 0.5f, 0.5f };
	objectColor_.SetColor({1.0f, 1.0f, 1.0f, 1.0f});

	UpdateWorldMatrix();
}

void Enemy3D::Update()
{
	if (isDead_) {
		DropKey();
		return;
	}

	CollisionMapInfo info;

	if (isStunned_) {
		stunTimer_ -= 1.0f / 60.0f;
		if (stunTimer_ <= 0.0f) {
			isStunned_ = false;
		}
		//UpdateWorldMatrix();
		//return;		// skips movement/ behavior while stunned
		// friction after knockback
		velocity_.x *= (1.0f - 0.15f);
		velocity_.z *= (1.0f - 0.15f);
	}
	else {
		if (behaviorRequest_ != Behavior::kUnknown) {
			behavior_ = behaviorRequest_;

			switch (behavior_) {
			case Behavior::kWalk:
			default:
				BehaviorWalkInitialize();
				break;
			case Behavior::kAlert:
				BehaviorAlertInitialize();
				break;
			case Behavior::kDeath:
				BehaviorDeathInitialize();
				break;
			}

			behaviorRequest_ = Behavior::kUnknown;
		}

		switch (behavior_) {
		case Behavior::kWalk:
		default:
			BehaviorWalkUpdate();
			break;
		case Behavior::kAlert:
			BehaviorAlertUpdate();
			break;
		case Behavior::kDeath:
			BehaviorDeathUpdate();
			deathPhase_ = DeathPhase::kAnimation;
			break;
		}

	}
	
	MoveAndCollide(info);
	UpdateWorldMatrix();
}

void Enemy3D::Draw(Camera& camera)
{
	Entity::Draw(camera);

	if (isDead_) return;

	auto* drawer = PrimitiveDrawer::GetInstance();
	Vector3 start = GetWorldPosition();
	start.y += 0.1f; // Slightly above the enemy's position

	Vector4 coneColor = (behavior_ == Behavior::kAlert) 
			? Vector4{ 1.0f, 1.0f, 0.0f, 0.5f } // Yellow for alert
			: Vector4{ 1.0f, 1.0f, 1.0f, 0.5f }; // white for walk

	float baseAngle = transform_.rotation_.y;
	float leftAngle = baseAngle - kSightAngle;
	float rightAngle = baseAngle + kSightAngle;

	//Helper lambda to calculate a point on the XZ circle at a given angle
	// (Negate sinf/cosf if enemy model faces -Z by default)
	auto getEdgePoint = [&](float angle) {
		return Vector3{
			start.x + kSightRange * std::sinf(angle),
			start.y,
			start.z + kSightRange * std::cosf(angle)
		};
	};

	Vector3 leftEdge = getEdgePoint(leftAngle);
	Vector3 rightEdge = getEdgePoint(rightAngle);

	// Draw two side lines of the cone
	drawer->DrawLine3d(start, leftEdge, coneColor);
	drawer->DrawLine3d(start, rightEdge, coneColor);

	// draw curved edge of the cone
	const int numSegments = 20;
	Vector3 prevPoint = leftEdge;
	for (int i = 0; i <= numSegments; ++i) {
		float t = static_cast<float>(i) / numSegments;
		float currentAngle = leftAngle + (rightAngle - leftAngle) * t;
		Vector3 nextPoint = getEdgePoint(currentAngle);

		drawer->DrawLine3d(prevPoint, nextPoint, coneColor);
		prevPoint = nextPoint;
	}
}

void Enemy3D::OnCollision(const Player3D* player, GameScene* gamescene)
{
	(void)player;
	(void)gamescene;

	if (behavior_ == Behavior::kDeath) { return; }
	//if (!(player->IsAttack() && player->attackPhase_ == Player::LRDirection::kRush)) { return; }

	//const bool playerAttackingRight = (player->GetLRDirection() == Player::LRDirection::kRight);

	//bool isFrontHit = false;

	//if (isFrontHit) { return; }
	//
	//isCollisionDisabled_ = true;
	// Trigger alert and chase behavior
	if (behavior_ != Behavior::kAlert) {
		behaviorRequest_ = Behavior::kAlert;
	}

	Vector3 effectPos = {
			(transform_.translation_.x + player->GetTransform().translation_.x) * 0.5f,
			(transform_.translation_.y + player->GetTransform().translation_.y) * 0.5f,
			(transform_.translation_.z + player->GetTransform().translation_.z) * 0.5f
	};

	gamescene->CreateHitEffect(effectPos);

}

Vector3 Enemy3D::GetForwardDirection() const
{
	//switch (lookDirection_) {
	//case LookDirection::kFront: return { 0.0f, 0.0f, -1.0f };
	//case LookDirection::kBack:	return { 0.0f, 0.0f, 1.0f };
	//case LookDirection::kRight: return { 1.0f, 0.0f, 0.0f };
	//case LookDirection::kLeft:	return { -1.0f, 0.0f, 0.0f };
	//default:					return { 0.0f, 0.0f, -1.0f };	// default is kFront
	//}

	return { std::sinf(
		transform_.rotation_.y), 
		0.0f, 
		std::cosf(transform_.rotation_.y)
	};
}

void Enemy3D::ApplyKnockback(const Vector3& direction, float force)
{
	velocity_.x = direction.x * force;
	velocity_.z = direction.z * force;
	SetStunned(true);		// Triggers stun + drops key (if held)
}

void Enemy3D::SetHeldKey(Key* key)
{
	heldKey_ = key;
	if (heldKey_) {
		heldKey_->SetHolder(this);
	}
}

void Enemy3D::DropKey()
{
	if (heldKey_) {
		heldKey_->Drop(transform_.translation_);
		heldKey_ = nullptr;
	}
}

void Enemy3D::SetStunned(bool stunned)
{
	isStunned_ = stunned;
	if (isStunned_) {
		stunTimer_ = 3.0f;		// 3 seconds??
		///velocity_ = { 0.0f, 0.0f ,0.0f };
		DropKey();
	}
}

void Enemy3D::BehaviorWalkInitialize()
{
	deathPhase_ = DeathPhase::kBefore;
	objectColor_.SetColor({ 1.0f, 1.0f, 1.0f, 1.0f }); // White})
}

void Enemy3D::BehaviorWalkUpdate()
{
	if (CanSeePlayer()) {
		behaviorRequest_ = Behavior::kAlert;
		return;
	}

	//if (velocity_.x < 0.0f) {
	//	lookingDirection_ = LookDirection::kLeft;
	//}
	//else if (velocity_.x > 0.0f) {
	//	lookingDirection_ = LookDirection::kRight;
	//}
	//if (velocity_.z < 0.0f) {
	//	lookingDirection_ = LookDirection::kDown;
	//}
	//else if (velocity_.z > 0.0f) {
	//	lookingDirection_ = LookDirection::kUp;
	//}

	walkTimer_ += 1.0f / 60.0f;

	// rotation animation
	float param = std::cosf((2.0f * pi) * (walkTimer_ / 30.0f));
	float degree = kWalkMotionAngleStart + (kWalkMotionAngleEnd * (param + 1.0f) / 2.0f);
	float ZAxisRotateAngle = std::cosf(degree); //changes radian to degree

	// Apply movement with map collision
	CollisionMapInfo info;
	MoveAndCollide(info);

	// Turn around if the enemy hits a wall while patrolling
	if (info.xWallLeft || info.xWallRight) {
		velocity_.x = -velocity_.x;
	}
	if (info.zWallFront || info.zWallBack) {
		velocity_.z = -velocity_.z;
	}

	transform_.rotation_ = { 0.0f, 3.0f, -velocity_.x * ZAxisRotateAngle };
	UpdateWorldMatrix();
}

void Enemy3D::BehaviorAlertInitialize()
{
	alertTimer_ = kAlertLoseSightTime;
	objectColor_.SetColor({ 1.0f, 1.0f, 0.0f, 1.0f }); // Yellow})
}

void Enemy3D::BehaviorAlertUpdate()
{
	//if (!CanSeePlayer()) {
	//	objectColor_.SetColor({ 1.0f, 0.0f, 0.0f, 1.0f }); // Red)
	//	behaviorRequest_ = Behavior::kWalk;
	//	return;
	//}

	if (CanSeePlayer()) {
		alertTimer_ = kAlertLoseSightTime; // Reset timer if player is visible
	}
	else {
		alertTimer_ -= 1.0f / 60.0f; // Decrease timer if player is not visible
		if (alertTimer_ <= 0.0f) {
			objectColor_.SetColor({ 1.0f, 0.0f, 0.0f, 1.0f }); // Red)
			behaviorRequest_ = Behavior::kWalk;
			return;
		}
	}

	Vector3 myPos = GetWorldPosition();
	Vector3 playerPos = target_->GetWorldPosition();
	Vector3 toPlayer = Subtract(playerPos, myPos);
	toPlayer.y = 0.0f; // Ignore vertical difference for direction


	float distance = std::sqrt(toPlayer.x * toPlayer.x + toPlayer.z * toPlayer.z);
	if (distance > 0.001f) {
		Vector3 dir = { toPlayer.x / distance, 0.0f, toPlayer.z / distance }; // Normalize
		
		// aim at player
		float targetAngle = std::atan2f(dir.x, dir.z); // Yaw angle to face player
		float angleDiff = targetAngle - transform_.rotation_.y;

		// Normalize angleDiff to [-pi, pi]
		while (angleDiff > pi) {
			angleDiff -= 2.0f * pi;
		}
		while (angleDiff < -pi) {
			angleDiff += 2.0f * pi;
		}
		transform_.rotation_.y += angleDiff * kTurnSpeed; // Smoothly turn towards player


		// Move towards player
		const float stopDistance = 1.2f; // Stop a bit before reaching the player
		if (distance > stopDistance) {
			velocity_.x = dir.x * kChaseSpeed;
			velocity_.z = dir.z * kChaseSpeed;
		}
		else {
			velocity_ = { 0.0f, 0.0f, 0.0f };
		}
	}
	UpdateWorldMatrix();
}

void Enemy3D::BehaviorDeathInitialize()
{
	deathParameter_ = 0;
}

void Enemy3D::BehaviorDeathUpdate()
{
	switch (deathPhase_) {
		case DeathPhase::kBefore:
		default: {
			//isCollisionDisabled_ = false;
			break;
		}
		case DeathPhase::kAnimation: {
			deathParameter_++;
			//isCollisionDisabled_ = true;

			// spinning??
			transform_.rotation_.y += pi / 8.0f;
			transform_.rotation_.x += pi / 8.0f;

			if (deathParameter_ >= (animDuration_)) {
				isDead_ = true;

				deathParameter_ = 0;
				deathPhase_ = DeathPhase::kDisappear;
			}
			break;
		}
		case DeathPhase::kLayThere:
			break;
		case DeathPhase::kDisappear: {
			isCollisionDisabled_ = false;
			deathParameter_++;
			if (deathParameter_ >= (lingerDuration_)) {
				behaviorRequest_ = Behavior::kWalk;
				deathPhase_ = DeathPhase::kBefore;
				deathParameter_ = 0;
			}
			break;
		}
	}


}

void Enemy3D::ResolveEnemyCollision(Enemy3D* other)
{
	if (!other || other == this || isDead_ || other->IsDead()) { return; }

	AABB boxA = GetAABB();
	AABB boxB = other->GetAABB();

	if (!IsCollisionAABB(boxA, boxB)) { return; }

	float overlapLeft = boxA.max.x - boxB.min.x;
	float overlapRight = boxB.max.x - boxA.min.x;
	float overlapFront = boxA.max.z - boxB.min.z;
	float overlapBack = boxB.max.z - boxA.min.z;

	float minOverlapX = (overlapLeft < overlapRight) ? -overlapLeft : overlapRight;
	float minOverlapZ = (overlapFront < overlapBack) ? -overlapFront : overlapBack;

	CollisionMapInfo info;
	if (std::abs(minOverlapX) < std::abs(minOverlapZ)) {
		float halfPush = minOverlapX * 0.5f;
		transform_.translation_.x += halfPush;
		other->transform_.translation_.x -= halfPush;

		MapCollisionX(info);
		other->MapCollisionX(info);
	}
	else {
		float halfPush = minOverlapZ * 0.5f;
		transform_.translation_.z += halfPush;
		other->transform_.translation_.z -= halfPush;

		MapCollisionZ(info);
		other->UpdateWorldMatrix();
	}
	UpdateWorldMatrix();
	other->UpdateWorldMatrix();
}

bool Enemy3D::CanSeePlayer() const
{
	if (!target_ || target_->IsDead()) { return false; }

	Vector3 toPlayer = Subtract(target_->GetWorldPosition(), GetWorldPosition());
	toPlayer.y = 0.0f; // Ignore vertical difference for line of sight

	float distance = std::sqrt(toPlayer.x * toPlayer.x  + toPlayer.z * toPlayer.z);
	if (distance > kSightRange || distance < 0.001f) { return false; }

	// check vision cone (dot product)
	Vector3 dirToPlayer = { toPlayer.x / distance, 0.0f, toPlayer.z / distance }; // Normalize

	Vector3 forward = { std::sinf(transform_.rotation_.y), 0.0f, std::cosf(transform_.rotation_.y) }; // Forward direction of enemy

	float dot = forward.x * dirToPlayer.x + forward.z * dirToPlayer.z; // Dot product in XZ plane
	if (dot < std::cosf(kSightAngle)) { return false; } // Outside vision cone

	// Check Wall Obstruction via MapChip3D
	return HasLineOfSightTo(target_->GetWorldPosition());
}

bool Enemy3D::HasLineOfSightTo(const Vector3& targetPosition) const
{
	if (!mapChipField_) { return true; }

	Vector3 start = GetWorldPosition();
	Vector3 diff = Subtract(targetPosition, start);
	float distance = std::sqrt(diff.x * diff.x + diff.z * diff.z);

	const float stepSize = 0.25f; // Step size for raycasting
	int steps = static_cast<int>(distance / stepSize);
	Vector3 step = { (diff.x / distance) * stepSize, 0.0f, (diff.z / distance) * stepSize };

	Vector3 currentPos = start;
	for (int i = 0; i < steps; ++i) {
		currentPos.x += step.x;
		currentPos.z += step.z;
		MapChip3D::IndexSet idx = mapChipField_->GetMapChipIndexByPosition(currentPos);
		if (mapChipField_->GetMapChipTypeByIndex(idx.xIndex, idx.zIndex) == MapChipType::kBlock) {
			return false; // Obstructed by a wall
		}
	}
	return true; // No obstruction found
}
