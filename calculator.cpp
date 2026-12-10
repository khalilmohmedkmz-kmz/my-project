#include <windows.h>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <algorithm>

#define ID_DISPLAY  100
#define ID_BTN_0    101
#define ID_BTN_1    102
#define ID_BTN_2    103
#define ID_BTN_3    104
#define ID_BTN_4    105
#define ID_BTN_5    106
#define ID_BTN_6    107
#define ID_BTN_7    108
#define ID_BTN_8    109
#define ID_BTN_9    110
#define ID_BTN_ADD  111
#define ID_BTN_SUB  112
#define ID_BTN_MUL  113
#define ID_BTN_DIV  114
#define ID_BTN_EQ   115
#define ID_BTN_CLR  116
#define ID_BTN_DOT  117
#define ID_BTN_BKSP 118

struct ButtonItem {
    int id;
    const char* label;
    int row;
    int col;
    int rowSpan;
    int colSpan;
    HWND hwnd;
    COLORREF bgNormal;
    COLORREF bgHover;
    COLORREF borderColor;
    COLORREF fgColor;
};

HWND hDisplay = NULL;
HFONT hFontDisplay = NULL;
HFONT hFontBtn = NULL;
HICON hCalcIconLarge = NULL;
HICON hCalcIconSmall = NULL;
int hoveredBtnId = -1;
bool trackingMouse = false;

// حالة الآلة الحاسبة (منفصلة عن نص العرض لتفادي أخطاء التحليل)
double firstNum = 0.0;
char currentOp = 0;
std::string currentInput = "0";
bool hasFirstNum = false;
bool waitingSecondNum = false;
bool justCalculated = false;
bool isErrorState = false;

// لوحة ألوان داكنة متوازنة وعالية التباين
const COLORREF CLR_BG_MAIN      = RGB(17, 20, 28);
const COLORREF CLR_DISPLAY_BG   = RGB(27, 32, 44);
const COLORREF CLR_DISPLAY_TEXT = RGB(248, 250, 252);
const COLORREF CLR_NUM_BG       = RGB(38, 45, 61);
const COLORREF CLR_NUM_HOVER    = RGB(52, 61, 82);
const COLORREF CLR_OP_BG        = RGB(217, 119, 6);
const COLORREF CLR_OP_HOVER     = RGB(245, 158, 11);
const COLORREF CLR_CLR_BG       = RGB(153, 27, 27);
const COLORREF CLR_CLR_HOVER    = RGB(185, 28, 28);
const COLORREF CLR_BKSP_BG      = RGB(51, 58, 74);
const COLORREF CLR_BKSP_HOVER   = RGB(68, 77, 98);
const COLORREF CLR_EQ_BG        = RGB(16, 185, 129);
const COLORREF CLR_EQ_HOVER     = RGB(52, 211, 153);
const COLORREF CLR_BORDER       = RGB(55, 65, 81);
const COLORREF CLR_TXT_WHITE    = RGB(255, 255, 255);

HBRUSH hBrushMainBg = CreateSolidBrush(CLR_BG_MAIN);
HBRUSH hBrushDisplayBg = CreateSolidBrush(CLR_DISPLAY_BG);

