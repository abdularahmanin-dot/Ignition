#include "RegistryManager.h"
#include <shlobj.h>

std::vector<StartupItem> RegistryManager::GetAllItems() {
    std::vector<StartupItem> items;

    ReadKey(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"HKCU\\Run", items);
    ReadKey(HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"HKLM\\Run", items);
    ReadKey(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Run", L"HKLM\\Run (x86)", items);

    ReadStartupFolder(items);

    return items;
}

void RegistryManager::ReadKey(HKEY rootKey, const std::wstring& subKey, const std::wstring& sourceName, std::vector<StartupItem>& items) {
    HKEY hKey = NULL;

    if (RegOpenKeyExW(rootKey, subKey.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return;
    }

    DWORD index = 0;
    std::vector<wchar_t> valueName(256);
    std::vector<BYTE> valueData(1024);

    while (true) {
        DWORD nameSize = static_cast<wchar_t>(valueName.size());
        DWORD dataSize = static_cast<DWORD>(valueData.size());
        DWORD valueType = 0;

        LONG result = RegEnumValueW(
            hKey, index, valueName.data(), &nameSize,
            NULL, &valueType, (LPBYTE)valueData.data(), &dataSize
        );

        if (result == ERROR_MORE_DATA) {
            valueName.resize(valueName.size() * 2);
            valueData.resize(valueData.size() * 2);

            nameSize = static_cast<DWORD>(valueName.size());
            dataSize = static_cast<DWORD>(valueData.size());
            
            continue;
        }
        if (result != ERROR_SUCCESS)
        {
            break;
        }

        if (valueType == REG_SZ || valueType == REG_EXPAND_SZ) {
            //valueData[(dataSize / sizeof(wchar_t)) - 1] = L'\0';

            StartupItem item;
            if (dataSize > 0 && dataSize % sizeof(wchar_t) == 0)
            {
                StartupItem item;
                item.name.assign(valueName.data(), nameSize);

                size_t count = dataSize / sizeof(wchar_t);
                item.command.assign(reinterpret_cast<wchar_t*>(valueData.data()), count);
                if (!item.command.empty() && item.command.back() == L'\0') item.command.pop_back(); 

                item.source = sourceName;
                item.isEnabled = true;

                items.push_back(item);
            }
        }

        index++;
    }

    RegCloseKey(hKey);
}

void RegistryManager::ReadStartupFolder(std::vector<StartupItem>& items) {
    PWSTR folderPath = NULL;

    if (FAILED(SHGetKnownFolderPath(FOLDERID_Startup, 0, NULL, &folderPath))) {
        return;
    }

    std::wstring startupDir(folderPath);
    CoTaskMemFree(folderPath);

    std::wstring searchMask = startupDir + L"\\*.*";
    WIN32_FIND_DATAW findData;
    HANDLE hFind = FindFirstFileW(searchMask.c_str(), &findData);

    if (hFind == INVALID_HANDLE_VALUE) {
        return;
    }

    do {
        std::wstring fileName = findData.cFileName;

        if (fileName == L"." || fileName == L".." || fileName == L"desktop.ini") {
            continue;
        }

        if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            StartupItem item;
            item.name = fileName;
            item.command = startupDir + L"\\" + fileName;
            item.source = L"Startup Folder";
            item.isEnabled = true;

            items.push_back(item);
        }
    } while (FindNextFileW(hFind, &findData));

    FindClose(hFind);
}

