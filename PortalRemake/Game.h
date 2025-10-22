#pragma once
#include "SDL2/SDL.h"
#include "SDL2/SDL_mixer.h"
#include <unordered_map>
#include <string>
#include <vector>
#include "Math.h"
#include "AudioSystem.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#else
#define emscripten_cancel_main_loop()
#endif

class Game
{
public:
	Game();
	bool Initialize();
	void RunLoop();
	void EmRunIteration()
	{
		if (!mIsRunning)
		{
			emscripten_cancel_main_loop();
		}
		ProcessInput();
		UpdateGame();
		GenerateOutput();
	}
	void Shutdown();

	void AddActor(class Actor* actor);
	void RemoveActor(class Actor* actor);

	AudioSystem* GetAudio() { return mAudio; }

	class Renderer* GetRenderer() { return mRenderer; }

	class Player* GetPlayer() const { return mPlayer; }
	void SetPlayer(class Player* player) { mPlayer = player; }

	class PortalGun* GetPortalGun() const { return mPortalGun; }
	void SetPortalGun(class PortalGun* portalGun) { mPortalGun = portalGun; }

	void AddDoor(std::string id, class Door* door) { mDoors[id] = door; }
	class Door* GetDoor(std::string id) { return mDoors[id]; }

	const std::vector<class Actor*>& GetColliders() const { return mColliders; }
	void AddCollider(class Actor* collider);
	void RemoveCollider(class Actor* collider);

	const std::vector<class Actor*>& GetActors() const { return mActors; }

	class Portal* GetBluePortal() { return mBluePortal; }
	class Portal* GetOrangePortal() { return mOrangePortal; }
	void SetBluePortal(class Portal* portal) { mBluePortal = portal; }
	void SetOrangePortal(class Portal* portal) { mOrangePortal = portal; }

	bool InDebugMode() const { return mInDebugMode; }

	const float WINDOW_WIDTH = 1024.0f;
	const float WINDOW_HEIGHT = 768.0f;

	void ReloadLevel() { mNextLevelName = mCurrentLevelName; }
	void LoadLevel(std::string name) { mNextLevelName = name; }

private:
	void ProcessInput();
	void UpdateGame();
	void GenerateOutput();
	void LoadData();
	void UnloadData();

	// All the actors in the game
	std::vector<class Actor*> mActors;

	std::vector<class Actor*> mColliders;

	std::unordered_map<std::string, class Door*> mDoors;

	class Renderer* mRenderer = nullptr;
	AudioSystem* mAudio = nullptr;

	Uint32 mTicksCount = 0;
	bool mIsRunning = true;

	class Player* mPlayer = nullptr;

	class PortalGun* mPortalGun = nullptr;

	class Portal* mBluePortal = nullptr;
	class Portal* mOrangePortal = nullptr;

	bool mInDebugMode = false;
	bool mTPressedLastFrame = false;

	std::string mCurrentLevelName;
	std::string mNextLevelName;
	class InputReplay* mInputReplay = nullptr;

	bool mReloadPressedLastFrame = false;
};
