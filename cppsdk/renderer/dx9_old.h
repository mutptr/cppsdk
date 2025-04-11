#pragma once

#include <Windows.h>
#include <cmath>
#include <cstdint>
#include <list>
#include <string>
#include <vector>

#include <dxsdk-d3dx/d3dx9.h>
#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "d3dx9.lib")

struct d3d9_font_params {
    int height;
    uint32_t width;
    uint32_t weight;
    uint32_t mip_levels;
    bool italic;
    uint32_t charset;
    uint32_t output_precision;
    uint32_t quality;
    uint32_t pitch_and_family;
    std::wstring facename;
};

class d3d9_font {
  public:
    d3d9_font(IDirect3DDevice9* device, const d3d9_font_params& params) {
        D3DXCreateFontW(
            device,
            params.height,
            params.width,
            params.weight,
            params.mip_levels,
            params.italic,
            params.charset,
            params.output_precision,
            params.quality,
            params.pitch_and_family,
            params.facename.c_str(),
            &font_
        );
    }

    ~d3d9_font() {
        if (font_) {
            font_->Release();
        }
    }

    operator bool() const {
        return font_;
    }

    bool operator==(std::nullptr_t) const {
        return font_ == nullptr;
    }

    bool operator!=(std::nullptr_t) const {
        return font_ != nullptr;
    }

    ID3DXFont* operator->() const {
        return font_;
    }

    ID3DXFont* operator*() const {
        return font_;
    }

    void draw_string(
        std::string_view string,
        float x,
        float y,
        D3DCOLOR color,
        uint32_t format = DT_CENTER | DT_NOCLIP
    ) const {
        RECT font_position = {(int)x, (int)y, (int)x, (int)y};
        font_->DrawTextA(nullptr, string.data(), -1, &font_position, format, color);
    }

    void draw_shadow_string(
        std::string_view string,
        float x,
        float y,
        D3DCOLOR color,
        uint32_t format = DT_CENTER | DT_NOCLIP
    ) const {
        int _x = (int)x;
        int _y = (int)y;

        std::vector<RECT> shadow_fonts = {
            {_x - 1, _y - 1, _x - 1, _y - 1},
            {_x + 1, _y - 1, _x + 1, _y - 1},
            {_x - 1, _y + 1, _x - 1, _y + 1},
            {_x + 1, _y + 1, _x + 1, _y + 1}
        };
        byte alpha = (color >> 24) & 0xFF;
        for (auto& shadow_font : shadow_fonts) {
            font_->DrawTextA(
                nullptr,
                string.data(),
                -1,
                &shadow_font,
                format,
                D3DCOLOR_ARGB(alpha, 1, 1, 1)
            );
        }

        RECT font_position = {_x, _y, _x, _y};
        font_->DrawTextA(nullptr, string.data(), -1, &font_position, format, color);
    }

  private:
    ID3DXFont* font_ = nullptr;
};

class d3d9_line {
  public:
    d3d9_line(IDirect3DDevice9* device) {
        D3DXCreateLine(device, &line_);
    }

    ~d3d9_line() {
        if (line_) {
            line_->Release();
        }
    }

    operator bool() const {
        return line_;
    }

    bool operator==(std::nullptr_t) const {
        return line_ == nullptr;
    }

    bool operator!=(std::nullptr_t) const {
        return line_ != nullptr;
    }

    ID3DXLine* operator->() const {
        return line_;
    }

    ID3DXLine* operator*() const {
        return line_;
    }

    void draw_line(int x, int y, int xx, int yy, D3DCOLOR color, int thickness = 1) const {
        D3DXVECTOR2 points[2] = {{(float)x, (float)y}, {(float)xx, (float)yy}};

        line_->SetWidth((float)thickness);
        line_->Begin();
        line_->Draw(points, 2, color);
        line_->End();
    }

