#include "RegistryManager.h"

std::vector<StartupItem> RegistryManager::GetAllItems() {
    std::vector<StartupItem> items;

    ReadKey(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"HKCU\\Run", items);

    ReadKey(HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"HKLM\\Run", items);

    return items;
}

void RegistryManager::ReadKey(HKEY rootKey, const std::wstring& subKey, const std::wstring& sourceName, std::vector<StartupItem>& items) {
    HKEY hKey = NULL;

    if (RegOpenKeyExW(rootKey, subKey.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return;
    }

    DWORD index = 0;
    wchar_t valueName[256];
    wchar_t valueData[1024];

    while (true) {
        DWORD nameSize = 256;
        DWORD dataSize = sizeof(valueData);    
        DWORD valueType = 0;

        LONG result = RegEnumValueW(
            hKey, index, valueName, &nameSize,
            NULL, &valueType, (LPBYTE)valueData, &dataSize
        );

        if (result != ERROR_SUCCESS) {
            break;
        }

        if (valueType == REG_SZ || valueType == REG_EXPAND_SZ) {
            valueData[(dataSize / sizeof(wchar_t)) - 1] = L'\0';

            StartupItem item;
            item.name = valueName;
            item.command = valueData;
            item.source = sourceName;
            item.isEnabled = true;

            items.push_back(item);
        }

        index++;
    }

    RegCloseKey(hKey);
}
