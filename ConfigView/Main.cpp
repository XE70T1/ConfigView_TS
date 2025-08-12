
#pragma region Headers
// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// BACKEND LIBRARY HEADERS
#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"
#include <d3d9.h>

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// STANDARD HEADERS
#include <tchar.h>
#include <string>
#include <iostream>
#include <fstream>
#include <vector>               
#include <wincodec.h>           // For Windows Imaging Component
#include <wrl/client.h>         // For ComPtr
#include <Windows.h>            // For Checking If Running From Debugger

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// LOCAL HEADERS
#include "Utility/FileUtils.h"  // File For Handling File    Utility Operations
#include "Application.h"              // File For Handling Page/Pane Displaying Functionality.

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
#pragma endregion



using Microsoft::WRL::ComPtr;

// Data
static LPDIRECT3D9              g_pD3D = nullptr;
static LPDIRECT3DDEVICE9        g_pd3dDevice = nullptr;
static bool                     g_DeviceLost = false;
static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;
static D3DPRESENT_PARAMETERS    g_d3dpp = {};

// Forward declarations of helper functions
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void ResetDevice();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

/**
*   The 'GUI_Settings' Structure is defined 
*   to store all settings related values.
*       ***** Consider creating a class for settings
*       and utilizing the builder-singleton
*       design pattern.*****
*/
struct GUI_Settings
{
    // Non-Changeable/Constant Settings
    //const float bodyTxt_size = 14.0f;		// Default Body   Text Size
    //const float headerTxt_size = 18.0f;		// Default Header Text Size


    // GENERAL DEFINITIONS:
    //const char* fp_defaultFont;			// Default Font File's Full Filepath
    //ImFont* body_defaultFont;			// Default Body Font OBJ ( Font and Size )
    //ImFont* header_defaultFont;			// Default Header Font OBJ ( Font And Size )

};
static GUI_Settings* loc = NULL;

const float bodyTxt_size = 14.0f;		// Default Body   Text Size
const float headerTxt_size = 18.0f;		// Default Header Text Size

const char* fp_defaultFont;			// Default Font File's Full Filepath
ImFont* body_defaultFont;			// Default Body Font OBJ ( Font and Size )
ImFont* header_defaultFont;			// Default Header Font OBJ ( Font And Size )


