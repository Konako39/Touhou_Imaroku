# Sample

> 当前 `Src/` 是教学起点，不是教程终点。完整的东方风弹幕游戏路线从
> [`docs/README.md`](docs/README.md) 开始，共 18 章（第 00～17 章）；第 14～17 章补齐角色动画、僚机与追踪、原创弹幕与关卡导演、现代化流程以及云端排行榜。

用 Visual Studio 2022 打开 `Sample.sln`（工具集 **v143**）。工作目录已设为工程根目录。

## 目录

```
Sample/
  Sample.sln / Sample.vcxproj
  Assets/Images/    贴图
  Assets/Shaders/   HLSL（编译输出同目录 .cso）
  Src/
    Main/           入口、Application
    Core/           D3D / Shader / Sprite / Texture
    Input/          键盘、鼠标
    Animation/      FlipBook（播完停止，可复用槽位）
    Collision/      圆碰撞 + Debug 可视化
    Scene/          Title / Game / Pause
    Gameplay/       Player / Bullet / Enemy / Explosion
```

## 操作

- Title：Space 开始
- Game：WASD 移动，Space 连射，Enter 暂停
- Pause：Enter 回游戏（重新初始化）
- ESC：关闭窗口

## 相对原工程的整理

- 去掉未使用的 XInput
- 爆炸播完自动删除（不循环）
- FlipBook 每帧只更新一次
- 玩家 Finalize 只释放自己的贴图
- 资源统一放在 `Assets/`
- Debug 下开启碰撞圆绘制

## 编译说明

- Debug 使用静态 CRT（`/MTd`），与原工程一致
- 源文件为 UTF-8，工程已加 `/utf-8`
- 若本机 MSVC 在并行编译时不稳定，可在 VS 里关掉 “多处理器编译”，或逐文件编译