    void
    draw_line(float x, float y, float xx, float yy, D3DCOLOR color, float thickness = 1.0f) const {
        draw_line((int)x, (int)y, (int)xx, (int)yy, color, (int)thickness);
    }

    void fill_rgb(int x, int y, int w, int h, D3DCOLOR color) const {
        D3DXVECTOR2 points[2] = {
            {(float)(x + w / 2), (float)y},
            {(float)(x + w / 2), (float)(y + h)}
        };

        bool antialiased = line_->GetAntialias();
        line_->SetAntialias(false);
        line_->SetWidth((float)w);
        line_->Begin();
        line_->Draw(points, 2, color);
        line_->End();
        line_->SetAntialias(antialiased);
    }

    void fill_rgb(float x, float y, float w, float h, D3DCOLOR color) const {
        fill_rgb((int)x, (int)y, (int)w, (int)h, color);
    }

    void draw_box(int x, int y, int w, int h, D3DCOLOR color, int thickness = 1) const {
        w -= thickness;
        h -= thickness;
        D3DXVECTOR2 points[5] = {
            {(float)x, (float)y},
            {(float)(x + w), (float)y},
            {(float)(x + w), (float)(y + h)},
            {(float)x, (float)(y + h)},
            {(float)x, (float)y}
        };

        bool antialiased = line_->GetAntialias();
        line_->SetAntialias(false);
        line_->SetWidth((float)thickness);
        line_->Begin();
        line_->Draw(points, 5, color);
        line_->End();
        line_->SetAntialias(antialiased);
    }

    void
    draw_box(float x, float y, float w, float h, D3DCOLOR color, float thickness = 1.0f) const {
        draw_box((int)x, (int)y, (int)w, (int)h, color, (int)thickness);
    }

    void draw_corner_box(int x, int y, int w, int h, D3DCOLOR color) const {
        int line_w = w / 5;
        int line_h = h / 5;
        int line_t = 1;
        w -= line_t;
        h -= line_t;

        bool antialiased = line_->GetAntialias();
        line_->SetAntialias(false);

        //outline
        D3DCOLOR black = D3DCOLOR_XRGB(1, 1, 1);
        draw_line(x - line_t, y - line_t, x + line_w, y - line_t, black, line_t); //top left
        draw_line(x - line_t, y - line_t, x - line_t, y + line_h, black, line_t);

        draw_line(
            x + w + line_t,
            y - line_t,
            x + w - line_w,
            y - line_t,
            black,
            line_t
        ); //top right
        draw_line(x + w + line_t, y - line_t, x + w + line_t, y + line_h, black, line_t);

        draw_line(x - line_t, y + h + line_t, x + line_w, y + h + line_t, black, line_t); //bot left
        draw_line(x - line_t, y + h + line_t, x - line_t, y + h - line_h, black, line_t);

        draw_line(
            x + w + line_t,
            y + h + line_t,
            x + w - line_w,
            y + h + line_t,
            black,
            line_t
        ); //bot right
        draw_line(x + w + line_t, y + h + line_t, x + w + line_t, y + h - line_h, black, line_t);

        //inline
        draw_line(x, y, x + line_w, y, color, line_t); //top left
        draw_line(x, y, x, y + line_h, color, line_t);

        draw_line(x + w, y, x + w - line_w, y, color, line_t); //top right
        draw_line(x + w, y, x + w, y + line_h, color, line_t);

        draw_line(x, y + h, x + line_w, y + h, color, line_t); //bot left
        draw_line(x, y + h, x, y + h - line_h, color, line_t);

        draw_line(x + w, y + h, x + w - line_w, y + h, color, line_t); //bot right
        draw_line(x + w, y + h, x + w, y + h - line_h, color, line_t);

        line_->SetAntialias(antialiased);
    }

    void draw_corner_box(float x, float y, float w, float h, D3DCOLOR color) const {
        draw_corner_box((int)x, (int)y, (int)w, (int)h, color);
    }