ButtonItem g_buttons[] = {
    // الصف 0: C  <  /  *
    {ID_BTN_CLR,  "C",  0, 0, 1, 1, NULL, CLR_CLR_BG,  CLR_CLR_HOVER,  CLR_BORDER, CLR_TXT_WHITE},
    {ID_BTN_BKSP, "<",  0, 1, 1, 1, NULL, CLR_BKSP_BG, CLR_BKSP_HOVER, CLR_BORDER, CLR_TXT_WHITE},
    {ID_BTN_DIV,  "/",  0, 2, 1, 1, NULL, CLR_OP_BG,   CLR_OP_HOVER,   CLR_BORDER, CLR_TXT_WHITE},
    {ID_BTN_MUL,  "*",  0, 3, 1, 1, NULL, CLR_OP_BG,   CLR_OP_HOVER,   CLR_BORDER, CLR_TXT_WHITE},

    // الصف 1: 7  8  9  -
    {ID_BTN_7,    "7",  1, 0, 1, 1, NULL, CLR_NUM_BG,  CLR_NUM_HOVER,  CLR_BORDER, CLR_TXT_WHITE},
    {ID_BTN_8,    "8",  1, 1, 1, 1, NULL, CLR_NUM_BG,  CLR_NUM_HOVER,  CLR_BORDER, CLR_TXT_WHITE},
    {ID_BTN_9,    "9",  1, 2, 1, 1, NULL, CLR_NUM_BG,  CLR_NUM_HOVER,  CLR_BORDER, CLR_TXT_WHITE},
    {ID_BTN_SUB,  "-",  1, 3, 1, 1, NULL, CLR_OP_BG,   CLR_OP_HOVER,   CLR_BORDER, CLR_TXT_WHITE},

    // الصف 2: 4  5  6  +
    {ID_BTN_4,    "4",  2, 0, 1, 1, NULL, CLR_NUM_BG,  CLR_NUM_HOVER,  CLR_BORDER, CLR_TXT_WHITE},
    {ID_BTN_5,    "5",  2, 1, 1, 1, NULL, CLR_NUM_BG,  CLR_NUM_HOVER,  CLR_BORDER, CLR_TXT_WHITE},
    {ID_BTN_6,    "6",  2, 2, 1, 1, NULL, CLR_NUM_BG,  CLR_NUM_HOVER,  CLR_BORDER, CLR_TXT_WHITE},
    {ID_BTN_ADD,  "+",  2, 3, 1, 1, NULL, CLR_OP_BG,   CLR_OP_HOVER,   CLR_BORDER, CLR_TXT_WHITE},

    // الصف 3: 1  2  3  = (يمتد صفين رأسياً)
    {ID_BTN_1,    "1",  3, 0, 1, 1, NULL, CLR_NUM_BG,  CLR_NUM_HOVER,  CLR_BORDER, CLR_TXT_WHITE},
    {ID_BTN_2,    "2",  3, 1, 1, 1, NULL, CLR_NUM_BG,  CLR_NUM_HOVER,  CLR_BORDER, CLR_TXT_WHITE},
    {ID_BTN_3,    "3",  3, 2, 1, 1, NULL, CLR_NUM_BG,  CLR_NUM_HOVER,  CLR_BORDER, CLR_TXT_WHITE},
    {ID_BTN_EQ,   "=",  3, 3, 2, 1, NULL, CLR_EQ_BG,   CLR_EQ_HOVER,   CLR_BORDER, CLR_TXT_WHITE},

    // الصف 4: 0 (يمتد عمودين أفقياً)  .
    {ID_BTN_0,    "0",  4, 0, 1, 2, NULL, CLR_NUM_BG,  CLR_NUM_HOVER,  CLR_BORDER, CLR_TXT_WHITE},
    {ID_BTN_DOT,  ".",  4, 2, 1, 1, NULL, CLR_NUM_BG,  CLR_NUM_HOVER,  CLR_BORDER, CLR_TXT_WHITE}
};

const int BTN_COUNT = sizeof(g_buttons) / sizeof(g_buttons[0]);

std::string FormatNumber(double val) {
    if (val == 0.0) return "0";
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.10g", val);
    return std::string(buf);
}

void SyncDisplay() {
    if (!hDisplay) return;
    if (isErrorState) {
        SetWindowTextA(hDisplay, "Error");
        return;
    }

    std::string screen;
    if (hasFirstNum && currentOp != 0) {
        screen = FormatNumber(firstNum) + " " + std::string(1, currentOp);
        if (!waitingSecondNum) {
            screen += " " + currentInput;
        }
    } else {
        screen = currentInput;
    }
    SetWindowTextA(hDisplay, screen.c_str());
}

