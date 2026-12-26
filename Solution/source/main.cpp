/*
THIS FILE IS A PART OF GTA V SCRIPT HOOK SDK
http://dev-c.com
(C) Alexander Blade 2015
*/
/*
* ALTERED SOURCE
* Menyoo PC - Grand Theft Auto V single-player trainer mod
* Copyright (C) 2019  MAFINS
*/
#include "main.h"

//#include "macros.h"

#include "Util\keyboard.h"
#include "Util\FiveM.h"
#include "Memory\GTAmemory.h"
#include "Util\FileLogger.h"
#include "Menu\Routine.h"
#include "Menu\Menu.h"
#include "Menu\MenuConfig.h"
#include "Submenus/Spooner/ImGuiSpooner.h"

#include <Windows.h>
#include <Psapi.h>
#include <sstream>

#include <string>

void InitMenyoo()
{
	MenuConfig::ConfigInit();

	g_isEnhanced = [] {
		char path[MAX_PATH];
		GetModuleFileNameA(GetModuleHandleA(nullptr), path, MAX_PATH);

		const char* filename = strrchr(path, '\\');
		filename = filename ? filename + 1 : path;
		return (_stricmp(filename, "GTA5_Enhanced.exe") == 0);
		}();

	std::string gameName = g_isEnhanced ? "GTA5_Enhanced" : "GTA5";

	if (!GetModuleInformation(GetCurrentProcess(), g_MainModule, &g_MainModuleInfo, sizeof(g_MainModuleInfo)))
		addlog(ige::LogType::LOG_ERROR, "MODULEINFOを取得できません: " + gameName + ".exe");
	else
	{
		std::ostringstream moduleinfostream;
		moduleinfostream << "MODULEINFO: lpBaseofDll=" << g_MainModuleInfo.lpBaseOfDll
			<< ", SizeOfImage=" << g_MainModuleInfo.SizeOfImage
			<< ", EntryPoint=" << g_MainModuleInfo.EntryPoint;

		addlog(ige::LogType::LOG_INFO, moduleinfostream.str());
	}

	// FiveM はゲームコードを独自に管理しているため、フックは張らない
	if (!FiveM::IsFiveM())
	{
		addlog(ige::LogType::LOG_TRACE, "フックの設定を試行中");
		setupHooks();
	}
	addlog(ige::LogType::LOG_TRACE, "GTAmemoryを初期化中");
	GTAmemory::Init();

	FiveM::g_initDone = true;
}

BOOL APIENTRY DllMain(HMODULE hInstance, DWORD reason, LPVOID lpReserved)
{
	switch (reason)
	{
	case DLL_PROCESS_ATTACH:
	{
		//g_MainModule = hInstance;
		g_MainModule = GetModuleHandle(NULL);
		// FiveM では DllMain で重い処理をせず、サーバーが ScriptHook を
		// 許可してスクリプトスレッドが動き出してから初期化する
		if (!FiveM::IsFiveM())
			InitMenyoo();

		addlog(ige::LogType::LOG_TRACE, "スクリプトスレッド ThreadMenyooMain を登録中");
		scriptRegister(hInstance, ThreadMenyooMain);
		addlog(ige::LogType::LOG_TRACE, "スクリプトスレッド Thread_menu_loops2 を登録中");
		scriptRegisterAdditionalThread(hInstance, ThreadMenuLoops2);

		addlog(ige::LogType::LOG_TRACE, "キーボードハンドラーを登録中");
		keyboardHandlerRegister(OnKeyboardMessage);
		addlog(ige::LogType::LOG_TRACE, "スクリプトの登録が完了しました");

		break;
	}
	case DLL_PROCESS_DETACH:
		sub::Spooner::ImGuiSpooner::Shutdown();
		scriptUnregister(hInstance);
		keyboardHandlerUnregister(OnKeyboardMessage);
		removeHooks();
		break;
	}
	return TRUE;
}

