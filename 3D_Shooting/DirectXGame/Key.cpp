#include "Key.h"

void Key::Initialize(Camera* camera, const Vector3& position)
{
	Entity::Initialize(camera, position);

	baseY_ = position.y;
	transform_.scale_ = { 0.4f, 0.4f, 0.4f };
	model_ = Model::CreateFromOBJ("key", true);
	objectColor_.SetColor({ 1.0f, 0.85f, 0.0f, 1.0f }); //gold tint (just in case)

	UpdateWorldMatrix();
}

void Key::Update()
{
	if (isDead_) return;

	// make the key stand out with animation
	transform_.rotation_.y += 0.04f;
	floatTimer_ += 0.05f;
	transform_.translation_.y = baseY_ + std::sin(floatTimer_) * 0.1f;

	UpdateWorldMatrix();
}

void Key::OnPickup()
{
	if (holder_) return;	// prevents pickup when held by enemy
	isDead_ = true;			// in order to stop draw
}

void Key::Drop(const Vector3& dropPosition)
{
	holder_ = nullptr;
	baseY_ = 0.5f; 
	transform_.translation_ = { dropPosition.x, baseY_, dropPosition.z };
	UpdateWorldMatrix();
}