void ClearAll() {
    firstNum = 0.0;
    currentOp = 0;
    currentInput = "0";
    hasFirstNum = false;
    waitingSecondNum = false;
    justCalculated = false;
    isErrorState = false;
    SyncDisplay();
}

void AppendDigitOrDot(char ch) {
    if (isErrorState || justCalculated) {
        ClearAll();
    }

    if (waitingSecondNum) {
        currentInput = (ch == '.') ? "0." : std::string(1, ch);
        waitingSecondNum = false;
        SyncDisplay();
        return;
    }

    if (ch == '.') {
        if (currentInput.find('.') == std::string::npos) {
            currentInput += '.';
        }
    } else {
        if (currentInput == "0") {
            currentInput = std::string(1, ch);
        } else if (currentInput == "-0") {
            currentInput = "-" + std::string(1, ch);
        } else if (currentInput.size() < 15) {
            currentInput += ch;
        }
    }
    SyncDisplay();
}

bool ApplyOperation(double a, double b, char op, double& outResult) {
    switch (op) {
        case '+': outResult = a + b; return true;
        case '-': outResult = a - b; return true;
        case '*': outResult = a * b; return true;
        case '/':
            if (b == 0.0) return false;
            outResult = a / b;
            return true;
        default:
            outResult = b;
            return true;
    }
}

void SetOperation(char op) {
    if (isErrorState) {
        ClearAll();
        return;
    }

    double curVal = std::atof(currentInput.c_str());

    if (!hasFirstNum) {
        firstNum = curVal;
        hasFirstNum = true;
    } else if (!waitingSecondNum) {
        double res = 0.0;
        if (!ApplyOperation(firstNum, curVal, currentOp, res)) {
            isErrorState = true;
            SyncDisplay();
            return;
        }
        firstNum = res;
    }

    currentOp = op;
    waitingSecondNum = true;
    justCalculated = false;
    SyncDisplay();
}

void CalculateResult() {
    if (isErrorState || !hasFirstNum || currentOp == 0) return;

    double secondVal = waitingSecondNum ? firstNum : std::atof(currentInput.c_str());
    double res = 0.0;

    if (!ApplyOperation(firstNum, secondVal, currentOp, res)) {
        isErrorState = true;
        SyncDisplay();
        return;
    }

    currentInput = FormatNumber(res);
    firstNum = res;
    currentOp = 0;
    hasFirstNum = false;
    waitingSecondNum = false;
    justCalculated = true;
    SyncDisplay();
}

void BackspaceInput() {
    if (isErrorState || justCalculated) {
        ClearAll();
        return;
    }

    if (waitingSecondNum) {
        currentOp = 0;
        hasFirstNum = false;
        waitingSecondNum = false;
        currentInput = FormatNumber(firstNum);
        SyncDisplay();
        return;
    }

    if (currentInput.size() <= 1 || (currentInput.size() == 2 && currentInput[0] == '-')) {
        currentInput = "0";
    } else {
        currentInput.pop_back();
    }
    SyncDisplay();
}

void HandleKeyChar(char ch) {
    if ((ch >= '0' && ch <= '9') || ch == '.') {
        AppendDigitOrDot(ch);
    } else if (ch == '+' || ch == '-' || ch == '*' || ch == '/') {
        SetOperation(ch);
    } else if (ch == '=' || ch == '\r' || ch == '\n') {
        CalculateResult();
    } else if (ch == '\b') {
        BackspaceInput();
    } else if (ch == 27) {
        ClearAll();
    }
}

