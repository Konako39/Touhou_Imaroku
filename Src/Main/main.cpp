//=============================================================================
// main.cpp —— 程序入口（Windows 从这里开始跑）
//=============================================================================

// 这里的窗口自适应实现是：Direct3D Viewport 等比例缩放
// 也就是向下缩放会变成原来的可能是66%


#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <SDKDDKVer.h>
#include <cwchar>

#include "application.h"
#include "direct3d.h"
#include "keyboard.h"
#include "mouse.h"

#include "resource.h" // Icon图标

// 窗口类名字、标题栏文字（给 Windows 注册窗口用）
static constexpr char WINDOW_CLASS[] = "SampleGameWindow";
static constexpr char TITLE[] = "Touhou Imaroku";

static constexpr DWORD WINDOW_STYLE = WS_OVERLAPPEDWINDOW;

static constexpr int DEFAULT_WINDOW_WIDTH = 2560;
static constexpr int DEFAULT_WINDOW_HEIGHT = 1440;

// Visual Studio 会把工作目录设在工程根目录，但直接双击 bin/Debug/Sample.exe
// 时 Windows 会从 exe 所在目录解析相对资源路径。仅在找不到 Assets 时，
// 从 exe 路径向上回到工程根目录，保证两种启动方式行为一致。
static void EnsureAssetWorkingDirectory()
{
	if (GetFileAttributesW(L"Assets\\Shaders\\shader_vertex_2d.cso") != INVALID_FILE_ATTRIBUTES) {
		return;
	}

	wchar_t project_root[MAX_PATH]{};
	if (GetModuleFileNameW(nullptr, project_root, MAX_PATH) == 0) return;
	for (int level = 0; level < 3; ++level) {
		wchar_t* slash = wcsrchr(project_root, L'\\');
		if (!slash) return;
		*slash = L'\0';
	}
	wchar_t assets_path[MAX_PATH]{};
	if (swprintf_s(assets_path, L"%s\\Assets", project_root) <= 0) return;
	if (GetFileAttributesW(assets_path) == INVALID_FILE_ATTRIBUTES) return;
	SetCurrentDirectoryW(project_root);
}


// 提前声明：WndProc 在文件后面定义，CreateWindow 需要先知道函数地址
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

//-----------------------------------------------------------------------------
// WinMain：Win32 程序真正的“main”
// 主循环
//-----------------------------------------------------------------------------
int APIENTRY WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int nCmdShow)
{
	EnsureAssetWorkingDirectory();
	// COM 初始化（加载图片等功能有时会用到）
	CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	// 让窗口按显示器 DPI 正确缩放
	SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

	// ----- 1) 注册窗口类（告诉 Windows：这种窗口消息怎么处理）-----
	WNDCLASSEX wcex{};
	wcex.cbSize = sizeof(WNDCLASSEX);
	wcex.style = CS_HREDRAW | CS_VREDRAW;   // 窗口尺寸变化时重画
	wcex.lpfnWndProc = WndProc;             // 消息回调函数
	wcex.hInstance = hInstance;
	wcex.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON)); // Icon
	wcex.hCursor = LoadCursor(nullptr, IDC_ARROW); // Cursor
	wcex.hbrBackground = CreateSolidBrush(RGB(0, 0, 0));
	wcex.lpszClassName = WINDOW_CLASS;
	wcex.hIconSm = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON));
	RegisterClassEx(&wcex);

	// ----- 2) 按“客户区 = 游戏分辨率”算出整窗外框大小，并居中 -----
	// 这里另设了初始窗口大小，原本的不要动 因为其游戏窗口用的是基于之前的
	RECT window_rect{ 0, 0, DEFAULT_WINDOW_WIDTH, DEFAULT_WINDOW_HEIGHT };

	// 去掉可拉伸边框和最大化按钮（固定窗口大小）
	// ↑ 更改
	// 这里改为可以控制窗口大小
	AdjustWindowRect(&window_rect, WINDOW_STYLE, FALSE);

	const int window_width = window_rect.right - window_rect.left;
	const int window_height = window_rect.bottom - window_rect.top;
	const int window_x = (GetSystemMetrics(SM_CXSCREEN) - window_width) / 2;
	const int window_y = (GetSystemMetrics(SM_CYSCREEN) - window_height) / 2;



	HWND hWnd = CreateWindow(
		WINDOW_CLASS, TITLE,
		WINDOW_STYLE,
		window_x, window_y, window_width, window_height,
		nullptr, nullptr, hInstance, nullptr);

	// ----- 3) 初始化游戏子系统成功后，才进入主循环 -----
	if (Application_Initialize(hWnd)) {
		ShowWindow(hWnd, nCmdShow);
		UpdateWindow(hWnd);

		//---高精度秒表：测量每帧真实耗时---
		LARGE_INTEGER qpc_frequency{};	//每秒多少个计数，LARGE INTEGER是Windows的64位整数 QuadPart取里面数字
		LARGE_INTEGER qpc_prev{};		//上一帧的计数值
		QueryPerformanceFrequency(&qpc_frequency);//系统计数器每秒多少次
		QueryPerformanceCounter(&qpc_prev);//起跑线，作为第一帧的上一帧

		MSG msg{};	//windows消息信箱
		bool running = true;
		static constexpr int kMaxMessagesPerFrame = 256;
		while (running) {
			// 退出消息不能被大量鼠标消息压在队尾。
			if (PeekMessage(&msg, nullptr, WM_QUIT, WM_QUIT, PM_REMOVE)) break;

			// 每帧最多处理固定数量的消息，保证高轮询率鼠标持续产生 WM_INPUT
			// 时，游戏 Update/Draw 仍一定能获得执行机会。
			int handled_messages = 0;
			while (handled_messages < kMaxMessagesPerFrame
				&& PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
				++handled_messages;
				if (msg.message == WM_QUIT) {
					running = false;
					break;
				}
				TranslateMessage(&msg);
				DispatchMessage(&msg); // 最终会进到 WndProc
			}
			if (!running) break;

			//delta_time - 上一帧 换算成秒
			LARGE_INTEGER qpc_now{};//这一帧计数值
			QueryPerformanceCounter(&qpc_now);//现在的秒表读数

			float delta_time =
				static_cast<float>(qpc_now.QuadPart - qpc_prev.QuadPart)
				/ static_cast<float>(qpc_frequency.QuadPart);
			//分子 过了多少计数/ 分母 每秒多少计数 = 秒

			qpc_prev = qpc_now;

			if (delta_time > 0.1f) delta_time = 0.1f;
			//卡一下最多过0.1秒而不是真实时间算

			Application_Update(delta_time);
			Application_Draw();//画出一帧
		}
	}

	// ----- 4) 无论初始化是否成功，结束前都尝试释放资源 -----
	Application_Finalize();
	return 0;
}

