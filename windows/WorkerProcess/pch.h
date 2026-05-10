#pragma once
#include <windows.h>
#include <unknwn.h>
#include <restrictederrorinfo.h>
#include <hstring.h>

#undef GetCurrentTime

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.Ocr.h>
#include <wil/cppwinrt_helpers.h>
#include <wil/result.h>

#include <string>
#include <string_view>
#include <span>
#include <vector>
#include <array>
#include <atomic>
#include <thread>
#include <functional>
#include <codecvt>
#include <locale>
