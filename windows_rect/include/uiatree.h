#ifndef UIATREE_H
#define UIATREE_H

#include <windows.h>           // Windows API 必需的头文件
#include <oleacc.h>            // 用于 UI Automation
#include <UIAutomationCore.h>  // UI Automation 核心
#include <UIAutomation.h>      // UI Automation 顶层头文件
#include <dwmapi.h>
#include <string>
#include <vector>
#include "windowsrect_global.h"

#pragma comment(lib, "dwmapi.lib")


class UIATree
{
public:
    void TrackCursorAndPrintWindowDetails(HWND hWndFilter);                              // 总的调用上面函数
    UIATree();
    ~UIATree();
    std::vector<RectNode> vec() const;
    std::vector<RectNode> vecSort() const;

private:
    IUIAutomation* InitializeUIAutomation();                                             // 初始化 UI Automation
    std::wstring GetWindowTitle(HWND hWnd);                                              // 获取窗口标题栏内容
    void PrintElementDetails(IUIAutomationElement* element);                             // 打印元素的详细信息
    void PrintChildElements(IUIAutomation* automation, IUIAutomationElement* element, const POINT& pt); // 递归打印元素的子元素
    void PrintWindowDetails(IUIAutomation* automation, HWND hWnd, const POINT& pt);                       // 打印窗口的详细信息

    // 部分需要过滤的
    std::wstring windowExeName(std::wstring path);
    std::wstring windowPathFromProcessID(DWORD processId);
    bool isTaskbarWindow(HWND hWnd);
    bool filterSpecialWindows(HWND hWnd);  // [特例] 屏蔽 systemsettings.exe 即 Windows 10 22H2 的 "设置"窗口最小化时候

    bool contains(const XRECT& rect, const POINT& pt);
    int area(const XRECT& rect);   // 计算矩形面积
    void sortRectanglesContainingPoint(const POINT& pt);  // 将 m_vec 里面数据择取出来，由大到小排序
    void getElementInfo(RectNode& node, const HWND& hWnd, const RECT& rect);

private:
    IUIAutomation* m_automation;
    std::vector<RectNode> m_vec;
    std::vector<RectNode> m_vecSort;
};
#endif // UIATREE_H
