#include "uiatree.h"
#include <psapi.h>
#include <algorithm>  // 包含 std::sort
#include <iostream>

IUIAutomation* UIATree::InitializeUIAutomation()
{
    IUIAutomation* automation = nullptr;
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED); // Fix: Qt 程序是使用这个，单线程单元，适用于 UI 驱动的应用（例如 GUI 应用程序）； 使用 COINIT_MULTITHREADED 会崩溃
    if (FAILED(hr)) {
        std::wcout << L"初始化 COM 失败。" << std::endl;
        return nullptr;
    }
    hr = CoCreateInstance(CLSID_CUIAutomation, NULL, CLSCTX_INPROC_SERVER, IID_IUIAutomation, (void**)&automation);
    if (FAILED(hr) || !automation) {
        std::wcout << L"创建 UIAutomation 实例失败。" << std::endl;
        CoUninitialize();
        return nullptr;
    }
    return automation;
}

std::wstring UIATree::GetWindowTitle(HWND hWnd)
{
    const int maxTitleLength = 256;
    wchar_t title[maxTitleLength];
    GetWindowTextW(hWnd, title, maxTitleLength);
    return std::wstring(title);
}

void UIATree::PrintElementDetails(IUIAutomationElement* element)
{
    if (!element) return;

    // 获取控件类型
    CONTROLTYPEID controlType;
    element->get_CurrentControlType(&controlType);

    // 获取控件的边界矩形
    RECT rect;
    element->get_CurrentBoundingRectangle(&rect);

    // 打印详细信息：控件类型和边界矩形
    RectNode node;
    getElementInfo(node, nullptr, rect);
    node.controlType = controlType;
    if (node.rect.width > 0 && node.rect.height > 0) m_vec.push_back(node);

    // static int i = 1;
    // std::wcout << L"[" << i++ << L"] 控件类型: " << controlType
    //            << L", 控件边界矩形: (" << rect.left << L", "
    //            << rect.top << L", " << rect.right - rect.left << L" * "
    //            << rect.bottom - rect.top << L")" << std::endl;
}

// 递归打印元素的子元素，只有当元素的矩形包含当前点时才进行处理
void UIATree::PrintChildElements(IUIAutomation *automation, IUIAutomationElement *element, const POINT &pt)
{
    if (!automation || !element) return;

    // 创建树遍历器
    IUIAutomationTreeWalker* treeWalker = nullptr;
    automation->get_ControlViewWalker(&treeWalker);

    if (treeWalker) {
        IUIAutomationElement* child = nullptr;
        treeWalker->GetFirstChildElement(element, &child);

        while (child) {
            // 获取当前子元素的边界矩形
            RECT boundingRect;
            HRESULT hr = child->get_CurrentBoundingRectangle(&boundingRect);
            if (SUCCEEDED(hr)) {
                // 检查点是否在元素的矩形内
                if (pt.x >= boundingRect.left && pt.x <= boundingRect.right &&
                    pt.y >= boundingRect.top && pt.y <= boundingRect.bottom) {
                    // 点在当前子元素的矩形内，打印元素详情
                    PrintElementDetails(child);

                    // 递归打印当前子元素的子元素
                    PrintChildElements(automation, child, pt);
                }
            }

            // 获取下一个兄弟元素
            IUIAutomationElement* next = nullptr;
            treeWalker->GetNextSiblingElement(child, &next);
            child->Release();
            child = next;
        }
        treeWalker->Release();
    }
}