    void draw_hpbar(float hp, float max_hp, int x, int y, int width) const {
        int hp_width = (int)((float)width * (hp / max_hp));
        if (!hp_width) {
            hp_width = 1;
        }
        const int hp_height = 5;
        draw_box(x - 1, y - 1, width + 2, hp_height + 2, D3DCOLOR_XRGB(1, 1, 1), 1);
        fill_rgb(x, y, width, hp_height, D3DCOLOR_XRGB(255, 0, 0));
        fill_rgb(x, y, hp_width, hp_height, D3DCOLOR_XRGB(0, 255, 0));
    }

    void draw_hpbar(float hp, float max_hp, float x, float y, float width) const {
        draw_hpbar(hp, max_hp, (int)x, (int)y, (int)width);
    }

    void draw_hpbar2(float hp, float x, float y, float distance, D3DCOLOR color) const {
        float hp_bar_height = std::min(std::max(2.0f, 100.0f / distance), 10.0f);
        float hp_bar_width =
            std::min(std::max(30.0f, 70.0f / std::max(distance / 15.0f, 0.2f)), 150.0f);
        float hp_bar_pos_y = y - hp_bar_height - 3.0f;

        bool antialiased = line_->GetAntialias();
        line_->SetAntialias(false);

        draw_line(
            (x - hp_bar_width / 2.0f),
            hp_bar_pos_y,
            (x + hp_bar_width / 2.0f + 1.0f),
            hp_bar_pos_y,
            D3DCOLOR_XRGB(0, 0, 0)
        );
        draw_line(
            (x - hp_bar_width / 2.0f),
            hp_bar_pos_y + 1.0f,
            (x + hp_bar_width / 2.0f + 1.0f),
            hp_bar_pos_y + 1.0f,
            D3DCOLOR_XRGB(0, 0, 0)
        );
        draw_line(
            (x - hp_bar_width / 2.0f),
            hp_bar_pos_y - 1.0f,
            (x + hp_bar_width / 2.0f + 1.0f),
            hp_bar_pos_y - 1.0f,
            D3DCOLOR_XRGB(0, 0, 0)
        );

        draw_line(
            (x - hp_bar_width / 2.0f + 1.0f),
            hp_bar_pos_y,
            (float)(x - hp_bar_width / 2.0f + (hp_bar_width * hp / 100.0f)),
            hp_bar_pos_y,
            color
        );
        line_->SetAntialias(antialiased);
    }

    void draw_circle(float x, float y, float radius, D3DCOLOR color) const {
        D3DXVECTOR2 lines[128] {};
        float step = (float)M_PI * 2.0f / 20; //sides
        int count = 0;
        for (float a = 0; a < (float)M_PI * 2.0f; a += step) {
            float X1 = radius * cosf(a) + x;
            float Y1 = radius * sinf(a) + y;
            float X2 = radius * cosf(a + step) + x;
            float Y2 = radius * sinf(a + step) + y;
            lines[count].x = X1;
            lines[count].y = Y1;
            lines[count + 1].x = X2;
            lines[count + 1].y = Y2;
            count += 2;
        }
        line_->Begin();
        line_->Draw(lines, count, color);
        line_->End();
    }

  private:
    ID3DXLine* line_ = nullptr;
};

class d3d9 {
  public:
    d3d9(HWND hwnd) {
        object_ = Direct3DCreate9(D3D_SDK_VERSION);

        params_.Windowed = TRUE;
        params_.SwapEffect = D3DSWAPEFFECT_DISCARD;
        params_.hDeviceWindow = hwnd;
        params_.BackBufferFormat = D3DFMT_A8R8G8B8;
        params_.EnableAutoDepthStencil = TRUE;
        params_.AutoDepthStencilFormat = D3DFMT_D16;
        params_.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
        //params_.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
        params_.BackBufferWidth = width_;
        params_.BackBufferHeight = height_;

        object_->CreateDevice(
            D3DADAPTER_DEFAULT,
            D3DDEVTYPE_HAL,
            hwnd,
            D3DCREATE_HARDWARE_VERTEXPROCESSING,
            &params_,
            &device_
        );

        //D3DXCreateSprite(device_, &sprite_);
    }

