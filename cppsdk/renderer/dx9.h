#pragma once

#include <Windows.h>

#include <dxsdk-d3dx/d3dx9.h>

namespace cppsdk::renderer {
class Dx9 {
  public:
    Dx9(HWND hwnd) {
        object = Direct3DCreate9(D3D_SDK_VERSION);
    }

  private:
    IDirect3D9* object;
    IDirect3DDevice9* device;
    D3DPRESENT_PARAMETERS params {};

    int width {};
    int height {};
};
} // namespace cppsdk::renderer
