#include "Entity.h"

void Entity::Initialize(Camera* camera, const Vector3& position)
{
	camera_ = camera;

	transform_.Initialize();
	transform_.scale_ = { 1.0f, 1.0f, 1.0f };
	transform_.rotation_ = { 0.0f, 0.0f, 0.0f };
	transform_.translation_ = position;

	objectColor_.Initialize();
	UpdateWorldMatrix();
}

void Entity::Draw(Camera& camera)
{
	if (isDead_ || !model_) return;

	Model::PreDraw();
	model_->Draw(transform_, camera, &objectColor_);
	Model::PostDraw();
}

Vector3 Entity::GetWorldPosition() const
{
	return {
		transform_.matWorld_.m[3][0],
		transform_.matWorld_.m[3][1],
		transform_.matWorld_.m[3][2]
	};
}

AABB Entity::GetAABB() const
{
	Vector3 pos = GetWorldPosition();
	AABB aabb;
	aabb.min = { pos.x - kWidth * 0.5f, pos.y - kHeight * 0.5f, pos.z - kDepth * 0.5f };
	aabb.max = { pos.x + kWidth * 0.5f, pos.y + kHeight * 0.5f, pos.z + kDepth * 0.5f };
	return aabb;
}

void Entity::UpdateWorldMatrix()
{
	worldUpdater_.Update(transform_);
}

void Entity::MoveAndCollide(CollisionMapInfo& info)
{
	info.move = velocity_;

	// Z-axis sub-steps
	const int zSteps = 4;
	for (int i = 0; i < zSteps; ++i) {
		transform_.translation_.z += velocity_.z / zSteps;
		MapCollisionZ(info);
		if (info.zWallFront || info.zWallBack) {
			velocity_.z = 0.0f;
			break;
		}
	}

	// X-axis sub-steps
	const int xSteps = 4;
	for (int i = 0; i < xSteps; ++i) {
		transform_.translation_.x += velocity_.x / xSteps;
		MapCollisionX(info);
		if (info.xWallLeft || info.xWallRight) {
			velocity_.x = 0.0f;
			break;
		}
	}
}

void Entity::MapCollisionX(CollisionMapInfo& info)
{
	if (!mapChipField_) return;

	const int xSteps = 4;
	float stepX = velocity_.x / xSteps;

	Vector3 prevCenter = {
		transform_.translation_.x - stepX,
		transform_.translation_.y,
		transform_.translation_.z
	};

	std::array<Vector3, 4> oldPos, newPos;
	for (uint32_t i = 0; i < 4; ++i) {
		oldPos[i] = GetCornerPosition(prevCenter, static_cast<Corner>(i));
		newPos[i] = GetCornerPosition(transform_.translation_, static_cast<Corner>(i));
	}

	info.xWallLeft = info.xWallRight = false;

	// Test every corner – the diagonal ones will now be caught
	bool hit = false;
	hit |= ResolveCornerCollision(oldPos[kLeftFront], newPos[kLeftFront], true, false);
	hit |= ResolveCornerCollision(oldPos[kRightFront], newPos[kRightFront], true, false);
	hit |= ResolveCornerCollision(oldPos[kLeftBack], newPos[kLeftBack], true, false);
	hit |= ResolveCornerCollision(oldPos[kRightBack], newPos[kRightBack], true, false);

	if (hit) {
		if (info.move.x > 0) info.xWallLeft = true;
		else                 info.xWallRight = true;
		velocity_.x = 0.0f;
	}
}

void Entity::MapCollisionZ(CollisionMapInfo& info)
{
	if (!mapChipField_) return;

	const int zSteps = 4;
	float stepZ = velocity_.z / zSteps;

	Vector3 prevCenter = {
		transform_.translation_.x,
		transform_.translation_.y,
		transform_.translation_.z - stepZ
	};

	std::array<Vector3, 4> oldPos, newPos;
	for (uint32_t i = 0; i < 4; ++i) {
		oldPos[i] = GetCornerPosition(prevCenter, static_cast<Corner>(i));
		newPos[i] = GetCornerPosition(transform_.translation_, static_cast<Corner>(i));
	}

	info.zWallFront = info.zWallBack = false;

	bool hit = false;
	hit |= ResolveCornerCollision(oldPos[kLeftFront], newPos[kLeftFront], false, true);
	hit |= ResolveCornerCollision(oldPos[kRightFront], newPos[kRightFront], false, true);
	hit |= ResolveCornerCollision(oldPos[kLeftBack], newPos[kLeftBack], false, true);
	hit |= ResolveCornerCollision(oldPos[kRightBack], newPos[kRightBack], false, true);

	if (hit) {
		if (info.move.z < 0) info.zWallFront = true;
		else                 info.zWallBack = true;
		velocity_.z = 0.0f;
	}
}

