#pragma once

//===================
//对话演出
//===================

enum DialogueSide {kSideLeft,kSideRight};

//一句台词
struct DialogueLine
{
	DialogueSide side;		//谁在说
	int portrait;			//用说话人的第几张立绘
	const wchar_t* name;	//说话人名
	const wchar_t* text;	//台词
	const wchar_t* cg_file{ nullptr };// 留空保持当前CG
};

//一段完整的对话脚本
struct DialogueScript
{
	const wchar_t* const* left_files; int left_count;	//左侧立绘差分文件夹（自机）
	const wchar_t* const* right_files; int right_count;	//右边 0是无说话人
	//指向一个 const（不能改变指针本身） 的 wchar_t*指针的 const指针
	const DialogueLine* lines;		int line_count;
};

void Dialogue_Start(const DialogueScript* script);//开始对话
void Dialogue_StartCg(const DialogueScript* script);
// 与普通对话共用状态机，但对话框铺满整个逻辑画面宽度
const DialogueLine* Dialogue_GetCurrentLine();
// 返回当前台词 淡出、结束或索引无效时返回 nullptr
bool Dialogue_IsActive();	//在对话中？
void Dialogue_Update(float delta_time);
void Dialogue_Draw();
void Dialogue_ForceEnd();	//场景退出等异常收尾用