// دالة توليد الأيقونة المخصصة برمجياً (المقترح رقم 3)
HICON CreateCustomCalculatorIcon(int size) {
    HDC hdcScreen = GetDC(NULL);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);

    BITMAPV5HEADER bi = { 0 };
    bi.bV5Size = sizeof(BITMAPV5HEADER);
    bi.bV5Width = size;
    bi.bV5Height = size;
    bi.bV5Planes = 1;
    bi.bV5BitCount = 32;
    bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask   = 0x00FF0000;
    bi.bV5GreenMask = 0x0000FF00;
    bi.bV5BlueMask  = 0x000000FF;
    bi.bV5AlphaMask = 0xFF000000;

    void* pBits = nullptr;
    HBITMAP hColorBmp = CreateDIBSection(hdcMem, (BITMAPINFO*)&bi, DIB_RGB_COLORS, &pBits, NULL, 0);
    HBITMAP hOldBmp = (HBITMAP)SelectObject(hdcMem, hColorBmp);

    DWORD* pixels = (DWORD*)pBits;
    for (int i = 0; i < size * size; i++) {
        pixels[i] = 0x00000000;
    }

    int margin = (size >= 32) ? 2 : 1;
    int r = (size >= 32) ? 4 : 2;

    HBRUSH hBodyBrush = CreateSolidBrush(RGB(22, 27, 38));
    HPEN hBorderPen = CreatePen(PS_SOLID, (size >= 32) ? 2 : 1, RGB(55, 65, 81));
    SelectObject(hdcMem, hBodyBrush);
    SelectObject(hdcMem, hBorderPen);
    RoundRect(hdcMem, margin, margin, size - margin, size - margin, r, r);
    DeleteObject(hBodyBrush);
    DeleteObject(hBorderPen);

    int dispTop = margin + ((size >= 32) ? 3 : 2);
    int dispBot = dispTop + ((size >= 32) ? 6 : 3);
    int dispLeft = margin + ((size >= 32) ? 3 : 2);
    int dispRight = size - margin - ((size >= 32) ? 3 : 2);

    HBRUSH hDispBrush = CreateSolidBrush(RGB(38, 45, 61));
    RECT rcDisp = { dispLeft, dispTop, dispRight, dispBot };
    FillRect(hdcMem, &rcDisp, hDispBrush);
    DeleteObject(hDispBrush);

    HBRUSH hTextBrush = CreateSolidBrush(RGB(16, 185, 129));
    RECT rcDispText = {
        dispRight - ((size >= 32) ? 10 : 5),
        dispTop + ((size >= 32) ? 2 : 1),
        dispRight - ((size >= 32) ? 2 : 1),
        dispBot - ((size >= 32) ? 2 : 1)
    };
    FillRect(hdcMem, &rcDispText, hTextBrush);
    DeleteObject(hTextBrush);

    int btnTop = dispBot + ((size >= 32) ? 3 : 1);
    int btnBot = size - margin - ((size >= 32) ? 3 : 2);
    int btnLeft = dispLeft;
    int btnRight = dispRight;

    if (size >= 32) {
        HBRUSH hBtnGray = CreateSolidBrush(RGB(51, 58, 74));
        HBRUSH hBtnGreen = CreateSolidBrush(RGB(16, 185, 129));

        RECT r1 = { btnLeft, btnTop, btnLeft + 5, btnTop + 4 };
        RECT r2 = { btnLeft + 7, btnTop, btnLeft + 12, btnTop + 4 };
        RECT r3 = { btnLeft + 14, btnTop, btnLeft + 19, btnTop + 4 };
        RECT r4 = { btnLeft + 21, btnTop, btnLeft + 26, btnTop + 4 };
        FillRect(hdcMem, &r1, hBtnGray); FillRect(hdcMem, &r2, hBtnGray);
        FillRect(hdcMem, &r3, hBtnGray); FillRect(hdcMem, &r4, hBtnGray);

        RECT r5 = { btnLeft, btnTop + 6, btnLeft + 5, btnTop + 10 };
        RECT r6 = { btnLeft + 7, btnTop + 6, btnLeft + 12, btnTop + 10 };
        RECT r7 = { btnLeft + 14, btnTop + 6, btnLeft + 19, btnTop + 10 };
        RECT r8 = { btnLeft + 21, btnTop + 6, btnLeft + 26, btnTop + 10 };
        FillRect(hdcMem, &r5, hBtnGray); FillRect(hdcMem, &r6, hBtnGray);
        FillRect(hdcMem, &r7, hBtnGray); FillRect(hdcMem, &r8, hBtnGray);

        RECT rcEq = { btnLeft, btnBot - 5, btnRight, btnBot };
        FillRect(hdcMem, &rcEq, hBtnGreen);

        DeleteObject(hBtnGray);
        DeleteObject(hBtnGreen);
    } else {
        HBRUSH hBtnGreen = CreateSolidBrush(RGB(16, 185, 129));
        HBRUSH hBtnGray = CreateSolidBrush(RGB(55, 65, 81));

        RECT r1 = { btnLeft, btnTop, btnLeft + 3, btnTop + 2 };
        RECT r2 = { btnLeft + 4, btnTop, btnLeft + 7, btnTop + 2 };
        RECT r3 = { btnLeft + 8, btnTop, btnLeft + 11, btnTop + 2 };
        FillRect(hdcMem, &r1, hBtnGray); FillRect(hdcMem, &r2, hBtnGray); FillRect(hdcMem, &r3, hBtnGray);

        RECT rcEq = { btnLeft, btnBot - 3, btnRight, btnBot };
        FillRect(hdcMem, &rcEq, hBtnGreen);

        DeleteObject(hBtnGreen);
        DeleteObject(hBtnGray);
    }

    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            int idx = y * size + x;
            COLORREF c = pixels[idx] & 0x00FFFFFF;
            if (c != 0) {
                pixels[idx] |= 0xFF000000;
            }
        }
    }

    HBITMAP hMonoBmp = CreateBitmap(size, size, 1, 1, NULL);

    ICONINFO ii = { 0 };
    ii.fIcon = TRUE;
    ii.hbmMask = hMonoBmp;
    ii.hbmColor = hColorBmp;

    HICON hIcon = CreateIconIndirect(&ii);

    SelectObject(hdcMem, hOldBmp);
    DeleteObject(hColorBmp);
    DeleteObject(hMonoBmp);
    DeleteDC(hdcMem);
    ReleaseDC(NULL, hdcScreen);

    return hIcon;
}

