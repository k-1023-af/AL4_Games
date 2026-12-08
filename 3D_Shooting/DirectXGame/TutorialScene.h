#pragma once
//#include "IScene.h"
#include "KamataEngine.h"
#include "Fade.h"
#include "WorldUpdate.h"

using namespace KamataEngine;

class TutorialScene
{
public:
	void Initialize();
	void Update();
	void Draw();

	TutorialScene();
	~TutorialScene();

	enum class Phase {
		kFadeIn,
		kMain,
		kFadeOut,
	};
	

	bool IsFinished() const { return isFinished_; }

private:

	Phase phase_ = Phase::kFadeIn;
	Camera camera_;
	Fade* fade_ = nullptr;
	Sprite* tutorialSprite_;
	Sprite* backButton_;

	uint32_t tutorialHandle_;
	uint32_t backHandle_;


	bool isFinished_ = false;
	bool canGoBack_ = false;
};

