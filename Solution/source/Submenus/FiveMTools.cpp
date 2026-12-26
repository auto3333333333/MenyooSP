/*
* Menyoo PC - FiveM 向け開発支援ツール
* 作成者: Auto3
* ライセンス: GNU GPL v3 以降 (Menyoo 本体と同じ)
*
* サーバーのスクリプト制作で使う値を読み取ってコピーする機能。
* ゲーム内の状態は変更しない。
*/
#include "FiveMTools.h"

#include "..\macros.h"
#include "..\Menu\Menu.h"
#include "..\Natives\natives2.h"
#include "..\Scripting\Game.h"
#include "..\Util\GTAmath.h"

#include <Windows.h>
#include <cstdio>
#include <string>

namespace
{
	bool CopyToClipboard(const std::string& text)
	{
		if (!OpenClipboard(nullptr))
			return false;
		EmptyClipboard();

		bool ok = false;
		HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, text.size() + 1);
		if (memory != nullptr)
		{
			void* target = GlobalLock(memory);
			if (target != nullptr)
			{
				memcpy(target, text.c_str(), text.size() + 1);
				GlobalUnlock(memory);
				// 成功するとメモリの所有権はシステムに移る
				ok = SetClipboardData(CF_TEXT, memory) != nullptr;
			}
			if (!ok)
				GlobalFree(memory);
		}
		CloseClipboard();
		return ok;
	}

	void CopyAndNotify(const std::string& text)
	{
		if (CopyToClipboard(text))
			Game::Print::ShowNotification("Copied to clipboard", text);
		else
			Game::Print::ShowNotification("~r~Error:~s~ Unable to copy to clipboard.");
	}

	std::string HashText(Hash model)
	{
		char buffer[32];
		snprintf(buffer, sizeof(buffer), "0x%08X", static_cast<unsigned int>(model));
		return buffer;
	}

	std::string EntityInfo(Entity entity)
	{
		const Vector3 pos = GET_ENTITY_COORDS(entity, true);
		const int netId = NETWORK_GET_ENTITY_IS_NETWORKED(entity) ? NETWORK_GET_NETWORK_ID_FROM_ENTITY(entity) : 0;
		char buffer[256];
		snprintf(buffer, sizeof(buffer), "model = %s, netId = %d, coords = vector4(%.2f, %.2f, %.2f, %.2f)",
			HashText(GET_ENTITY_MODEL(entity)).c_str(), netId, pos.x, pos.y, pos.z, GET_ENTITY_HEADING(entity));
		return buffer;
	}
}

namespace sub
{
	void FiveMToolsMenu()
	{
		static Entity lastAimed = 0;

		const Ped ped = PLAYER_PED_ID();
		const bool inVehicle = IS_PED_IN_ANY_VEHICLE(ped, false) != 0;
		// 乗車中は車両の座標と向きを使う
		const Entity self = inVehicle ? GET_VEHICLE_PED_IS_IN(ped, false) : ped;
		const Vector3 pos = GET_ENTITY_COORDS(self, true);
		const float heading = GET_ENTITY_HEADING(self);

		// このメニューを開いている間に狙った対象を覚えておく
		Entity aimed = 0;
		if (GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(PLAYER_ID(), &aimed) && aimed != 0)
			lastAimed = aimed;
		if (lastAimed != 0 && !DOES_ENTITY_EXIST(lastAimed))
			lastAimed = 0;

		bool copyVector3 = false, copyVector4 = false, copyTable = false, copyHeading = false,
			copyPedModel = false, copyVehicleModel = false, copyAimed = false;
		char buffer[192];

		AddTitle("FiveM Tools");
		AddBreak("---Coordinates---");
		AddOption("Copy vector3", copyVector3);
		AddOption("Copy vector4", copyVector4);
		AddOption("Copy Lua Table", copyTable);
		AddOption("Copy Heading", copyHeading);
		AddBreak("---Models---");
		AddOption("Copy Ped Model Hash", copyPedModel);
		AddOption("Copy Vehicle Model Hash", copyVehicleModel);
		AddOption("Copy Aimed Entity Info", copyAimed);
		AddOptionDescription("Aim at an entity while this menu is open, then select.");

		if (copyVector3)
		{
			snprintf(buffer, sizeof(buffer), "vector3(%.2f, %.2f, %.2f)", pos.x, pos.y, pos.z);
			CopyAndNotify(buffer);
		}
		if (copyVector4)
		{
			snprintf(buffer, sizeof(buffer), "vector4(%.2f, %.2f, %.2f, %.2f)", pos.x, pos.y, pos.z, heading);
			CopyAndNotify(buffer);
		}
		if (copyTable)
		{
			snprintf(buffer, sizeof(buffer), "{ x = %.2f, y = %.2f, z = %.2f, h = %.2f }", pos.x, pos.y, pos.z, heading);
			CopyAndNotify(buffer);
		}
		if (copyHeading)
		{
			snprintf(buffer, sizeof(buffer), "%.2f", heading);
			CopyAndNotify(buffer);
		}
		if (copyPedModel)
			CopyAndNotify(HashText(GET_ENTITY_MODEL(ped)));
		if (copyVehicleModel)
		{
			if (inVehicle)
				CopyAndNotify(HashText(GET_ENTITY_MODEL(self)));
			else
				Game::Print::ShowNotification("~r~Error:~s~ You are not in a vehicle.");
		}
		if (copyAimed)
		{
			if (lastAimed != 0)
				CopyAndNotify(EntityInfo(lastAimed));
			else
				Game::Print::ShowNotification("~r~Error:~s~ No aimed entity.");
		}
	}
}

#include "..\Menu\submenu_switch.h"
#include "..\Menu\submenu_enum.h"
REGISTER_SUBMENU(FIVEMTOOLS, sub::FiveMToolsMenu)