// Main code
int main(int, char**)
{
    int winPos_x = 0;   int winPos_y = 0;
    int winSize_x = 0;  int winSize_y = 0;
    if (IsDebuggerPresent()) {
        winPos_x = 500;
        winPos_y = 100;
        winSize_x = 2050;
        winSize_y = 1100;
    }
    else {
        winPos_x = 0;
        winPos_y = 0;
        winSize_x = CW_USEDEFAULT;
        winSize_y = CW_USEDEFAULT;
    }

    // Create application window
    //ImGui_ImplWin32_EnableDpiAwareness();
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"ConfigManager", nullptr };
    ::RegisterClassExW(&wc);
    //HWND hwnd = ::CreateWindowW(wc.lpszClassName, L"Configuration Manager", WS_OVERLAPPEDWINDOW, 500, 100, 2050, 1100, nullptr, nullptr, wc.hInstance, nullptr);
    //HWND hwnd = ::CreateWindowW(wc.lpszClassName, L"Configuration Manager", WS_OVERLAPPEDWINDOW, 0, 0, 2050, 1100, nullptr, nullptr, wc.hInstance, nullptr);
    HWND hwnd = ::CreateWindowW(wc.lpszClassName, L"Configuration Manager", WS_OVERLAPPEDWINDOW, winPos_x, winPos_y, winSize_x, winSize_y, nullptr, nullptr, wc.hInstance, nullptr);


    // Initialize Direct3D
    if (!CreateDeviceD3D(hwnd))
    {
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    // Show the window
    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    // Setup Dear ImGui context                 ** ** CREATE CONTEXT ** **
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();                     // ** ImGui  Context
    ImGuiIO& io = ImGui::GetIO(); (void)io;

    // Set hardcoded or dynamically generated path for "imgui.ini"
    std::string projectDir = FileUtils::GetProjectRootDir() + "\\ConfigView\\imgui.ini";
    io.IniFilename = (projectDir.c_str());

    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;         // Enable Docking
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;       // Enable Multi-Viewport / Platform Windows
    //io.ConfigViewportsNoAutoMerge = true;
    //io.ConfigViewportsNoTaskBarIcon = true;

    ImGuiWindowFlags window_flags = 0;
    window_flags |= ImGuiWindowFlags_NoTitleBar;
    window_flags |= ImGuiWindowFlags_NoCollapse;
    //window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus;
    window_flags |= ImGuiWindowFlags_NoMove;
    window_flags |= ImGuiWindowFlags_NoResize;
    window_flags |= ImGuiWindowFlags_NoScrollbar;
    window_flags |= ImGuiWindowFlags_NoScrollbar;
    window_flags |= ImGuiWindowFlags_NoMove;
    window_flags |= ImGuiWindowFlags_NoScrollWithMouse;

    // When viewports are enabled we tweak WindowRounding/WindowBg so platform windows can look identical to regular ones.
    ImGuiStyle& style = ImGui::GetStyle();
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
    {
        style.WindowRounding = 0.0f;
        style.Colors[ImGuiCol_WindowBg].w = 1.0f;
        style.FrameRounding = 3.0f;
        style.CellPadding.y = 3.0f;
        style.FramePadding.x = 1;
        style.FramePadding.y = 1;
    }
    //style.FrameBorderSize = 1.0f;

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX9_Init(g_pd3dDevice);





    loc = new GUI_Settings;

                                                                                                        // LOAD FONTS AND SIZED FONTS
    fp_defaultFont = FileUtils::GetFilePath(FileUtils::FONT_KARLA_REGULAR);                            // Grabbing the default font filepath
    body_defaultFont = io.Fonts->AddFontFromFileTTF(fp_defaultFont, bodyTxt_size);           // Setting Default Font + Text Size (Header)
    header_defaultFont = io.Fonts->AddFontFromFileTTF(fp_defaultFont, headerTxt_size);       // Setting Default Font + Text Size (Body)

    Application application = Application(g_pd3dDevice, body_defaultFont, header_defaultFont);                                                // Create our pages object to display application

                                                // Our state
    bool show_demo_window = true;               // FLAG:    To determine if we display the demo window for the library. (Dev-Mode Only, could delete after done).
    bool show_application_window = true;        // FLAG:    To determine if we display the main application window. (Always keep true)





    ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);

    // Main loop
    bool done = false;
    while (!done)                                                           // ----- ----- APPLICATION WHILE LOOP ----- ----- 
    {
        // Poll and handle messages (inputs, window resize, etc.)
        // See the WndProc() function below for our to dispatch events to the Win32 backend.
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

        // Handle lost D3D9 device
        if (g_DeviceLost)
        {
            HRESULT hr = g_pd3dDevice->TestCooperativeLevel();
            if (hr == D3DERR_DEVICELOST)
            {
                ::Sleep(10);
                continue;
            }
            if (hr == D3DERR_DEVICENOTRESET)
                ResetDevice();
            g_DeviceLost = false;
        }

        // Handle window resize (we don't resize directly in the WM_SIZE handler)
        if (g_ResizeWidth != 0 && g_ResizeHeight != 0)
        {
            g_d3dpp.BackBufferWidth = g_ResizeWidth;
            g_d3dpp.BackBufferHeight = g_ResizeHeight;
            g_ResizeWidth = g_ResizeHeight = 0;
            ResetDevice();
        }

        // Start the Dear ImGui frame
        ImGui_ImplDX9_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();



        // ----- ----- ----- ----- ----- APPLICATION VIEW START ----- ----- ----- ----- ----- 




        if (show_demo_window && application.GetDevModeFlag() && application.GetDemoFlag())
            ImGui::ShowDemoWindow(&show_demo_window);

        // APPLICATION CODE : START                                                     ***** ***** ***** ***** ***** ***** ***** ***** ***** ***** 
        
        if (show_application_window) {
            application.ShowConfigurationViewer(&show_application_window);
            if (application.GetExitFlag()) done = true;
        }

        // APPLICATION CODE : END                                                       ***** ***** ***** ***** ***** ***** ***** ***** ***** ***** 

        //if (application.GetDevModeFlag()) {                                     // 1.   Default Demo Window : Potentially turn this into the dev options window?
        //    {
        //        ImGui::Begin("Hello, world!");                                  // Create a window called "Hello, world!" and append into it.
        //        ImGui::Checkbox("ImGui  Demo Window", &show_demo_window);       // Edit bools storing our window open/close state
        //        //ImGui::Checkbox("Configuration File Viewer", &show_application_window);     // Application open/close state - DEBUG

        //        ImGui::End();
        //    }
        //}
        
        

        // Rendering
        ImGui::EndFrame();
        g_pd3dDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
        g_pd3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        g_pd3dDevice->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        D3DCOLOR clear_col_dx = D3DCOLOR_RGBA((int)(clear_color.x * clear_color.w * 255.0f), (int)(clear_color.y * clear_color.w * 255.0f), (int)(clear_color.z * clear_color.w * 255.0f), (int)(clear_color.w * 255.0f));
        g_pd3dDevice->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, clear_col_dx, 1.0f, 0);
        if (g_pd3dDevice->BeginScene() >= 0)
        {
            ImGui::Render();
            ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
            g_pd3dDevice->EndScene();
        }

        // Update and Render additional Platform Windows
        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
        {
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
        }

        HRESULT result = g_pd3dDevice->Present(nullptr, nullptr, nullptr, nullptr);
        if (result == D3DERR_DEVICELOST)
            g_DeviceLost = true;

    }

    // Cleanup
    ImGui_ImplDX9_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);

    delete loc;
    return 0;
}