void UpdateFontsForSize(int width, int height) {
    if (hFontDisplay) DeleteObject(hFontDisplay);
    if (hFontBtn) DeleteObject(hFontBtn);

    int minDim = (std::min)(width, height);
    int displayFontSize = (std::max)(22, (std::min)(56, minDim / 9));
    int btnFontSize     = (std::max)(15, (std::min)(30, minDim / 15));

    hFontDisplay = CreateFontA(displayFontSize, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");

    hFontBtn = CreateFontA(btnFontSize, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");

    if (hDisplay) {
        SendMessage(hDisplay, WM_SETFONT, (WPARAM)hFontDisplay, TRUE);
        SendMessageA(hDisplay, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(14, 14));
    }

    for (int i = 0; i < BTN_COUNT; ++i) {
        if (g_buttons[i].hwnd) {
            SendMessage(g_buttons[i].hwnd, WM_SETFONT, (WPARAM)hFontBtn, TRUE);
        }
    }
}

void LayoutControls(int clientW, int clientH) {
    const int pad = (std::max)(12, clientW / 24);
    const int gap = (std::max)(8, (std::min)(clientW, clientH) / 50);
    const int cols = 4;
    const int rows = 5;

    int usableW = (std::max)(120, clientW - pad * 2);
    int usableH = (std::max)(200, clientH - pad * 2);

    int displayH = (std::max)(60, (std::min)(130, usableH / 5));
    int gridTop = pad + displayH + gap;
    int gridH = (std::max)(140, clientH - pad - gridTop);

    if (hDisplay) {
        MoveWindow(hDisplay, pad, pad, usableW, displayH, TRUE);
    }

    int cellW = (std::max)(36, (usableW - gap * (cols - 1)) / cols);
    int cellH = (std::max)(34, (gridH - gap * (rows - 1)) / rows);

    for (int i = 0; i < BTN_COUNT; ++i) {
        ButtonItem& b = g_buttons[i];
        int x = pad + b.col * (cellW + gap);
        int y = gridTop + b.row * (cellH + gap);
        int w = b.colSpan * cellW + (b.colSpan - 1) * gap;
        int h = b.rowSpan * cellH + (b.rowSpan - 1) * gap;

        if (b.hwnd) {
            MoveWindow(b.hwnd, x, y, w, h, TRUE);
        }
    }

    UpdateFontsForSize(clientW, clientH);
}

void DrawCustomButton(LPDRAWITEMSTRUCT dis) {
    ButtonItem* btn = nullptr;
    for (int i = 0; i < BTN_COUNT; ++i) {
        if (g_buttons[i].id == (int)dis->CtlID) {
            btn = &g_buttons[i];
            break;
        }
    }
    if (!btn) return;

    bool isPressed = (dis->itemState & ODS_SELECTED) != 0;
    bool isHovered = (hoveredBtnId == btn->id);

    COLORREF bg = isPressed || isHovered ? btn->bgHover : btn->bgNormal;

    HBRUSH hBrush = CreateSolidBrush(bg);
    FillRect(dis->hDC, &dis->rcItem, hBrush);
    DeleteObject(hBrush);

    HPEN hPen = CreatePen(PS_SOLID, 1, btn->borderColor);
    HGDIOBJ oldPen = SelectObject(dis->hDC, hPen);
    HGDIOBJ oldBrush = SelectObject(dis->hDC, GetStockObject(NULL_BRUSH));
    Rectangle(dis->hDC, dis->rcItem.left, dis->rcItem.top, dis->rcItem.right, dis->rcItem.bottom);
    SelectObject(dis->hDC, oldBrush);
    SelectObject(dis->hDC, oldPen);
    DeleteObject(hPen);

    SetBkMode(dis->hDC, TRANSPARENT);
    SetTextColor(dis->hDC, btn->fgColor);
    if (hFontBtn) SelectObject(dis->hDC, hFontBtn);

    RECT textRect = dis->rcItem;
    if (isPressed) {
        OffsetRect(&textRect, 1, 1);
    }
    DrawTextA(dis->hDC, btn->label, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE: {
            hDisplay = CreateWindowA("EDIT", "0",
                WS_CHILD | WS_VISIBLE | ES_RIGHT | ES_READONLY,
                20, 20, 320, 70, hwnd, (HMENU)ID_DISPLAY, NULL, NULL);

            for (int i = 0; i < BTN_COUNT; ++i) {
                g_buttons[i].hwnd = CreateWindowA("BUTTON", g_buttons[i].label,
                    WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                    0, 0, 60, 50, hwnd, (HMENU)(INT_PTR)g_buttons[i].id, NULL, NULL);
            }

            RECT rc;
            GetClientRect(hwnd, &rc);
            LayoutControls(rc.right - rc.left, rc.bottom - rc.top);
            return 0;
        }

        case WM_GETMINMAXINFO: {
            MINMAXINFO* mmi = (MINMAXINFO*)lParam;
            mmi->ptMinTrackSize.x = 300;
            mmi->ptMinTrackSize.y = 430;
            return 0;
        }

        case WM_SIZE: {
            int w = LOWORD(lParam);
            int h = HIWORD(lParam);
            if (w > 0 && h > 0) {
                LayoutControls(w, h);
            }
            return 0;
        }

        case WM_MOUSEMOVE: {
            if (!trackingMouse) {
                TRACKMOUSEEVENT tme = {};
                tme.cbSize = sizeof(tme);
                tme.dwFlags = TME_LEAVE;
                tme.hwndTrack = hwnd;
                TrackMouseEvent(&tme);
                trackingMouse = true;
            }

            POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
            ClientToScreen(hwnd, &pt);

            int newHover = -1;
            for (int i = 0; i < BTN_COUNT; ++i) {
                if (g_buttons[i].hwnd) {
                    RECT r;
                    GetWindowRect(g_buttons[i].hwnd, &r);
                    if (PtInRect(&r, pt)) {
                        newHover = g_buttons[i].id;
                        break;
                    }
                }
            }

            if (newHover != hoveredBtnId) {
                int oldHover = hoveredBtnId;
                hoveredBtnId = newHover;

                for (int i = 0; i < BTN_COUNT; ++i) {
                    if (g_buttons[i].id == oldHover || g_buttons[i].id == newHover) {
                        if (g_buttons[i].hwnd) {
                            InvalidateRect(g_buttons[i].hwnd, NULL, FALSE);
                        }
                    }
                }
            }
            return 0;
        }

        case WM_MOUSELEAVE: {
            trackingMouse = false;
            int oldHover = hoveredBtnId;
            hoveredBtnId = -1;
            for (int i = 0; i < BTN_COUNT; ++i) {
                if (g_buttons[i].id == oldHover && g_buttons[i].hwnd) {
                    InvalidateRect(g_buttons[i].hwnd, NULL, FALSE);
                }
            }
            return 0;
        }

        case WM_DRAWITEM: {
            DrawCustomButton((LPDRAWITEMSTRUCT)lParam);
            return TRUE;
        }

        case WM_CHAR:
            HandleKeyChar((char)wParam);
            return 0;

        case WM_CTLCOLORSTATIC: {
            HDC hdcStatic = (HDC)wParam;
            SetTextColor(hdcStatic, CLR_DISPLAY_TEXT);
            SetBkColor(hdcStatic, CLR_DISPLAY_BG);
            SetBkMode(hdcStatic, OPAQUE);
            return (INT_PTR)hBrushDisplayBg;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id >= ID_BTN_0 && id <= ID_BTN_9) {
                AppendDigitOrDot((char)('0' + (id - ID_BTN_0)));
            } else if (id == ID_BTN_DOT) {
                AppendDigitOrDot('.');
            } else if (id == ID_BTN_CLR) {
                ClearAll();
            } else if (id == ID_BTN_BKSP) {
                BackspaceInput();
            } else if (id == ID_BTN_ADD) {
                SetOperation('+');
            } else if (id == ID_BTN_SUB) {
                SetOperation('-');
            } else if (id == ID_BTN_MUL) {
                SetOperation('*');
            } else if (id == ID_BTN_DIV) {
                SetOperation('/');
            } else if (id == ID_BTN_EQ) {
                CalculateResult();
            }

            SetFocus(hwnd);
            return 0;
        }

        case WM_DESTROY:
            if (hFontDisplay) DeleteObject(hFontDisplay);
            if (hFontBtn) DeleteObject(hFontBtn);
            if (hCalcIconLarge) DestroyIcon(hCalcIconLarge);
            if (hCalcIconSmall) DestroyIcon(hCalcIconSmall);
            DeleteObject(hBrushMainBg);
            DeleteObject(hBrushDisplayBg);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const char CLASS_NAME[] = "ModernResizableCalcWindow";

    // توليد الأيقونات برمجياً (32x32 و 16x16)
    hCalcIconLarge = CreateCustomCalculatorIcon(32);
    hCalcIconSmall = CreateCustomCalculatorIcon(16);

    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = hBrushMainBg;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = hCalcIconLarge;    // أيقونة شريط المهام / Alt+Tab
    wc.hIconSm = hCalcIconSmall;  // أيقونة شريط العنوان (Title Bar)

    RegisterClassExA(&wc);

    HWND hwnd = CreateWindowExA(
        0, CLASS_NAME, "Calculator",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 380, 520,
        NULL, NULL, hInstance, NULL
    );

    if (hwnd == NULL) return 0;

    if (hCalcIconLarge) SendMessage(hwnd, WM_SETICON, ICON_BIG, (LPARAM)hCalcIconLarge);
    if (hCalcIconSmall) SendMessage(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)hCalcIconSmall);

    ShowWindow(hwnd, nCmdShow);
    SetFocus(hwnd);

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}