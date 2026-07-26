# 04 — 项目档案：OpenGL_MC

## 是什么

用 **OpenGL 3.3 Core** 从零手写一个 Minecraft 克隆。
教程口号：**不是「类似」，是奔着 1:1 去的** —— 地形、树、水、光影、昼夜、挖放、背包、主菜单、存档，全部亲手实现。

- 教程：`doc/`，18 个 md（00–17）
- 代码：`src/`，全部由主人亲手写
- 状态（2026-07-21）：**17 章全部写完，主人已走完全程，项目基本完结**

## 最终目录结构（已核实）

```
OpenGL_MC/
├── doc/                       # 教程 00–17 + README
├── 米雅的大脑/                 # 本记忆库
├── src/
│   ├── main.cpp               # 入口 + 游戏状态机 + 主循环（约 646 行）
│   ├── shader.hpp             # loadShaderProgram
│   ├── camera.hpp             # 第一人称相机（yaw/pitch → front()）
│   ├── glad.c
│   ├── render/
│   │   ├── texture.cpp        # 只有两行：STB_IMAGE_IMPLEMENTATION
│   │   ├── texture.hpp        # loadTexture（PNG → GPU）
│   │   ├── ui.hpp             # UIRenderer：像素坐标画矩形/贴图
│   │   ├── font.hpp           # Font：位图字体画字
│   │   └── outline.hpp        # OutlineRenderer：瞄准方块的黑线框
│   ├── world/
│   │   ├── block.hpp          # Block 枚举 + isSolid / isOpaque
│   │   ├── block_textures.hpp # Tile 枚举 + tileOf / tileUV
│   │   ├── chunk.hpp          # Chunk（16³）+ rebuildMesh + 双网格
│   │   ├── noise.hpp          # Perlin + fbm
│   │   ├── terrain.hpp        # heightAt/hash2/isTreeBase/plantTrees/generateTerrain
│   │   ├── world.hpp          # World + ChunkCoord + floorDiv/floorMod
│   │   └── save.hpp           # saveWorld / loadWorld（二进制 + RLE）
│   └── player/
│       ├── player.hpp         # Player + collides + moveAxis + UpdatePlayer + inWater
│       ├── raycast.hpp        # raycast（小步射线）
│       └── inventory.hpp      # placeableBlocks / blockName / Hotbar
├── shaders/
│   ├── basic.vert / basic.frag    # 位置+颜色，第 09 章被描边框返聘
│   ├── chunk.vert / chunk.frag    # 位置+UV+亮度，含雾和昼夜
│   └── ui.vert / ui.frag          # 像素坐标 → NDC
├── assets/textures/           # atlas.png / font.png（米雅生成）
├── include/                   # glad、GLFW、glm、stb_image.h
├── lib/                       # glfw3.lib
└── CMakeLists.txt
```

## 依赖

| 名字 | 用途 |
|------|------|
| CMake | 构建 |
| MSVC / Visual Studio | 编译 |
| GLFW | 开窗、键鼠输入 |
| OpenGL 3.3 Core | GPU 绘图（驱动自带） |
| GLAD | OpenGL 函数加载 |
| GLM | 向量矩阵 |
| stb_image | 读 PNG（06 章起） |
| `<filesystem>` | 存档目录（C++17，15 章起） |

## 核心数据模型

```cpp
enum class Block : uint8_t {
    Air = 0, Grass, Dirt, Stone, Log, Leaves,
    Sand, Water, Planks, Glass, Cobble, Bricks, Snow, Gravel
};
// 两个独立判断，语义不同：
isSolid(b)   // 挡身体 → 水不算（能游泳、准星穿水）
isOpaque(b)  // 挡视线 → 水和玻璃都不算（面剔除用）

struct Chunk {
    static constexpr int N = 16;
    Block blocks[N*N*N];        // 4096 格，一维数组
    bool dirty;                  // 数据变了要重建网格
    GLuint vao, vbo;             // 不透明网格
    GLuint waterVao, waterVbo;   // 水网格（分开，最后画）
};
// 顶点格式：x,y,z, u,v, light —— 6 个 float

class World {
    uint32_t seed;
    Perlin noise;
    unordered_map<ChunkCoord, unique_ptr<Chunk>, ChunkCoordHash> chunks;
};
```

## 关键常量

| 常量 | 值 | 出处 |
|------|-----|------|
| `Chunk::N` | 16 | 区块边长 |
| 地面高度 | `40 + e*24`（40~64） | terrain.hpp `heightAt` |
| 噪声缩放 | `* 0.01f` | 100 格变一个样，山才宽 |
| `SEA_LEVEL` | 44 | 海平面 |
| 种树概率 | `hash2 % 40 == 0` | 约 1/40 列 |
| 树干高 | 4~6 | `4 + hash2>>8 % 3` |
| 加载半径 | 4 区块（横）/ ±2（竖） | 64 米 |
| 重力 | 32 m/s² | MC 原版数值 |
| 起跳初速 | 9 m/s | 刚好跳上 1 格 |
| 玩家箱子 | 0.6×1.8×0.6，眼高 1.62 | MC 原版数值 |
| 走路速度 | 4.3 m/s（飞行 10） | |
| 碰撞/射线步长 | 0.05 m | 防隧穿 |
| 挖掘距离 | 8 米 | 原版约 4.5~5，教程放宽 |
| 雾 | start 44 / end 62 | 配合 64 米加载半径遮丑 |
| 一天长度 | 240 秒 | `DAY_LENGTH` |
| 夜间最低亮度 | 0.15 | 「月光」，不至于全黑 |
| 存档魔数 | `"OMC1"` | 格式变了要升 OMC2 |

## 主人实现与教程的差异（已核实）

主人不是照抄，做了个人化调整。**这些是主人的选择，不是 bug**：

- 命名：`UpdatePlayer`（大驼峰）、`hitOK`
- 存档路径：`save/world.dat`（教程写的 `saves/`）
- 种子默认 2026（教程 2024）
- **UI 尺寸全面放大**：HUD 字号 64（教程 16）、标题 140（教程 48）、
  `SLOT` 120（教程 44）、背包 `CELL` 110（教程 52）、按钮 520×80（教程 300×44）
- 暂停菜单按钮文字仍叫 "QUIT TO TITLE"，但已经接了 `saveWorld`（教程改叫 "SAVE AND QUIT"）
- 主循环里 `raycast` 在 `Playing || Paused` 分支的开头就调用（教程建议只在 Playing 里调）
- 主循环有一处**嵌套了两次相同的 `if (gState == Playing || gState == Paused)`**（648 行文件的第 277 和 286 行）—— 冗余但无害

## 第 16 章末尾的自选作业（主人未做）

> 把 `gTimeOfDay` 也写进存档 —— 格式变了，记得把魔数升成 `OMC2`，并处理旧存档。

代码里 `gTimeOfDay` 确实还没进存档。这是留给主人的收尾题。

## 已知技债（第 17 章列出，建议优先偿还）

1. **跨 Chunk 面剔除**（05/11 章记账）：`rebuildMesh` 越界查邻居时当空气，
   边界处生成了埋在地下的隐形面、水下多余的水面。
   解法：给 `rebuildMesh` 传 `World&`，越界查真邻居；邻居生成后要把已建好的这块标脏
2. **Chunk 卸载**（05 章记账）：只加载不卸载，飞太远内存会涨。
   移除时记得 `glDeleteBuffers` 释放显存
3. **放水挖不掉**（13 章记账）：射线穿水，所以左键选不中水。
   解法：做「桶」物品，或给 raycast 加「是否命中水」模式