// Helper functions
bool CreateDeviceD3D(HWND hWnd)
{
    if ((g_pD3D = Direct3DCreate9(D3D_SDK_VERSION)) == nullptr)
        return false;

    // Create the D3DDevice
    ZeroMemory(&g_d3dpp, sizeof(g_d3dpp));
    g_d3dpp.Windowed = TRUE;
    g_d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    g_d3dpp.BackBufferFormat = D3DFMT_UNKNOWN; // Need to use an explicit format with alpha if needing per-pixel alpha composition.
    g_d3dpp.EnableAutoDepthStencil = TRUE;
    g_d3dpp.AutoDepthStencilFormat = D3DFMT_D16;
    g_d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;           // Present with vsync
    //g_d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;   // Present without vsync, maximum unthrottled framerate
    if (g_pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd, D3DCREATE_HARDWARE_VERTEXPROCESSING, &g_d3dpp, &g_pd3dDevice) < 0)
        return false;

    return true;
}

void CleanupDeviceD3D()
{
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
    if (g_pD3D) { g_pD3D->Release(); g_pD3D = nullptr; }
}

void ResetDevice()
{
    ImGui_ImplDX9_InvalidateDeviceObjects();
    HRESULT hr = g_pd3dDevice->Reset(&g_d3dpp);
    if (hr == D3DERR_INVALIDCALL)
        IM_ASSERT(0);
    ImGui_ImplDX9_CreateDeviceObjects();
}

#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0 // From Windows SDK 8.1+ headers
#endif

// Forward declare message handler from imgui_impl_win32.cpp
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Win32 message handler
// You can read the io.WantCaptureMouse, io.WantCaptureKeyboard flags to tell if dear imgui wants to use your inputs.
// - When io.WantCaptureMouse is true, do not dispatch mouse input data to your main application, or clear/overwrite your copy of the mouse data.
// - When io.WantCaptureKeyboard is true, do not dispatch keyboard input data to your main application, or clear/overwrite your copy of the keyboard data.
// Generally you may always pass all inputs to dear imgui, and hide them from your application based on those two flags.
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg)
    {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_ResizeWidth = (UINT)LOWORD(lParam); // Queue resize
        g_ResizeHeight = (UINT)HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) // Disable ALT application menu
            return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    case WM_DPICHANGED:
        if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_DpiEnableScaleViewports)
        {
            //const int dpi = HIWORD(wParam);
            //printf("WM_DPICHANGED to %d (%.0f%%)\n", dpi, (float)dpi / 96.0f * 100.0f);
            const RECT* suggested_rect = (RECT*)lParam;
            ::SetWindowPos(hWnd, nullptr, suggested_rect->left, suggested_rect->top, suggested_rect->right - suggested_rect->left, suggested_rect->bottom - suggested_rect->top, SWP_NOZORDER | SWP_NOACTIVATE);
        }
        break;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}