    ~d3d9() {
        //if (sprite_) sprite_->Release();
        if (device_) {
            device_->Release();
        }
        if (object_) {
            object_->Release();
        }
    }

    operator bool() const {
        return device_;
    }

    bool operator==(std::nullptr_t) const {
        return device_ == nullptr;
    }

    bool operator!=(std::nullptr_t) const {
        return device_ != nullptr;
    }

    IDirect3DDevice9* operator->() const {
        return device_;
    }

    IDirect3DDevice9* operator*() const {
        return device_;
    }

    int width() const {
        return width_;
    }

    int height() const {
        return height_;
    }

    void reset() {
        for (auto& line : lines_) {
            line->OnLostDevice();
        }
        for (auto& font : fonts_) {
            font->OnLostDevice();
        }
        //sprite_->OnLostDevice();

        device_->Reset(&params_);

        for (auto& line : lines_) {
            line->OnResetDevice();
            line->GetDevice(&device_);
        }
        for (auto& font : fonts_) {
            font->OnResetDevice();
            font->GetDevice(&device_);
        }
        //sprite_->OnResetDevice();
        //sprite_->GetDevice(&device_);
    }

    void reset(int width, int height) {
        if (this->width_ != width || this->height_ != height) {
            this->width_ = width;
            this->height_ = height;

            params_.BackBufferWidth = width;
            params_.BackBufferHeight = height;

            reset();
        }
    }

    void reset(HWND target) {
        RECT r = {};
        GetClientRect(target, &r);
        reset(r.right, r.bottom);
    }

    d3d9_line& create_line() {
        return lines_.emplace_back(device_);
    }

    d3d9_font& create_font(const d3d9_font_params& params) {
        return fonts_.emplace_back(device_, params);
    }

    /*void draw_health_bar(float health, float x, float y, float height_size) const {
		if ((x > 0.0f && x < width) && (y > 0.0f && y < height)) {
			float boxes = ceil(health / 10.0f);
			float start_x = x - 7 - height_size / 4.0f; float start_y = y - 1;
			float height = height_size / 10.0f;
			int red = (int)(255 - (health * 2.55f));
			int green = (int)(health * 2.55f);
			D3DCOLOR health_color = D3DCOLOR_XRGB(red, green, 10);

			fill_rgb(start_x, start_y, 2, height_size, D3DCOLOR_ARGB(125, 80, 80, 80));
			fill_rgb(start_x, start_y, 2, height * boxes, health_color);
		}
	}*/
    /*void draw_texture(IDirect3DTexture9* texture, float x, float y) const {
		D3DXVECTOR3 point = { x, y, 0.0f };
		sprite_->Begin(D3DXSPRITE_ALPHABLEND);
		sprite_->Draw(texture, nullptr, nullptr, &point, 0xFFFFFFFF);
		sprite_->End();
	}*/
    HRESULT begin_draw() {
        device_->Clear(0, 0, D3DCLEAR_TARGET, 0, 1.0f, 0);
        return device_->BeginScene();
    }

    HRESULT end_draw() {
        device_->EndScene();
        return device_->Present(0, 0, 0, 0);
    }

  private:
    IDirect3D9* object_ = nullptr;
    IDirect3DDevice9* device_ = nullptr;
    D3DPRESENT_PARAMETERS params_ = {};
    //ID3DXSprite* sprite_ = nullptr;

    std::list<d3d9_line> lines_;
    std::list<d3d9_font> fonts_;

    int width_ = GetSystemMetrics(SM_CXSCREEN);
    int height_ = GetSystemMetrics(SM_CYSCREEN);
};
