#pragma once

// MFC 工程所需的基础头文件。业务核心不引用本文件，因此仍可独立测试。
#define VC_EXTRALEAN

// Windows.h 默认会定义 min/max 宏，导致 std::min/std::max/std::clamp
// 在 MSVC 中被错误展开。必须在包含任何 MFC/Windows 头文件之前禁用它们。
#ifndef NOMINMAX
#define NOMINMAX
#endif

#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef UNICODE
#define UNICODE
#endif

#include "targetver.h"
#include <afxwin.h>
#include <afxext.h>
#include <afxcmn.h>
#include <afxdlgs.h>
#include <afxdialogex.h>

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
