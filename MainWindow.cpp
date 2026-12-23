#include "MainWindow.h"

// Конструктор: запоминаем HINSTANCE программы и включаем современные контролы Windows
MainWindow::MainWindow(HINSTANCE hInstance) : m_hInstance(hInstance) {
    InitCommonControls();
}

bool MainWindow::Create(int nCmdShow) {
    const wchar_t CLASS_NAME[] = L"IgnitionMainWindowClass";

    // Регистрируем шаблон окна
    WNDCLASSW wc = {};
    wc.lpfnWndProc = StaticWindowProc;
    wc.hInstance = m_hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); // Стандартный светлый фон окна

    RegisterClassW(&wc);

    // Создаём само окно и передаём указатель `this` (наш объект MainWindow) последним параметром
    m_hwnd = CreateWindowExW(
        0, CLASS_NAME, L"Ignition — Анализатор автозагрузки",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 900, 550,
        NULL, NULL, m_hInstance, this
    );

    if (!m_hwnd) return false;

    InitControls(); // Создаём таблицу и кнопки внутри
    RefreshList();  // Сразу загружаем данные из реестра

    ShowWindow(m_hwnd, nCmdShow);
    return true;
}

void MainWindow::InitControls() {
    HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT); // Аккуратный системный шрифт

    // Создаём таблицу ListView
    m_hList = CreateWindowExW(
        WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
        15, 60, 850, 430,
        m_hwnd, (HMENU)1001, m_hInstance, NULL
    );
    //Создаем кнопку Button
    HWND hBtnRefresh = CreateWindowExW(
        0, L"BUTTON", L"Обновить",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        15, 15, 120, 30,
        m_hwnd, (HMENU)1002, m_hInstance, NULL
    );
    SendMessage(m_hList, WM_SETFONT, (WPARAM)hFont, TRUE);
    ListView_SetExtendedListViewStyle(m_hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    // Настраиваем 3 колонки: Имя, Источник, Путь запуска
    LVCOLUMNW lvc = { 0 };
    lvc.mask = LVCF_TEXT | LVCF_WIDTH;

    lvc.pszText = (LPWSTR)L"Программа";
    lvc.cx = 220;
    ListView_InsertColumn(m_hList, 0, &lvc);

    lvc.pszText = (LPWSTR)L"Источник";
    lvc.cx = 120;
    ListView_InsertColumn(m_hList, 1, &lvc);

    lvc.pszText = (LPWSTR)L"Команда запуска";
    lvc.cx = 500;
    ListView_InsertColumn(m_hList, 2, &lvc);
}

// Загружаем данные из реестра в нашу таблицу
void MainWindow::RefreshList() {
    ListView_DeleteAllItems(m_hList); // Очищаем старые строки

    // Получаем свежий список программ из нашего RegistryManager!
    std::vector<StartupItem> apps = m_regManager.GetAllItems();

    // Проходим по вектору обычным циклом for и добавляем каждую программу в таблицу
    for (int i = 0; i < (int)apps.size(); i++) {
        // 1. Создаём строку (нулевая колонка — Имя программы)
        LVITEMW lvItem = { 0 };
        lvItem.mask = LVIF_TEXT;
        lvItem.iItem = i;
        lvItem.pszText = (LPWSTR)apps[i].name.c_str();
        ListView_InsertItem(m_hList, &lvItem);

        // 2. Заполняем остальные колонки этой же строки (1 — Источник, 2 — Команда запуска)
        ListView_SetItemText(m_hList, i, 1, (LPWSTR)apps[i].source.c_str());
        ListView_SetItemText(m_hList, i, 2, (LPWSTR)apps[i].command.c_str());
    }
}

void MainWindow::OnRefreshButton() {
    MessageBoxW(m_hwnd, L"Кнопка работает!", L"Тест", MB_OK);
}


// Главный цикл жизни окна (спит, пока не придёт клик или нажатие клавиши)
int MainWindow::RunMessageLoop() {
    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}

// Статический переходник: связывает сишный WinAPI с нашим C++ классом MainWindow
LRESULT CALLBACK MainWindow::StaticWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    MainWindow* pThis = nullptr;

    if (uMsg == WM_NCCREATE) {
        // При создании окна достаём указатель `this`, который мы передали в CreateWindowExW
        CREATESTRUCTW* pCreate = (CREATESTRUCTW*)lParam;
        pThis = (MainWindow*)pCreate->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)pThis);
        pThis->m_hwnd = hwnd;
    }
    else {
        // При всех следующих событиях просто забираем сохранённый указатель
        pThis = (MainWindow*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    }

    if (pThis) {
        return pThis->HandleMessage(uMsg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

LRESULT MainWindow::HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_SIZE: {
        // Когда пользователь растягивает окно — растягиваем и таблицу внутри!
        int width = LOWORD(lParam);
        int height = HIWORD(lParam);
        if (m_hList) {
            MoveWindow(m_hList, 15, 60, width - 30, height - 75, TRUE);
        }
        return 0;
    }

    case WM_COMMAND: {
        // Извлекаем ID элемента, по которому кликнули
        int controlId = LOWORD(wParam);
        // Извлекаем код уведомления (для кнопки клик — это BN_CLICKED)
        int notifyCode = HIWORD(wParam);

        if (controlId == 1002 && notifyCode == BN_CLICKED) {
            OnRefreshButton();
        }
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(m_hwnd, uMsg, wParam, lParam);
}
