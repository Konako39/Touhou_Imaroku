#include "font.h"
#include "textureManager.h"
#include "sprite.h"
#include "direct3d.h"

#include<Windows.h>
#include<d3d11.h>
#include<map>
#include<string>
#include<vector>

using namespace DirectX;

//统一按64像素字高渲染 显示的时候缩放
static constexpr int kRenderHeight = 64;
static const wchar_t* kFontName = L"メイリオ";//Meiryo

struct CachedText { int texId;int w;int h; };
static std::map<std::wstring, CachedText>g_Cache;

//-----------------------------------------------------------------------------
// 核心流水线：字符串 → 注册好的 texture_id
// 很明显这里是抄来的工具，我不会写
//-----------------------------------------------------------------------------
static bool RenderToTexture(const wchar_t* text, CachedText& out)
{
	// ---- 准备 GDI 画布与字体 ----
	HDC hdc = CreateCompatibleDC(nullptr);   // "设备上下文"：GDI 的画布句柄
	// 传 nullptr = 建一个和屏幕兼容的内存画布
	HFONT font = CreateFontW(
		-kRenderHeight,    // 高度。负数表示"字符高度"，正数表示"含行距的高度"
		0,                 // 宽度，0 = 按高度自动
		0, 0,              // escapement / orientation文字旋转
		FW_BOLD,           // 粗细。FW_NORMAL=400, FW_BOLD=700
		FALSE, FALSE, FALSE,          // 斜体 / 下划线 / 删除线
		DEFAULT_CHARSET,              // 字符集，DEFAULT 让 Windows 自己判断
		OUT_DEFAULT_PRECIS,           // 输出精度
		CLIP_DEFAULT_PRECIS,          // 裁剪精度
		ANTIALIASED_QUALITY,          // 抗锯齿
		DEFAULT_PITCH,                // 字符间距
		kFontName);                   // 字体名
	HGDIOBJ oldFont = SelectObject(hdc, font);   // 把字体"装"到画布上，记下旧的

	// ---- 量尺寸----
	RECT rc{ 0, 0, 0, 0 };
	DrawTextW(hdc, text, -1, &rc, DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX);
	//                   -1 = 字符串以 \0 结尾，长度自己数
	//                                    DT_SINGLELINE = 不换行
	//                                    DT_NOPREFIX = 不把 & 当成快捷键下划线
	const int w = rc.right + 4;   // +4 留一点余量，防止抗锯齿边缘被切掉
	const int h = rc.bottom + 4;

	// ---- 建 32 位 top-down DIB ----
	BITMAPINFO bmi{};
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = w;
	bmi.bmiHeader.biHeight = -h;    //负数= top-down：第一行在最上面
	//   正数是 bottom-up，会上下颠倒
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;  // 每像素 32 位 = BGRA 四个字节
	bmi.bmiHeader.biCompression = BI_RGB;   // 不压缩

	void* bits = nullptr;           // 这个指针会指向裸像素数据，直接读它
	HBITMAP bmp = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
	if (!bmp) {                     // 失败要收拾干净再返回
		SelectObject(hdc, oldFont); DeleteObject(font); DeleteDC(hdc);
		return false;
	}
	HGDIOBJ oldBmp = SelectObject(hdc, bmp);   // 把位图装到画布上

	// ---- 黑底白字 ----
	RECT full{ 0, 0, w, h };
	SetBkColor(hdc, RGB(0, 0, 0));
	HBRUSH black = (HBRUSH)GetStockObject(BLACK_BRUSH);
	FillRect(hdc, &full, black);                 // 先刷成黑
	SetBkMode(hdc, TRANSPARENT);                 // 画字时不填背景（保住刚才的黑）
	SetTextColor(hdc, RGB(255, 255, 255));       // 白字
	DrawTextW(hdc, text, -1, &full, DT_SINGLELINE | DT_NOPREFIX);
	GdiFlush();   // 确保 GDI 真的把像素写完了（GDI 是异步的）

	// ---- BGRA → RGBA 翻译：亮度当 alpha，颜色置纯白 ----
	std::vector<unsigned char> rgba(static_cast<size_t>(w) * h * 4);
	const unsigned char* src = static_cast<const unsigned char*>(bits);
	for (int i = 0; i < w * h; ++i) {
		const unsigned char lum = src[i * 4 + 2];   // BGRA 的 [2] 是 R
		// 白字 R=G=B，取哪个都一样
		rgba[i * 4 + 0] = 255;   // R
		rgba[i * 4 + 1] = 255;   // G
		rgba[i * 4 + 2] = 255;   // B  全置白，靠顶点色染色
		rgba[i * 4 + 3] = lum;   // A  亮度搬到这里
		//   抗锯齿灰边  半透明边缘，天然平滑
	}

	// ---- 建 D3D 纹理 + SRV ----
	D3D11_TEXTURE2D_DESC desc{};
	desc.Width = w;
	desc.Height = h;
	desc.MipLevels = 1;              // 不生成 mipmap（文字不需要，而且会更糊）
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;   // 每通道 8 位无符号，映射到 0.0~1.0
	desc.SampleDesc.Count = 1;       // 不做多重采样
	desc.Usage = D3D11_USAGE_IMMUTABLE;  
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;   // 用途：给着色器采样

	D3D11_SUBRESOURCE_DATA init{};
	init.pSysMem = rgba.data();      // 初始数据 = 我们刚翻译好的像素
	init.SysMemPitch = w * 4;        // "一行有多少字节"。写错会花屏

	ID3D11Texture2D* tex = nullptr;
	ID3D11ShaderResourceView* srv = nullptr;
	bool ok = SUCCEEDED(Direct3D_GetDevice()->CreateTexture2D(&desc, &init, &tex));
	if (ok) ok = SUCCEEDED(Direct3D_GetDevice()->CreateShaderResourceView(tex, nullptr, &srv));

	// ---- GDI 善后（无论成败都要收拾）----
	SelectObject(hdc, oldBmp);   // 先把旧对象装回去，才能删掉新对象
	SelectObject(hdc, oldFont);
	DeleteObject(bmp);
	DeleteObject(font);
	DeleteDC(hdc);

	if (!ok) { if (tex) tex->Release(); return false; }

	out.texId = Texture_AddExternal(tex, srv, w, h);   // 所有权交给管理器
	out.w = w;
	out.h = h;
	return out.texId != TEXTURE_INVALID_ID;
}

