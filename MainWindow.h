#pragma once
#include <windows.h>
#include <commctrl.h>
#include <vector>
#include "RegistryManager.h"

#pragma comment(lib, "comctl32.lib") 

class MainWindow {
public:
    MainWindow(HINSTANCE hInstance);
    bool Create(int nCmdShow); 
    int RunMessageLoop();  

private:
    HINSTANCE m_hInstance;    
    HWND m_hwnd = NULL;        
    HWND m_hList = NULL;      
    RegistryManager m_regManager; 

    void InitControls();       
    void RefreshList();    
    void OnRefreshButton();

    static LRESULT CALLBACK StaticWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam);
};