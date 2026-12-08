#include "Jewel.h"

void Jewel::Initialize(Camera* camera, const Vector3& position)
{
	Entity::Initialize(camera, position);

	baseY_ = position.y;
	transform_.scale_ = { 0.4f, 0.4f, 0.4f };
	model_ = Model::CreateFromOBJ("jewel", true);
	objectColor_.SetColor({ 1.0f, 0.85f, 0.0f, 1.0f }); //gold tint (just in case)

	getJewelSE_ = Audio::GetInstance()->LoadWave("sounds/getJewel.wav");

	UpdateWorldMatrix();
}

void Jewel::Update()
{
	if (isDead_) return;

	// make the key stand out with animation
	transform_.rotation_.y += 0.04f;
	floatTimer_ += 0.05f;
	transform_.translation_.y = baseY_ + std::sin(floatTimer_) * 0.1f;

	UpdateWorldMatrix();
}

void Jewel::OnPickup()
{
	if (holder_) return;	// prevents pickup when held by enemy

	Audio::GetInstance()->PlayWave(getJewelSE_, false, 0.8f);
	isDead_ = true;			// in order to stop draw
}

void Jewel::Drop(const Vector3& dropPosition)
{
	holder_ = nullptr;
	baseY_ = 0.5f;
	transform_.translation_ = { dropPosition.x, baseY_, dropPosition.z };
	UpdateWorldMatrix();
}