// 查缓存，没有就现做
static const CachedText* GetOrRender(const wchar_t* text)
{
	auto it = g_Cache.find(text);
	if (it != g_Cache.end()) return &it->second;   // 命中 直接返回

	CachedText c{};
	if (!RenderToTexture(text, c)) return nullptr;
	return &(g_Cache[text] = c);   // 存进缓存并返回它的地址
}

bool Font_Initialize() { return true; }   // 现在没什么要初始化的，留个位置

void Font_Finalize()
{
	for (auto& kv : g_Cache) {          // kv = key-value pair
		Texture_Release(kv.second.texId);
	}
	g_Cache.clear();
}

void Font_Draw(const wchar_t* text, float x, float y,
	float height_px, const XMFLOAT4& color)
{
	if (!text || !text[0]) return;      // 空指针 / 空字符串，直接走人
	const CachedText* c = GetOrRender(text);
	if (!c) return;

	const float scale = height_px / static_cast<float>(kRenderHeight);
	Sprite_Draw(c->texId, x, y, c->w * scale, c->h * scale, color);
}

float Font_MeasureWidth(const wchar_t* text, float height_px)
{
	if (!text || !text[0]) return 0.0f;
	const CachedText* c = GetOrRender(text);
	if (!c) return 0.0f;
	return c->w * (height_px / static_cast<float>(kRenderHeight));
}

void Font_DrawNumber(long long value, int min_digits, float x, float y,
	float digit_height, const XMFLOAT4& color)
{
	// ---- 拆位（最多 19 位，long long 的极限）----
	wchar_t digits[24]{};
	int n = 0;
	long long v = value < 0 ? 0 : value;      // 负数当 0（分数不该是负的）
	do {
		digits[n++] = L'0' + static_cast<wchar_t>(v % 10);   // 字符 '0' 加上数值 = 那个数字的字符
		v /= 10;
	} while (v > 0);
	// 用 do-while 而不是 while：保证 value=0 时也会产生一个 '0'

	while (n < min_digits) digits[n++] = L'0';   // 位数不够，左侧补 0

	// ---- 单个数字各自缓存（10 个字符纹理管一辈子），等宽排布 ----
	const float advance = digit_height * 0.62f;   // 0.62 = 等宽数字的宽高比经验值
	wchar_t one[2]{ 0, 0 };                       // 一个字符 + 结尾的 \0
	for (int i = 0; i < n; ++i) {
		one[0] = digits[n - 1 - i];   // 倒着取：digits 里是【低位在前】，显示要【高位在前】
		Font_Draw(one, x + i * advance, y, digit_height, color);
	}
}