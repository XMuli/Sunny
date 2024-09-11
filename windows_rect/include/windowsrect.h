#ifndef WINDOWSRECT_H
#define WINDOWSRECT_H
#include <vector>
#include "windowsrect_global.h"

extern "C" WINDOWSRECT_EXPORT bool enumWindowsRect(std::vector<RectNode>& rectNodes, const CrossHwnd &crossHwnd);

extern "C" WINDOWSRECT_EXPORT bool uiaTree(std::vector<RectNode>& rectNodes, const CrossHwnd &crossHwnd);

#endif // WINDOWSRECT_H
