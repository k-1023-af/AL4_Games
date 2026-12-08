#include "TitleScene.h"
#include <algorithm>
#include <numbers>

void TitleScene::Initialize() {
	camera_.Initialize();

	titleHandle_ = TextureManager::Load("titleBackground.png");
	startHandle_ = TextureManager::Load("startButton.png");
	tutorialHandle_ = TextureManager::Load("tutorialButton.png");
	backgroundSprite_ = Sprite::Create(titleHandle_, { 0.0f, 0.0f });
	startButton_ = Sprite::Create(startHandle_, { 0.0f, 0.0f });
	tutorialButton_ = Sprite::Create(tutorialHandle_, { 0.0f, 0.0f });

	fade_ = new Fade();
	fade_->Initialize();
	fade_->Start(Fade::Status::FadeIn, 1.0f);
}

void TitleScene::Update() {
#ifdef _DEBUG
	ImGui::Begin("Mouse");
	ImVec2 mousePos = ImGui::GetMousePos();
	ImGui::Text("Mouse Position: (%.1f, %.1f)", mousePos.x, mousePos.y);
	ImGui::End();

	ImGui::Render();

#endif

	switch (phase_) {

	case Phase::kFadeIn:
		if (fade_->IsFinished()) {
			phase_ = Phase::kMain;
		}
		break;
	case Phase::kMain:
	{
		POINT mousePt;
		GetCursorPos(&mousePt);
		ScreenToClient(GetActiveWindow(), &mousePt);
		float mx = static_cast<float>(mousePt.x);
		float my = static_cast<float>(mousePt.y);

		canStart_ = (mx >= 876.0f && mx <= 1168.0f && my >= 339.0f && my <= 460.0f);
		canTutorial_ = (mx >= 876.0f && mx <= 1168.0f && my >= 500.0f && my <= 624.0f);

		if (Input::GetInstance()->PushKey(DIK_SPACE)) {
			nextScene_ = NextScene::kGame;
			fade_->Start(Fade::Status::FadeOut, 1.0f);
			phase_ = Phase::kFadeOut;
		}

		if (canStart_ && Input::GetInstance()->IsPressMouse(0)) {
			nextScene_ = NextScene::kGame;
			fade_->Start(Fade::Status::FadeOut, 1.0f);
			phase_ = Phase::kFadeOut;
		}
		if (canTutorial_ && Input::GetInstance()->IsPressMouse(0)) {
			nextScene_ = NextScene::kTutorial;
			fade_->Start(Fade::Status::FadeOut, 1.0f);
			phase_ = Phase::kFadeOut;
		}
		break;
	}
	case Phase::kFadeOut:
		if (fade_->IsFinished()) {
			isFinished_ = true;
		}
		break;
	}

	camera_.UpdateMatrix();

	fade_->Update();
}

void TitleScene::Draw() {

	Sprite::PreDraw();
	backgroundSprite_->Draw();

	if (canStart_) {
		startButton_->Draw();
	}
	if (canTutorial_) {
		tutorialButton_->Draw();
	}

	Sprite::PostDraw();

	switch (phase_) {

	case Phase::kFadeIn:
		fade_->Draw();
		break;
	case Phase::kMain:
		//if (Input::GetInstance()->PushKey(DIK_SPACE)) {
		//	isFinished_ = true;
		//}
		break;
	case Phase::kFadeOut:
		fade_->Draw();
		break;
	}
}

TitleScene::TitleScene()
{
}

TitleScene::~TitleScene() {

	delete backgroundSprite_;
	delete startButton_;
	delete tutorialButton_;

	delete fade_;
}
