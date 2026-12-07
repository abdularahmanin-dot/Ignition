#pragma once
#include <string>

struct StartupItem {
	std::wstring name;
	std::wstring command;
	std::wstring source;
	bool isEnabled = true;
};

