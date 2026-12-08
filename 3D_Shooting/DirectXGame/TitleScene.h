#pragma once
//#include "IScene.h"
#include "KamataEngine.h"
#include "Fade.h"
#include "WorldUpdate.h"

using namespace KamataEngine;

class TitleScene /*: public IScene*/ {
public:
	void Initialize();
	void Update();
	void Draw();

	TitleScene();
	~TitleScene();

	enum class Phase {
		kFadeIn,
		kMain,
		kFadeOut,
	};
	enum class NextScene {
		kNone,
		kGame,
		kTutorial
	};

	NextScene GetNextScene() const { return nextScene_; }

	bool IsFinished() const { return isFinished_; }

private:
	NextScene nextScene_ = NextScene::kNone;

	Phase phase_ = Phase::kFadeIn;

	Camera camera_;
	Fade* fade_;
	Sprite* backgroundSprite_;
	Sprite* startButton_;
	Sprite* tutorialButton_;

	uint32_t titleHandle_;
	uint32_t startHandle_;
	uint32_t tutorialHandle_;

	bool isFinished_ = false;
	bool canStart_ = false;
	bool canTutorial_ = false;

};