void UIATree::PrintWindowDetails(IUIAutomation* automation, HWND hWnd, const POINT& pt)
{
    if (!hWnd) return;

    // 获取窗口边界矩形
    RECT rect;
    DwmGetWindowAttribute(hWnd, DWMWA_EXTENDED_FRAME_BOUNDS, &rect, sizeof(RECT));
    RectNode node;
    getElementInfo(node, hWnd, rect);
    if (node.rect.width > 0 && node.rect.height > 0) m_vec.push_back(node);

    WINDOWPLACEMENT wp;
    wp.length = sizeof(WINDOWPLACEMENT);
    GetWindowPlacement(hWnd, &wp);
    bool isHideOrMinSize = wp.showCmd == SW_HIDE || wp.showCmd == SW_SHOWMINIMIZED || wp.showCmd == SW_MINIMIZE || wp.showCmd == SW_SHOWMINNOACTIVE || wp.showCmd == SW_FORCEMINIMIZE;
    if (isHideOrMinSize || !IsWindowVisible(hWnd) || IsIconic(hWnd))  // 过滤，增加遍历里的速度
        return;

    // 从窗口句柄获取根元素
    IUIAutomationElement* rootElement = nullptr;
    HRESULT hr = automation->ElementFromHandle(hWnd, &rootElement);
    if (FAILED(hr) || !rootElement) {
        // std::wcout << L"无法从窗口句柄获取 UI 元素。" << std::endl;
        return;
    }

    // 打印子元素信息
    PrintChildElements(automation, rootElement, pt);
    rootElement->Release();
}

void UIATree::TrackCursorAndPrintWindowDetails(HWND hWndFilter) {
    if (!m_automation) return;
    static POINT prevPt = { 0 };  // 存储先前的光标位置
    POINT pt;
    GetCursorPos(&pt);
    HWND hWnd = WindowFromPoint(pt);  // 从光标位置获取窗口句柄
    HWND desktopHWnd = GetDesktopWindow();  // 获取桌面窗口句柄

    if (prevPt.x != pt.x || prevPt.y != pt.y) {   // 检查光标位置是否改变
        prevPt = pt;

        // 遍历窗口句柄，找到肉眼可见的窗口
        while (hWnd != nullptr) {

            if (hWnd == hWndFilter || !IsWindowVisible(hWnd) || IsIconic(hWnd)
                || filterSpecialWindows(hWnd)) {
                // 跳过窗口，原因: 过滤/不可见/最小化/特殊需过滤
            } else {
                // 获取窗口矩形并检查光标是否在当前窗口的区域内
                RECT rt;
                if (GetWindowRect(hWnd, &rt) && PtInRect(&rt, pt)) {
                    // 确保窗口有可绘制区域
                    RECT clipRect;
                    if (GetClipCursor(&clipRect) && !IsRectEmpty(&rt)) {
                        break;  // 找到有效窗口，跳出循环
                    }
                }
            }

            // 查找下一个窗口
            hWnd = GetNextWindow(hWnd, GW_HWNDNEXT);
        }

        // 如果没有找到符合要求的窗口，则选择桌面窗口
        if (!hWnd) {
            hWnd = desktopHWnd;
            // std::wcout << L"没有找到可见窗口，选择桌面窗口: " << hWnd << std::endl;
        }

        // 清除 UIATree 的 m_vec 并打印窗口详细信息
        m_vec.clear();
        PrintWindowDetails(m_automation, hWnd, pt);
    }

    sortRectanglesContainingPoint(pt);
}

bool UIATree::filterSpecialWindows(HWND hWnd)
{
    // [特例1] systemsettings.exe 即 Windows 10 22H2 的 "设置"窗口; 其处于最小化时候，遍历窗口函数可以捕捉到这个实际不可见的窗口，在屏幕左上角区域
    // 可以通过 Spy 软件来捕捉和确认， 左上的"显示系统活动窗口 - 任务栏窗口 - 找名字为 ApplicationFrameWindow （hide状态） 或 Windows.UI.Core.CoreWindow（显示状态） 的项", 通过底部的句柄箭头跳转即可查看详情
    // 获取窗口的类名
    wchar_t className[MAX_PATH] = L"";
    GetClassName(hWnd, className, MAX_PATH);
    std::wstring str = className;
    bool bClassName = (str == L"Windows.UI.Core.CoreWindow");
    const bool& isSystemsettings = isTaskbarWindow(hWnd) && bClassName;

    // [特例2] ApplicationFrameHost.exe, 会出现在屏幕的左下角
    DWORD ntPocessId;
    GetWindowThreadProcessId(hWnd, &ntPocessId);
    std::wstring procPath = windowPathFromProcessID(ntPocessId);
    std::wstring exeName = windowExeName(procPath);

    std::wstring windowTitle = GetWindowTitle(hWnd);
    // std::wcout << L"窗口标题: " << windowTitle << std::endl;

    WINDOWPLACEMENT wp;
    wp.length = sizeof(WINDOWPLACEMENT);
    GetWindowPlacement(hWnd, &wp);
    bool isHideOrMinSize = wp.showCmd == SW_HIDE || wp.showCmd == SW_SHOWMINIMIZED || wp.showCmd == SW_MINIMIZE || wp.showCmd == SW_SHOWMINNOACTIVE || wp.showCmd == SW_FORCEMINIMIZE;

    return isSystemsettings || isHideOrMinSize;
}