//-----------------------------------------------------------------------------
// WndProc：窗口每来一条消息都会进这里
//-----------------------------------------------------------------------------
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message) {
	case WM_DESTROY:
		// 窗口已销毁 → 投递 WM_QUIT，让主循环结束
		PostQuitMessage(0);
		break;

	case WM_CLOSE:
		// 点叉号或 Escape 触发关闭时，先弹确认框
		if (MessageBoxA(hWnd, "Close game?", "Close", MB_OKCANCEL | MB_ICONQUESTION) == IDOK) {
			DestroyWindow(hWnd);
		}
		break;

	case WM_ACTIVATEAPP:
		// 窗口激活/失去焦点时，同步一份给鼠标、键盘模块
		Mouse_ProcessMessage(message, wParam, lParam);
		Keyboard_ProcessMessage(message, wParam, lParam);
		break;


	// 自适应窗口大小 获取当前窗口size
	case WM_SIZE:
	{
		// 最小化时宽高为 0，不能重建交换链
		if (wParam == SIZE_MINIMIZED) {
			return 0;
		}

		const unsigned int width = LOWORD(lParam);
		const unsigned int height = HIWORD(lParam);

		Direct3D_Resize(width, height);
		return 0;
	}

	case WM_KEYDOWN:
		// ESC → 走“关闭窗口”流程（会弹出确认框）
		if (wParam == VK_ESCAPE) {
			SendMessage(hWnd, WM_CLOSE, 0, 0);
		}
		[[fallthrough]]; // 故意落到下面，继续把按键交给键盘模块
	case WM_SYSKEYDOWN:
	case WM_KEYUP:
	case WM_SYSKEYUP:
		Keyboard_ProcessMessage(message, wParam, lParam);
		break;

	case WM_INPUT:
		Mouse_ProcessMessage(message, wParam, lParam);
		// 前台 RIM_INPUT 处理完仍须交给 DefWindowProc 做系统清理。
		if (GET_RAWINPUT_CODE_WPARAM(wParam) == RIM_INPUT) {
			return DefWindowProc(hWnd, message, wParam, lParam);
		}
		return 0;

	case WM_MOUSEMOVE:
	case WM_LBUTTONDOWN:
	case WM_LBUTTONUP:
	case WM_RBUTTONDOWN:
	case WM_RBUTTONUP:
	case WM_MBUTTONDOWN:
	case WM_MBUTTONUP:
	case WM_MOUSEWHEEL:
	case WM_XBUTTONDOWN:
	case WM_XBUTTONUP:
	case WM_MOUSEHOVER:
		// 所有鼠标相关消息 → 底层 mouse 模块记录状态
		Mouse_ProcessMessage(message, wParam, lParam);
		break;

	default:
		// 不认识的消息交给系统默认处理
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}
