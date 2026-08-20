#pragma once

//用户偏好
struct Settings {
	float master_volume{ 1.0f };
	float flash_strenght{ 1.0f };// 闪光：0=关闭，1=原强度
	bool high_contrast_bullets{ false };    // 是否给敌弹画深色轮廓
	bool auto_fire{ false };                // 是否无需持续按住射击键
	bool focus_toggle{ false };             // Shift 是切换还是按住生效
};

void Settings_Load(); // 从本地文件读取，失败则用默认值
void Settings_Save(); // 把当前数据写到本地文件
const Settings& Settings_Get();  // 只读访问
Settings& Settings_Edit();       // 菜单等修改入口使用