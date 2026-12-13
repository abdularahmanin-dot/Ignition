#pragma once
#include <vector>
#include <windows.h>
#include "StartupItem.h"

class RegistryManager {
public:
	std::vector<StartupItem> GetAllItems();
private:
	void ReadKey(HKEY rootKey, const std::wstring& subKey, const std::wstring& sourceName, std::vector<StartupItem>& items);
	void ReadStartupFolder(std::vector<StartupItem>& items);
};