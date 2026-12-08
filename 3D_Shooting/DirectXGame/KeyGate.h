#pragma once
#include "Entity.h"

class KeyGate : public Entity
{
public:
	KeyGate() = default;
	~KeyGate() override = default;

	void Initialize(Camera* camera, const Vector3& position) override;
	void Update() override;
	void OnContact();

	//void SetHolder(Entity* holder) { holder_ = holder; }
	//void Drop(const Vector3& dropPosition);
	//bool IsHeld() const { return holder_ != nullptr; }

private:
	Entity* holder_ = nullptr;
	//float floatTimer_ = 0.0f;
	//float baseY_ = 0.5f;

	int openGateSE_;
};