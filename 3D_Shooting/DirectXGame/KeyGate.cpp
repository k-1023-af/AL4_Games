#include "KeyGate.h"

void KeyGate::Initialize(Camera* camera, const Vector3& position)
{
	Entity::Initialize(camera, position);

	openGateSE_ = Audio::GetInstance()->LoadWave("sounds/openGate.wav");

	UpdateWorldMatrix();
}

void KeyGate::Update()
{
	if (isDead_) return;

	UpdateWorldMatrix();
}

void KeyGate::OnContact()
{
	
	Audio::GetInstance()->PlayWave(openGateSE_, false, 0.8f);
	isDead_ = true;			// in order to stop draw
}
