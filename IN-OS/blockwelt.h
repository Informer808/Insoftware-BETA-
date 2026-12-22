#pragma once
#include <windows.h>
#include <string>
void BlockWeltRegister(HINSTANCE inst);
HWND BlockWeltOpen(HWND owner, const std::string& datenDir);
