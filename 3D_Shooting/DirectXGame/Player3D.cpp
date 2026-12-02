#include "Player3D.h"
#include "MapChip3D.h"
#include "Enemy3D.h"

void Player3D::Initialize(Camera* camera, const Vector3& position)
{
	Entity::Initialize(camera, position);
	
	transform_.scale_ = { 0.4f, 0.4f, 0.4f };

	model_ = Model::CreateFromOBJ("player", true);
	//modelAttack_ = Model::CreateFromOBJ("attack", true);
	//wtAttack_.Initialize();

	objectColor_.SetColor(normalColor_);

	//isAiming_ = false;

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
	if (Input::GetInstance()->PushKey(DIK_W)) {
		velocity_.z += kAcceleration;
	}

	if (Input::GetInstance()->PushKey(DIK_S)) {
		velocity_.z -= kAcceleration;
	}

	if (Input::GetInstance()->PushKey(DIK_D)) {
		velocity_.x += kAcceleration;
		//if (lrDirection_ != LRDirection::kRight) {
		//	lrDirection_ = LRDirection::kRight;
		//	turnFirstRotationY_ = playerTransform_.rotation_.y;
		//	turnTimer_ = kTimeTurn;
		//}
	}
	if (Input::GetInstance()->PushKey(DIK_A)) {
		velocity_.x -= kAcceleration;
		//if (lrDirection_ != LRDirection::kLeft) {
		//	lrDirection_ = LRDirection::kLeft;
		//	turnFirstRotationY_ = playerTransform_.rotation_.y;
		//	turnTimer_ = kTimeTurn;
		//}
	}

	if (velocity_.x != 0) {
		velocity_.x *= (1.0f - kAttenuation);
	}
	if (velocity_.z != 0) {
		velocity_.z *= (1.0f - kAttenuation);
	}

	velocity_.x = std::clamp(velocity_.x, -kLimitRunSpeed, kLimitRunSpeed);
	velocity_.z = std::clamp(velocity_.z, -kLimitRunSpeed, kLimitRunSpeed);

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

	// --- Debug Wireframe Box ---
	Vector3 pos = transform_.translation_;
	float hx = kWidth / 2.0f;
	float hy = kHeight / 2.0f;
	float hz = kDepth / 2.0f;
	Vector4 color = { 0.0f, 1.0f, 0.0f, 1.0f }; // Bright green

	// 8 corners of the box
	Vector3 p[8] = {
		{ pos.x - hx, pos.y - hy, pos.z - hz }, // 0: bottom-left-front
		{ pos.x + hx, pos.y - hy, pos.z - hz }, // 1: bottom-right-front
		{ pos.x + hx, pos.y - hy, pos.z + hz }, // 2: bottom-right-back
		{ pos.x - hx, pos.y - hy, pos.z + hz }, // 3: bottom-left-back
		{ pos.x - hx, pos.y + hy, pos.z - hz }, // 4: top-left-front
		{ pos.x + hx, pos.y + hy, pos.z - hz }, // 5: top-right-front
		{ pos.x + hx, pos.y + hy, pos.z + hz }, // 6: top-right-back
		{ pos.x - hx, pos.y + hy, pos.z + hz }, // 7: top-left-back
	};

	auto* drawer = PrimitiveDrawer::GetInstance();
	for (int i = 0; i < 4; ++i) {
		int next = (i + 1) % 4;
		drawer->DrawLine3d(p[i], p[next], color);         // Bottom face
		drawer->DrawLine3d(p[i + 4], p[next + 4], color); // Top face
		drawer->DrawLine3d(p[i], p[i + 4], color);        // Vertical pillars
	}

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
		PrimitiveDrawer::GetInstance()->DrawLine3d(
			start, fullEnd, { 0.4f, 0.4f, 0.4f, 0.6f });   // grey guide
	//
	//	// Charge fill (grows with chargePower_)
	//	float chargeT = std::clamp(chargePower_, 0.0f, 1.0f);
	//	Vector3 chargeEnd = Add(start, Multiply(aimDirection_, kArrowLength * chargeT));
	//
	//	// Color goes from yellow → orange → red as it charges
	//	Vector4 chargeColor = {
	//		1.0f,
	//		1.0f - chargeT * 0.7f,   // green channel decreases
	//		0.15f,
	//		1.0f
	//	};
	//
	//	PrimitiveDrawer::GetInstance()->DrawLine3d(start, chargeEnd, chargeColor);
	//
	//	// Arrow head at the tip of the charge line (or full line – your choice)
	//	Vector3 side = { -aimDirection_.y, aimDirection_.x, 0.0f };
	//	side = Multiply(side, 0.35f);
	//
	//	Vector3 back = Multiply(aimDirection_, 0.55f);
	//	Vector3 headBase = Subtract(chargeEnd, back);   // tip of the charged part
	//
	//	Vector3 head1 = Add(headBase, side);
	//	Vector3 head2 = Subtract(headBase, side);
	//
	//	PrimitiveDrawer::GetInstance()->DrawLine3d(chargeEnd, head1, chargeColor);
	//	PrimitiveDrawer::GetInstance()->DrawLine3d(chargeEnd, head2, chargeColor);
	//}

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


