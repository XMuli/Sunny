#include "ntscrollwin.h"

// NtScrollWin::NtScrollWin() {}

bool IsScrolledToBottomWithUIAutomation(HWND hWnd)
{
    IUIAutomation* automation = nullptr;
    IUIAutomationElement* rootElement = nullptr;
    IUIAutomationScrollPattern* scrollPattern = nullptr;

    // 初始化 UI Automation
    if (FAILED(CoInitializeEx(NULL, COINIT_MULTITHREADED))) {
        return false;
    }

    HRESULT hr = CoCreateInstance(CLSID_CUIAutomation, NULL, CLSCTX_INPROC_SERVER, IID_IUIAutomation, (void**)&automation);
    if (FAILED(hr) || !automation) {
        CoUninitialize();
        return false;
    }

    // 从窗口句柄获取 UI Automation 元素
    hr = automation->ElementFromHandle(hWnd, &rootElement);
    if (FAILED(hr) || !rootElement) {
        automation->Release();
        CoUninitialize();
        return false;
    }

    // 查找滚动模式（ScrollPattern）
    hr = rootElement->GetCurrentPatternAs(UIA_ScrollPatternId, IID_PPV_ARGS(&scrollPattern));
    if (SUCCEEDED(hr) && scrollPattern) {
        double verticalPercent = 0;
        scrollPattern->get_CurrentVerticalScrollPercent(&verticalPercent);

        // 判断滚动条是否已经到达底部
        if (verticalPercent >= 100.0) {  // 100% 表示已经到达底部
            scrollPattern->Release();
            rootElement->Release();
            automation->Release();
            CoUninitialize();
            return true;
        }

        scrollPattern->Release();
    }

    rootElement->Release();
    automation->Release();
    CoUninitialize();
    return false;
}

bool IsScrolledToBottom(HWND hWnd)
{
    SCROLLINFO si = {0};
    si.cbSize = sizeof(SCROLLINFO);
    si.fMask = SIF_ALL;

    // 获取垂直滚动条信息
    if (GetScrollInfo(hWnd, SB_VERT, &si)) {
        int nMaxPos = si.nMax;
        int nPageSize = si.nPage;
        int nCurrentPos = si.nPos;

        // 如果当前滚动位置加上可视区域大小大于或等于最大滚动位置
        if ((nCurrentPos + nPageSize) >= nMaxPos) {
            return true;  // 垂直滚动到底部
        }
    }

    return false; // 没有滚动到底部
}

void SimulateMouseWheelDown(HWND hWnd)
{
    // 先激活窗口
    SetForegroundWindow(hWnd);

    // 滚动量，正值表示向上滚动，负值表示向下滚动
    int wheel  = 120;

    // 创建一个MOUSEEVENTF_WHEEL事件的参数
    INPUT input = {0};
    input.type = INPUT_MOUSE;
    input.mi.dx = 0; // X位置
    input.mi.dy = 0; // Y位置
    input.mi.mouseData = wheel * -1; // 向下滚动
    input.mi.dwFlags = MOUSEEVENTF_WHEEL;
    input.mi.time = 0;
    input.mi.dwExtraInfo = 0;

    // 发送事件
    SendInput(1, &input, sizeof(INPUT));
}

