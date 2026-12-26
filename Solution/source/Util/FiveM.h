#pragma once
// FiveM で動作させるための共通処理

#include <Windows.h>
#include <cstdlib>
#include <cstring>
#include <string>

#include "../main.h" // eGameVersion

namespace FiveM
{
	// FiveM の ASI ローダーが読み込まれていれば FiveM 上で動作している
	inline bool IsFiveM()
	{
		static const bool result = GetModuleHandleA("asi-five.dll") != nullptr;
		return result;
	}

	// Menyoo の初期化が終わったかどうか
	inline bool g_initDone = false;

	// Menyoo.asi が置かれているフォルダ (末尾の \\ なし)
	inline std::wstring ModuleDirectoryW()
	{
		HMODULE module = nullptr;
		GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			reinterpret_cast<LPCWSTR>(&g_initDone), &module);
		wchar_t path[MAX_PATH] = {};
		GetModuleFileNameW(module, path, MAX_PATH);
		std::wstring result = path;
		return result.substr(0, result.rfind(L'\\'));
	}

	inline std::string ModuleDirectoryA()
	{
		HMODULE module = nullptr;
		GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			reinterpret_cast<LPCWSTR>(&g_initDone), &module);
		char path[MAX_PATH] = {};
		GetModuleFileNameA(module, path, MAX_PATH);
		std::string result = path;
		return result.substr(0, result.rfind('\\'));
	}

	// FiveM の getGameVersion() は b3095 相当までしか返さないため、
	// EXE 名 (FiveM_b3889_GTAProcess.exe) から実際のビルドを判定する
	inline eGameVersion AdjustGameVersion(eGameVersion reported)
	{
		if (!IsFiveM())
			return reported;

		char path[MAX_PATH] = {};
		GetModuleFileNameA(nullptr, path, MAX_PATH);
		const char* name = strrchr(path, '\\');
		const char* tag = strstr(name ? name : path, "_b");
		const int build = tag ? atoi(tag + 2) : 0;

		if (build >= 3889) return VER_1_0_3889_0;
		if (build >= 3788) return VER_1_0_3788_0;
		return reported;
	}
}