void Entity::ClampHorizontalSpeed(float maxSpeed)
{
	float speed = GetHorizontalSpeed();
	if (speed > maxSpeed && speed > 0.0001f) {
		float scale = maxSpeed / speed;
		velocity_.x *= scale;
		velocity_.z *= scale;
	}
}

float Entity::GetHorizontalSpeed() const
{
	return std::sqrtf((velocity_.x * velocity_.x) + (velocity_.z * velocity_.z));
}

bool Entity::ResolveCornerCollision(const Vector3& oldPos, const Vector3& newPos, bool checkX, bool checkZ)
{
	if (!mapChipField_) return false;

	MapChip3D::IndexSet gateIdx{};
	if (mapChipField_->GetKeyGateIndexCoveringPosition(newPos, gateIdx)) {
		if (CanUnlockBlocks()) {
			mapChipField_->SetMapChipTypeByIndex(gateIdx.xIndex, gateIdx.zIndex, MapChipType::kBlank);
			OnUnlockBlock(gateIdx.xIndex, gateIdx.zIndex);
			return false;
		}

		MapChip3D::Rect gateRect = mapChipField_->GetKeyGateRectByIndex(gateIdx.xIndex, gateIdx.zIndex);

		if (checkX) {
			if (newPos.x >= oldPos.x) //moving right, hitting left side
				transform_.translation_.x = gateRect.left - (kWidth * 0.5f) - kBlank;
			else
				transform_.translation_.x = gateRect.right + (kWidth * 0.5f) + kBlank;
		}
		if (checkZ) {
			if (newPos.z >= oldPos.z) //moving to back, hitting front side
				transform_.translation_.z = gateRect.front - (kDepth * 0.5f) - kBlank;
			else
				transform_.translation_.z = gateRect.back + (kDepth * 0.5f) + kBlank;
		}
		return true;
	}


	//=================================
	// Normal block collision
	//================================

	MapChip3D::IndexSet oldIdx = mapChipField_->GetMapChipIndexByPosition(oldPos);
	MapChip3D::IndexSet newIdx = mapChipField_->GetMapChipIndexByPosition(newPos);

	// Only care when the index actually changed
	if (oldIdx.xIndex == newIdx.xIndex && oldIdx.zIndex == newIdx.zIndex)
		return false;

	MapChipType entered = mapChipField_->GetMapChipTypeByIndex(newIdx.xIndex, newIdx.zIndex);
	if (entered != MapChipType::kBlock) {
		return false;
	}


	// We hit a solid cell → snap back to the edge of the *previous* cell
	MapChip3D::Rect rect = mapChipField_->GetRectByIndex(oldIdx.xIndex, oldIdx.zIndex);

	if (checkX && newIdx.xIndex != oldIdx.xIndex)
	{
		if (newIdx.xIndex > oldIdx.xIndex) // moved right
			transform_.translation_.x = rect.right - (kWidth * 0.5f) - kBlank;
		else                               // moved left
			transform_.translation_.x = rect.left + (kWidth * 0.5f) + kBlank;
	}

	if (checkZ && newIdx.zIndex != oldIdx.zIndex)
	{
		// Remember Z is inverted: higher zIndex = smaller world Z (front)
		if (newIdx.zIndex > oldIdx.zIndex) // moved front (world -Z)
			transform_.translation_.z = rect.front + (kDepth * 0.5f) + kBlank;
		else                               // moved back  (world +Z)
			transform_.translation_.z = rect.back - (kDepth * 0.5f) - kBlank;
	}

	return true;
}

Vector3 Entity::GetCornerPosition(const Vector3& center, Corner corner) const
{
	Vector3 offsetTable[kNumCorner] = {
		//{kWidth / 2.0f,  -kHeight / 2.0f, 0.0f}, // kRightBottom
		//{-kWidth / 2.0f, -kHeight / 2.0f, 0.0f}, // kLeftBottom
		//{kWidth / 2.0f,  kHeight / 2.0f,  0.0f}, // kRightTop
		//{-kWidth / 2.0f, kHeight / 2.0f,  0.0f}  // kLeftTop

		{+kWidth / 2.0f, 0.0f, -kDepth / 2.0f},	//kRightFront
		{-kWidth / 2.0f, 0.0f, -kDepth / 2.0f},	//kleftFront
		{+kWidth / 2.0f, 0.0f, +kDepth / 2.0f},	//kRightBack
		{-kWidth / 2.0f, 0.0f, +kDepth / 2.0f},	//kLeftBack
	};

	Vector3 offset = offsetTable[static_cast<uint32_t>(corner)];

	Vector3 result;
	result.x = center.x + offset.x;
	result.y = center.y + offset.y;
	result.z = center.z + offset.z;
	return result;
}
