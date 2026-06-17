#ifndef IMGUI_H
#define IMGUI_H

#include <imgui.h>
#include <imgui/backends/imgui_impl_dx9.h>
#include <imgui/backends/imgui_impl_dx11.h>
#include <imgui/backends/imgui_impl_win32.h>

#include <Windows.h>

#include <imgui/misc/freetype/imgui_freetype.h>

#include <../font/font_ubuntu_light.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace overlay::renderer::backend
{
    inline namespace dx11
    {
        class imgui
        {
        public:
            static bool init(ID3D11Device* device, ID3D11DeviceContext* context, void* window)
            {
                if (!device || !context || !window)
                    return false;

                IMGUI_CHECKVERSION();

                context_ = ImGui::CreateContext();

                if (!context_)
                    return false;

                init_win32_ = ImGui_ImplWin32_Init(window);

                if (!init_win32_)
                {
                    shutdown();
                    return false;
                }

                init_dx_ = ImGui_ImplDX11_Init(device, context);

                if (!init_dx_)
                {
                    shutdown();
                    return false;
                }

                ImGuiIO& io = ImGui::GetIO();
                io.IniFilename = nullptr;

                ImVector<ImWchar> ranges;
                ImFontGlyphRangesBuilder builder;

                builder.AddRanges(io.Fonts->GetGlyphRangesDefault());
                builder.AddRanges(io.Fonts->GetGlyphRangesChineseFull());
                builder.AddRanges(io.Fonts->GetGlyphRangesCyrillic());
                builder.AddRanges(io.Fonts->GetGlyphRangesGreek());
                builder.AddRanges(io.Fonts->GetGlyphRangesJapanese());
                builder.AddRanges(io.Fonts->GetGlyphRangesKorean());
                builder.AddRanges(io.Fonts->GetGlyphRangesThai());
                builder.AddRanges(io.Fonts->GetGlyphRangesVietnamese());

                builder.BuildRanges(&ranges);

                ImFontConfig cfg;
                cfg.Flags |= ImGuiFreeTypeBuilderFlags_NoHinting;

                io.Fonts->AddFontFromMemoryCompressedTTF(
                    font_ubuntu_light_compressed_data,
                    font_ubuntu_light_compressed_size,
                    18.0f,
                    &cfg,
                    ranges.Data
                );

                design();
                return true;
            }

            static void shutdown()
            {
                if (init_dx_)
                {
                    ImGui_ImplDX11_Shutdown();
                    init_dx_ = false;
                }

                if (init_win32_)
                {
                    ImGui_ImplWin32_Shutdown();
                    init_win32_ = false;
                }

                if (context_)
                {
                    ImGui::DestroyContext(context_);
                    context_ = nullptr;
                }
            }

            static void new_frame()
            {
                if (!init_dx_ || !init_win32_)
                    return;

                ImGui_ImplDX11_NewFrame();
                ImGui_ImplWin32_NewFrame();

                ImGui::NewFrame();
            }

            static void end_frame()
            {
                ImGui::Render();
            }

            static void render()
            {
                if (!init_dx_)
                    return;

                ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
            }

            static void invalidate_objects()
            {
                if (!init_dx_)
                    return;

                ImGui_ImplDX11_InvalidateDeviceObjects();
            }

            static void create_objects()
            {
                if (!init_dx_)
                    return;

                ImGui_ImplDX11_CreateDeviceObjects();
            }

        private:
            static ImVec4 AdjustHueAndSaturation(const ImVec4& Color, const float HueShift, const float SaturationScale)
            {
                ImVec4 ResultColor = Color;
                ImGui::ColorConvertRGBtoHSV(ResultColor.x, ResultColor.y, ResultColor.z, ResultColor.x, ResultColor.y, ResultColor.z);

                ResultColor.x += HueShift;
                ResultColor.y *= SaturationScale;

                ImGui::ColorConvertHSVtoRGB(ResultColor.x, ResultColor.y, ResultColor.z, ResultColor.x, ResultColor.y, ResultColor.z);
                return ResultColor;
            }

            static void design()
            {
                ImGuiStyle& style = ImGui::GetStyle();
                ImVec4* colors = ImGui::GetStyle().Colors;

                style.WindowTitleAlign = ImVec2(0.5, 0.5);
                style.WindowBorderSize = 0.0f;
                style.FrameBorderSize = 0.0f;
                style.FrameRounding = 12.0f;
                style.GrabMinSize = 16.5f;
                style.GrabRounding = 12.0f;
                style.ChildBorderSize = 1.0f;
                style.ChildRounding = 12.0f;
                style.WindowPadding = ImVec2(6.0f, 6.0f);
                style.WindowRounding = 2.5f;
                style.PopupRounding = 12.0f;

                const float BorderSize = 0.0f;

                style.FrameBorderSize = BorderSize;
                style.ImageBorderSize = BorderSize;
                style.TabBorderSize = BorderSize;
                style.TabBarBorderSize = 3.0f;
                style.WindowRounding = 4.0f;
                style.ChildRounding = 4.0f;
                style.FrameRounding = 4.0f;
                style.GrabRounding = 4.0f;
                style.TabRounding = 4.0f;

                ImGuiStyle& Style = ImGui::GetStyle();

                const float Hue = 0.0f; // [0,1] range.
                const float Saturation = 1.0f; // [0,6] range.
                const float SaturationAccent = 1.0f; // [0,6] range.
                const float Transparency = 0.95f;

                ImVec4 TextColor{ 1.000f, 1.000f, 1.000f, 1.000f };
                ImVec4 TextDimmedColor{ 0.357f, 0.482f, 0.549f, 1.000f };
                ImVec4 BackroundColor{ 0.110f, 0.149f, 0.169f, 1.000f };
                ImVec4 BackroundChildColor{ 0.090f, 0.122f, 0.141f, 1.000f };
                ImVec4 BackroundDimmedColor{ 0.000f, 0.000f, 0.000f, 0.600f };
                ImVec4 TitleColor{ 0.078f, 0.102f, 0.122f, 1.000f };
                ImVec4 HeaderColor{ 0.184f, 0.247f, 0.286f, 1.000f };
                ImVec4 Accent1Color{ 0.000f, 0.490f, 1.000f, 1.000f };
                ImVec4 Accent2Color{ 0.000f, 0.412f, 0.824f, 1.000f };
                ImVec4 Accent1AlternativeColor{ 0.302f, 0.408f, 0.475f, 1.000f };
                ImVec4 Accent2AlternativeColor{ 0.251f, 0.337f, 0.392f, 1.000f };
                ImVec4 TransparentColor{ 0.0f, 0.0f, 0.0f, 0.0f };

                TextColor = AdjustHueAndSaturation(TextColor, Hue, Saturation);
                TextDimmedColor = AdjustHueAndSaturation(TextDimmedColor, Hue, Saturation);
                BackroundColor = AdjustHueAndSaturation(BackroundColor, Hue, Saturation);
                BackroundChildColor = AdjustHueAndSaturation(BackroundChildColor, Hue, Saturation);
                BackroundDimmedColor = AdjustHueAndSaturation(BackroundDimmedColor, Hue, Saturation);
                TitleColor = AdjustHueAndSaturation(TitleColor, Hue, Saturation);
                HeaderColor = AdjustHueAndSaturation(HeaderColor, Hue, Saturation);
                Accent1Color = AdjustHueAndSaturation(Accent1Color, Hue, SaturationAccent);
                Accent2Color = AdjustHueAndSaturation(Accent2Color, Hue, SaturationAccent);
                Accent1AlternativeColor = AdjustHueAndSaturation(Accent1AlternativeColor, Hue, SaturationAccent);
                Accent2AlternativeColor = AdjustHueAndSaturation(Accent2AlternativeColor, Hue, SaturationAccent);

                ImVec4 BackroundTransparentColor = BackroundColor;
                BackroundTransparentColor.w *= Transparency;

                ImVec4 BackroundChildTransparentColor = BackroundChildColor;
                BackroundChildTransparentColor.w *= Transparency;

                ImVec4 TitleTransparentColor = TitleColor;
                TitleTransparentColor.w *= Transparency;

                ImVec4 HeaderTransparentColor = HeaderColor;
                HeaderTransparentColor.w *= Transparency;

                Style.Colors[ImGuiCol_Text] = TextColor;
                Style.Colors[ImGuiCol_TextDisabled] = TextDimmedColor;
                Style.Colors[ImGuiCol_WindowBg] = BackroundTransparentColor;
                Style.Colors[ImGuiCol_ChildBg] = BackroundChildTransparentColor;
                Style.Colors[ImGuiCol_PopupBg] = BackroundChildTransparentColor;
                Style.Colors[ImGuiCol_Border] = TitleColor;
                Style.Colors[ImGuiCol_BorderShadow] = TransparentColor;
                Style.Colors[ImGuiCol_FrameBg] = HeaderTransparentColor;
                Style.Colors[ImGuiCol_FrameBgHovered] = Accent1AlternativeColor;
                Style.Colors[ImGuiCol_FrameBgActive] = Accent2AlternativeColor;
                Style.Colors[ImGuiCol_TitleBg] = HeaderTransparentColor;
                Style.Colors[ImGuiCol_TitleBgActive] = TitleTransparentColor;
                Style.Colors[ImGuiCol_TitleBgCollapsed] = HeaderTransparentColor;
                Style.Colors[ImGuiCol_MenuBarBg] = BackroundChildTransparentColor;
                Style.Colors[ImGuiCol_ScrollbarBg] = TitleTransparentColor;
                Style.Colors[ImGuiCol_ScrollbarGrab] = HeaderColor;
                Style.Colors[ImGuiCol_ScrollbarGrabHovered] = Accent1AlternativeColor;
                Style.Colors[ImGuiCol_ScrollbarGrabActive] = Accent2AlternativeColor;
                Style.Colors[ImGuiCol_CheckMark] = Accent1Color;
                Style.Colors[ImGuiCol_SliderGrab] = Accent1Color;
                Style.Colors[ImGuiCol_SliderGrabActive] = Accent2Color;
                Style.Colors[ImGuiCol_Button] = HeaderTransparentColor;
                Style.Colors[ImGuiCol_ButtonHovered] = Accent1Color;
                Style.Colors[ImGuiCol_ButtonActive] = Accent2Color;
                Style.Colors[ImGuiCol_Header] = HeaderTransparentColor;
                Style.Colors[ImGuiCol_HeaderHovered] = Accent1Color;
                Style.Colors[ImGuiCol_HeaderActive] = Accent2Color;
                Style.Colors[ImGuiCol_Separator] = HeaderColor;
                Style.Colors[ImGuiCol_SeparatorHovered] = Accent1Color;
                Style.Colors[ImGuiCol_SeparatorActive] = Accent2Color;
                Style.Colors[ImGuiCol_ResizeGrip] = HeaderColor;
                Style.Colors[ImGuiCol_ResizeGripHovered] = Accent1Color;
                Style.Colors[ImGuiCol_ResizeGripActive] = Accent2Color;
                Style.Colors[ImGuiCol_InputTextCursor] = TextColor;
                Style.Colors[ImGuiCol_TabHovered] = Accent1Color;
                Style.Colors[ImGuiCol_Tab] = TransparentColor;
                Style.Colors[ImGuiCol_TabSelected] = HeaderTransparentColor;
                Style.Colors[ImGuiCol_TabSelectedOverline] = TransparentColor;
                Style.Colors[ImGuiCol_TabDimmed] = TransparentColor;
                Style.Colors[ImGuiCol_TabDimmedSelected] = BackroundChildTransparentColor;
                Style.Colors[ImGuiCol_TabDimmedSelectedOverline] = TransparentColor;
                Style.Colors[ImGuiCol_PlotLines] = TextDimmedColor;
                Style.Colors[ImGuiCol_PlotLinesHovered] = Accent1Color;
                Style.Colors[ImGuiCol_PlotHistogram] = TextDimmedColor;
                Style.Colors[ImGuiCol_PlotHistogramHovered] = Accent1Color;
                Style.Colors[ImGuiCol_TableHeaderBg] = BackroundChildTransparentColor;
                Style.Colors[ImGuiCol_TableBorderStrong] = TitleColor;
                Style.Colors[ImGuiCol_TableBorderLight] = HeaderColor;
                Style.Colors[ImGuiCol_TableRowBg] = BackroundTransparentColor;
                Style.Colors[ImGuiCol_TableRowBgAlt] = BackroundChildTransparentColor;
                Style.Colors[ImGuiCol_TextLink] = Accent1Color;
                Style.Colors[ImGuiCol_TextSelectedBg] = Accent1Color;
                Style.Colors[ImGuiCol_TreeLines] = TextDimmedColor;
                Style.Colors[ImGuiCol_DragDropTarget] = Accent1Color;
                Style.Colors[ImGuiCol_DragDropTargetBg] = TransparentColor;
                Style.Colors[ImGuiCol_UnsavedMarker] = Accent1Color;
                Style.Colors[ImGuiCol_NavCursor] = Accent1Color;
                Style.Colors[ImGuiCol_NavWindowingHighlight] = Accent1Color;
                Style.Colors[ImGuiCol_NavWindowingDimBg] = BackroundDimmedColor;
                Style.Colors[ImGuiCol_ModalWindowDimBg] = BackroundDimmedColor;
            }
        private:
            static inline ImGuiContext* context_ = nullptr;
            static inline bool init_win32_ = false;
            static inline bool init_dx_ = false;
        };
    }
}

#endif // !WINDOW_H
