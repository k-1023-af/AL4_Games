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

	KamataEngine::Initialize(L"LE2C_25_ファルコン_エブラハム_AL3_3DShooting");

	DirectXCommon* dxCommon = DirectXCommon::GetInstance();

	ImGuiManager* imGuiManager = ImGuiManager::GetInstance();

	scene = Scene::kTitle;
	titleScene = new TitleScene();
	titleScene->Initialize();

	//tutorialScene = new TutorialScene();
	//tutorialScene->Initialize();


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
			scene = Scene::kGame1;

			delete titleScene;
			titleScene = nullptr;

			gameScene = new GameScene();
			gameScene->Initialize();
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
			scene = Scene::kTitle;

			delete gameScene;
			gameScene = nullptr;

			titleScene = new TitleScene();	// change to Stage Select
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
	}
}