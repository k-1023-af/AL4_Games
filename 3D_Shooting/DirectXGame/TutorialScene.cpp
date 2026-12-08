#include "TutorialScene.h"

void TutorialScene::Initialize()
{
	camera_.Initialize();

	tutorialHandle_ = TextureManager::Load("tutorialBackground.png");
	backHandle_ = TextureManager::Load("backButton.png");
	tutorialSprite_ = Sprite::Create(tutorialHandle_, { 0.0f, 0.0f });
	backButton_ = Sprite::Create(backHandle_, { 0.0f, 0.0f });


	fade_ = new Fade();
	fade_->Initialize();
	fade_->Start(Fade::Status::FadeIn, 1.0f);
}

void TutorialScene::Update()
{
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
		if (Input::GetInstance()->PushKey(DIK_SPACE)) {
			fade_->Start(Fade::Status::FadeOut, 1.0f);
			phase_ = Phase::kFadeOut;
		}
		break;
	case Phase::kFadeOut:
		if (fade_->IsFinished()) {
			isFinished_ = true;
		}
		break;
	}

	camera_.UpdateMatrix();

	fade_->Update();

}

void TutorialScene::Draw()
{
	Sprite::PreDraw();

	tutorialSprite_->Draw();
	if (canGoBack_) {
		backButton_->Draw();
	}

	Sprite::PostDraw();

	switch (phase_) {

	case Phase::kFadeIn:
		fade_->Draw();
		break;
	case Phase::kMain:
	{
		POINT mousePt;
		GetCursorPos(&mousePt);
		ScreenToClient(GetActiveWindow(), &mousePt);
		float mx = static_cast<float>(mousePt.x);
		float my = static_cast<float>(mousePt.y);

		// Replace with the actual screen bounds of your Back button
		canGoBack_ = (mx >= 19.0f && mx <= 147.0f && my >= 42.0f && my <= 171.0f);

		if (Input::GetInstance()->PushKey(DIK_ESCAPE) ||
			(canGoBack_ && Input::GetInstance()->IsTriggerMouse(0))) {
			fade_->Start(Fade::Status::FadeOut, 1.0f);
			phase_ = Phase::kFadeOut;
		}
		break;
	}
	case Phase::kFadeOut:
		fade_->Draw();
		break;
	}
}

TutorialScene::TutorialScene()
{
}

TutorialScene::~TutorialScene()
{
	delete fade_;
}