bool UIATree::contains(const XRECT &rect, const POINT &pt)
{
    return pt.x >= rect.left && pt.x <= rect.right && pt.y >= rect.top && pt.y <= rect.bottom;
}

int UIATree::area(const XRECT &rect)
{
    return (rect.right - rect.left) * (rect.bottom - rect.top);
}

void UIATree::sortRectanglesContainingPoint(const POINT &pt)
{
    // 清空 m_vecSort
    UIATree::m_vecSort.clear();

    // 1. 筛选包含点 pt 的矩形
    for (const auto& node : m_vec) {
        if (contains(node.rect, pt))
            m_vecSort.push_back(node);
    }

    // 2. 按照面积从大到小排序
    std::sort(m_vecSort.begin(), m_vecSort.end(), [this](const RectNode& a, const RectNode& b) {
        return area(a.rect) > area(b.rect);
    });
}

void UIATree::getElementInfo(RectNode &node, const HWND &hWnd, const RECT &rect)
{
    node.rect.left = rect.left;
    node.rect.top = rect.top;
    node.rect.right = rect.right;
    node.rect.bottom = rect.bottom;
    node.rect.width = rect.right - rect.left;
    node.rect.height = rect.bottom - rect.top;

    if (!hWnd) return;
    wchar_t className[MAX_PATH] = L"";
    GetClassName(hWnd, className, MAX_PATH);
    node.className = className;

    DWORD ntPocessId;
    GetWindowThreadProcessId(hWnd, &ntPocessId);
    node.ntPocessId = ntPocessId;
    node.procPath = windowPathFromProcessID(ntPocessId);
    node.exeName  = windowExeName(node.procPath);
    node.title = GetWindowTitle(hWnd);
}

std::vector<RectNode> UIATree::vecSort() const
{
    return m_vecSort;
}

std::vector<RectNode> UIATree::vec() const
{
    return m_vec;
}

bool UIATree::isTaskbarWindow(HWND hWnd)
{
    LONG_PTR style = GetWindowLongPtr(hWnd, GWL_EXSTYLE);
    return !(style & WS_EX_APPWINDOW);
}

std::wstring UIATree::windowPathFromProcessID(DWORD processId)
{
#if 0
    // 获取形式: [\Device\HarddiskVolume3\Qt\Tools\QtCreator\bin\qtcreator.exe]
    // wchar_t path[MAX_PATH] = L"";
    // HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, false, processId);
    // GetProcessImageFileName(hProc, path, MAX_PATH);
    // CloseHandle(hProc);
    // return std::wstring(path);
#else
    // 获取形式: C:\Qt\Tools\QtCreator\bin\qtcreator.exe
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
    if (hProcess != NULL) {
        wchar_t exePath[MAX_PATH];
        DWORD bufferSize = MAX_PATH;

        if (GetModuleFileNameExW(hProcess, NULL, exePath, bufferSize) != 0) {
            CloseHandle(hProcess);
            return std::wstring(exePath);
        }
        CloseHandle(hProcess);
    }
    return L"";

#endif
}

std::wstring UIATree::windowExeName(std::wstring path)
{
    auto pos = path.rfind(L'/');
    if (pos == -1) pos = path.rfind(L'\\');
    if (pos == -1) return L"";

    return path.substr(pos + 1);
}

UIATree::UIATree()
    : m_automation(nullptr)
{
    // 步骤 1：初始化 UI Automation
    m_vec.clear();
    m_vecSort.clear();
    m_automation = InitializeUIAutomation();
}

UIATree::~UIATree()
{
    m_vec.clear();
    m_vecSort.clear();
    if (m_automation) m_automation->Release();
    CoUninitialize();
}
