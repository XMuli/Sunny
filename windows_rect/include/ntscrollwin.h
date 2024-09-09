#ifndef NTSCROLLWIN_H
#define NTSCROLLWIN_H

// # # 添加 Windows SDK 目录
// # include_directories("C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/um")
// # link_directories("C:/Program Files (x86)/Windows Kits/10/Lib/10.0.22621.0/um/x64")

#include <windows.h>           // Windows API 必需的头文件
#include <oleacc.h>            // 用于 UI Automation
#include <UIAutomationCore.h>  // UI Automation 核心
#include <UIAutomation.h>      // UI Automation 顶层头文件
#include <fileapi.h>
#include "windowsrect_global.h"

// 检查窗口是否滚动到底部
extern "C" WINDOWSRECT_EXPORT bool IsScrolledToBottomWithUIAutomation(HWND hWnd);

extern "C" WINDOWSRECT_EXPORT bool IsScrolledToBottom(HWND hWnd);

extern "C" WINDOWSRECT_EXPORT void SimulateMouseWheelDown(HWND hWnd);

// class NtScrollWin
// {
// public:
//     NtScrollWin();
// };



#endif // NTSCROLLWIN_H
