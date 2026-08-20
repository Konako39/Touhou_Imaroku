//===========
//设置
//===========


#include "settings.h" 
#include <algorithm> 
#include <cstdio> 

namespace //匿名空间
{
	Settings g_Settings{};
	constexpr const char* kSettingsFile{ "settings.dat" };
	//本地保存的文件名
}

const Settings& Settings_Get() 
{
	return g_Settings; 
}

Settings& Settings_Edit()
{
	return g_Settings;
}

void Settings_Load()
{
	g_Settings = Settings{};// 先恢复全部默认值

	FILE* fp = nullptr; // 文件指针先置空
	if (fopen_s(&fp, kSettingsFile, "r") != 0 || !fp) return; 
	// 没文件就保留默认值:
	float master = 1.0f;
	float flash = 1.0f; 
	int contrast = 0; 
	int auto_fire = 0;
	int focus_toggle = 0;
	const int read = fscanf_s(
		fp,                    // 从刚打开的文件读取
		"%f %f %d %d %d",      // 两个浮点数和三个整数
		&master, &flash,       // 写入两个临时浮点变量
		&contrast, &auto_fire, &focus_toggle);// 写入三个临时开关
	fclose(fp);
	// 无论内容是否完整都关闭文件
	if (read != 5) return;
	// 字段不完整，整份拒绝提交

	g_Settings.master_volume = std::clamp(master, 0.0f, 1.0f);
	g_Settings.flash_strenght = std::clamp(flash, 0.0f, 1.0f);
	// 非 0 视为开启
	g_Settings.high_contrast_bullets = contrast != 0; 
	g_Settings.auto_fire = auto_fire != 0;
	g_Settings.focus_toggle = focus_toggle != 0; 
}

void Settings_Save() 
{
	FILE* fp = nullptr;// 文件指针先置空
	if (fopen_s(&fp, kSettingsFile, "w") != 0 || !fp) return;

	fprintf( 
		fp,    // 写入刚打开的设置文件
		"%.3f %.3f %d %d %d\n",
		g_Settings.master_volume,
		g_Settings.flash_strenght,// 闪光强度
		g_Settings.high_contrast_bullets ? 1 : 0,   // 高对比敌弹
		g_Settings.auto_fire ? 1 : 0,               // 自动射击
		g_Settings.focus_toggle ? 1 : 0);           // 低速键切换
	fclose(fp);                                     // 立刻关闭，确保缓冲写入磁盘
}