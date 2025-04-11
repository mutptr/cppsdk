#pragma once

#include <Windows.h>

#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

namespace cppsdk::overlay {
struct Overlay {
    HWND handle;

    Overlay(HWND hwnd) : handle {hwnd} {}

    void transparent() const {
        MARGINS margins {-1};
        DwmExtendFrameIntoClientArea(handle, &margins);
    }
};
} // namespace cppsdk::overlay
