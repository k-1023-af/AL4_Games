#include "Key.h"

void Key::Initialize(Camera* camera, const Vector3& position)
{
	Entity::Initialize(camera, position);

	baseY_ = position.y;
	transform_.scale_ = { 0.4f, 0.4f, 0.4f };
	model_ = Model::CreateFromOBJ("key", true);
	objectColor_.SetColor({ 1.0f, 0.85f, 0.0f, 1.0f }); //gold tint (just in case)

	getKeySE_ =  Audio::GetInstance()->LoadWave("sounds/getKey.wav");

	UpdateWorldMatrix();
}

void Key::Update()
{
	if (isDead_) return;

	if (holder_) {
		Vector3 holderPos = holder_->GetWorldPosition();
		bobTimer_ += 1.0f / 60.0f;

		transform_.translation_.x = holderPos.x;
		transform_.translation_.y = holderPos.y + 1.2f + std::sinf(bobTimer_ * 4.0f) * 0.1f;
		transform_.translation_.z = holderPos.z;
		transform_.rotation_.y += 0.05f;
	}
	else {
		// make the key stand out with animation
		transform_.rotation_.y += 0.04f;
		floatTimer_ += 0.05f;
		transform_.translation_.y = baseY_ + std::sin(floatTimer_) * 0.1f;
	}

	UpdateWorldMatrix();
}

void Key::OnPickup()
{
	if (holder_) return;	// prevents pickup when held by enemy

	Audio::GetInstance()->PlayWave(getKeySE_, false, 0.8f);
	isDead_ = true;			// in order to stop draw
}

void Key::Drop(const Vector3& dropPosition)
{
	holder_ = nullptr;
	baseY_ = 0.5f; 
	transform_.translation_ = { dropPosition.x, baseY_, dropPosition.z };
	UpdateWorldMatrix();
}
