#include <Windows.h>
#include "KamataEngine.h"
#include "GameScene.h"
//#include "GameScene2.h"
//#include "GameScene3.h"
#include "TitleScene.h"
#include "TutorialScene.h"

using namespace KamataEngine;

GameScene* gameScene = nullptr;
TitleScene* titleScene = nullptr;
TutorialScene* tutorialScene = nullptr;

uint32_t titleBGM = 0;
uint32_t titleBGMVoiceHandle = 0;
bool isTitleBGMPlaying = false;

enum class Scene {
	kUnknown = 0,
	kTitle,
	//kStageSelect,
	kGame1,
	//kGame2,
	//kGame3,
	kTutorial,
};

Scene scene = Scene::kUnknown;

void ChangeScene();
void UpdateScene();
void DrawScene();

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	KamataEngine::Initialize(L"LE2C_25_ファルコン_エブラハム_ルビーハイスト");

	DirectXCommon* dxCommon = DirectXCommon::GetInstance();

	ImGuiManager* imGuiManager = ImGuiManager::GetInstance();

	scene = Scene::kTitle;
	titleScene = new TitleScene();
	titleScene->Initialize();

	//tutorialScene = new TutorialScene();
	//tutorialScene->Initialize();

	titleBGM = Audio::GetInstance()->LoadWave("sounds/title.wav");
	titleBGMVoiceHandle = Audio::GetInstance()->PlayWave(titleBGM, true, 0.5f);
	isTitleBGMPlaying = true;


	while (true) { //エンジンの更新
		if (KamataEngine::Update()) {
			break;
		}
		//
		/// メインループの開始
		//

		imGuiManager->Begin();

		ChangeScene();
		UpdateScene();

		imGuiManager->End();

		///描画開始
		dxCommon->PreDraw();

		/// ゲームシーンの描画

		DrawScene();
		AxisIndicator::GetInstance()->Draw();

		imGuiManager->Draw();

		/// 描画終了
		dxCommon->PostDraw();

		//
		/// 解放処理
		//
	}

	if (isTitleBGMPlaying) {
		Audio::GetInstance()->StopWave(titleBGMVoiceHandle);
	}

	delete gameScene;
	delete titleScene;
	delete tutorialScene;

	KamataEngine::Finalize();
	
	return 0;
}

//==============================================================================
//  Helper Functions
//==============================================================================

void ChangeScene() {

	switch (scene) {
	case Scene::kTitle:
		if (titleScene->IsFinished()) {
			TitleScene::NextScene next = titleScene->GetNextScene();

			delete titleScene;
			titleScene = nullptr;

			if (next == TitleScene::NextScene::kTutorial) {
				scene = Scene::kTutorial;
				tutorialScene = new TutorialScene();
				tutorialScene->Initialize();
			}
			else {
				if (isTitleBGMPlaying) {
					Audio::GetInstance()->StopWave(titleBGMVoiceHandle);
					isTitleBGMPlaying = false;
				}

				scene = Scene::kGame1;
				gameScene = new GameScene();
				gameScene->Initialize();
			}
		}
		break;
	//case Scene::kStageSelect:
	//	if (gameScene->IsFinished()) {
	//		//scene = Scene::kTitle;
	//
	//		//delete gameScene;
	//		//gameScene = nullptr;
	//		//
	//		//titleScene = new TitleScene();
	//		//titleScene->Initialize();
	//	}
	//	break;
	//}

	case Scene::kGame1:
		if (gameScene->IsFinished()) {
			delete gameScene;
			gameScene = nullptr;

			if (!isTitleBGMPlaying) {
				titleBGMVoiceHandle = Audio::GetInstance()->PlayWave(titleBGM, true, 0.5f);
				isTitleBGMPlaying = true;
			}

			scene = Scene::kTitle;
			titleScene = new TitleScene();	// change to Stage Select
			titleScene->Initialize();
		}
		break;
	case Scene::kTutorial:
		if (tutorialScene->IsFinished()) {
			delete tutorialScene;
			tutorialScene = nullptr;

			scene = Scene::kTitle;
			titleScene = new TitleScene();
			titleScene->Initialize();
		}


		break;
	}
}

void UpdateScene() {
	switch (scene) {
	case Scene::kTitle:
		titleScene->Update();
		break;

	case Scene::kGame1:
		gameScene->Update();
		break;
	case Scene::kTutorial:
		tutorialScene->Update();
		break;
	}
	
}

void DrawScene() {
	switch (scene) {
	case Scene::kTitle:
		titleScene->Draw();
		break;

	case Scene::kGame1:
		gameScene->Draw();
		break;

	case Scene::kTutorial:
		tutorialScene->Draw();
		break;
	}
}