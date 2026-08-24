# 附录 A 素材规格清单 —— 每张图、每个声音的完整需求表

**米雅**

主人，这一份是主人的**采购清单**喵。

上个项目立绘、贴图是米雅生成的。这次由主人准备美术素材；
第 5 章使用的 **`Shot_01.png` / `Shot_02.png` 已经到位**，道具和敌弹不再需要占位色块。
第 24～31 章使用的 **17 张像素卡面与 `card_item.png` 也已经到位**，无需再画占位卡。

所以这份清单，是主人（或者主人约的画师、找的素材站）**自己找素材时的规格书**。
米雅在这儿的角色，是把每张图、每个声音的**规格**给主人列清楚，免得主人找回来尺寸/格式不对。

**别忘了：整个游戏是日文的**（见 README 全局约定）——
立绘上如果有文字、UI 图上如果有字，都该是日文；台词字体用日文字体。

**⚠️ 两条硬规矩，先记住：**

1. **所有图必须是带透明通道（Alpha）的 32 位 PNG**（背景图除外）。
   没有 Alpha 通道，立绘就是一个方块、道具就带黑边 —— 第 6、8 章那些「png 没带 Alpha」的坑全在这里。
2. **教程全程可以用占位图跑通。** 第 22 章采用中立/左飞/右飞三张静态状态图；三张图必须使用相同画布和锚点，不要求序列帧。
   这是主人前面十三章「素材路径全写在数据里」的回报喵。

---

## 一、图片（`Assets/Images/`）

### 已有的（工程自带，主人不用管）

| 文件 | 现状 | 教程中的用途 |
|------|------|--------------|
| white.png | 266×243 白图 | 万能色块：判定点/血条/对话框/画框/压暗层，**千万别删** |
| Player.png | 自机 | 第 1 章起显示为 72×72 |
| Enemy.png | 敌人 | 杂鱼/中型怪共用（建议后期分开） |
| bullet.png | 自机弹 | 第 1~4 章也暂作敌弹；第 5 章起敌弹改用 `Shot_01.png` |
| Danmaku/Shot_01.png | 敌弹图集 | 第 5 章起用白色玉弹子图 + `color` 染色 |
| Danmaku/Shot_02.png | 道具/定向弹图集 | 第 5 章使用左上角 4 格道具；第 13 章可启用下方箭形弹 |
| Title.png | 1536×1024 | 第 18 章按宽高比裁切并缓慢平移，不直接拉伸变形 |
| Pause.png | 1536×1024 | 旧 `pause.cpp` 的背景；当前实际暂停 UI 在 `game.cpp` |
| BoomFX.png | 896×576 | 14 列 × 9 行、单格 64×64；第 17 章先播放第 0 行 14 帧 |
| card/card_*.png | 17 张、统一 512×768 | 第 25 章随机三选一时按 `CardId` 调用；像素风竖卡、无内嵌文字 |
| card/card_item.png | 透明方形 PNG | 第 24 章由指定 BOSS 掉落，显示为 54×54；拾取后增加一次抽卡机会 |
| Player/orb_red.png | 64×64 透明 PNG | `Shot_01.png` 的红色阴阳玉裁片；作为僚机持续自转 |
| Player/orb_blue.png | 64×64 透明 PNG | `Shot_01.png` 的蓝色阴阳玉裁片；结界卡围绕玩家公转并自转 |

> **米雅特别提醒：`white.png` 是全书的贴身法宝**（第 1 章的白图染色大法）。
> 判定点、血条、对话框、画框、压暗层、Bomb 闪白 —— 全靠它。**删了半本教程都跑不了喵。**

### 需要新增的

| 文件 | 建议尺寸 | 用途（哪章开始） | 制作要点 |
|------|----------|------------------|----------|
| bg_stage1/2/3.png | 864×1008（或任意） | 关卡背景（第 6 章） | **上下边缘无缝**。GIMP/PS：滤镜→位移(offset)竖移一半→修补接缝（斩接缝妖用） |
| bg_cloud.png | 任意 | 近景云层（第 6 章） | 稀疏半透明云，大片透明区域 |
| ReimuNormal.png | ~700×950 | 灵梦立绘·普通（第 8 章） | 显示为 460×620，人物居中偏下，背景全透明 |
| ReimuAngry.png | 同上 | 灵梦立绘·不爽 | 同一构图**只改表情**（差分的意义） |
| Boss1/2/3 战斗图 | 任意透明画布 | BOSS 机体（第 9、22 章） | 保持原宽高比，以 `BossDef::size` 作为显示高度 |
| Boss1~3Normal/Angry.png | ~700×950 | BOSS 立绘 × 表情差分 | 同灵梦规格 |
| hitbox.png | 64×64 | 判定点（第 2 章可选） | 白色圆点 + 红圈，中心对齐 |
| frame.png（可选） | 1920×1080 | 装饰画框（第 6 章） | 弹幕区位置镂空（透明），盖在四块矩形位置 |
| Player/player_neutral/left/right.png | 三张同尺寸透明 PNG | 自机飞行状态（第 22 章） | 中心和脚底锚点一致；不是序列帧 |
| Enemy/zako_neutral/left/right.png | 三张同尺寸透明 PNG | 杂鱼飞行状态（第 22 章） | 根据实际水平位移切图 |
| Enemy/mid_neutral/left/right.png | 三张同尺寸透明 PNG | 中型怪飞行状态（第 22 章） | 与杂鱼体型可区分 |
| Character/BossN/boss_neutral/left/right.png | 每位 BOSS 三张 | BOSS 战斗状态（第 22 章） | 允许非方形，绘制时保持源图比例 |
| Character/BossN/cutin.png | 建议约 1024×1536 | 符卡切换立绘（第 21 章） | 右侧渐入/停留/退出，透明背景 |
| bullet_warning.png（可选） | 4帧横排 | 变向/启动前预告（第 15 章） | 0.35~0.6秒闪亮或膨胀，不能只靠颜色 |

### 卡片素材固定映射（第 24～31 章）

| CardId | 文件 |
|---|---|
| `kCardHoming` | `card/card_homing.png` |
| `kCardBarrier` | `card/card_barrier.png` |
| `kCardFreeBomb` | `card/card_free_bomb.png` |
| `kCardMagicShield` | `card/card_magic_shield.png` |
| `kCardDanmakuEnergy` | `card/card_danmaku_energy.png` |
| `kCardMindsEye` | `card/card_minds_eye.png` |
| `kCardFocusPower` | `card/card_focus_power.png` |
| `kCardSpellEnergy` | `card/card_spell_energy.png` |
| `kCardCloseMagician` | `card/card_close_magician.png` |
| `kCardLuckyBalloon` | `card/card_lucky_balloon.png` |
| `kCardTimeStop` | `card/card_time_stop.png` |
| `kCardMiniHakkero` | `card/card_mini_hakkero.png` |
| `kCardWrongAnswer` | `card/card_wrong_answer.png` |
| `kCardLuckyCharm` | `card/card_lucky_charm.png` |
| `kCardShuttle` | `card/card_shuttle.png` |
| `kCardYasha` | `card/card_yasha.png` |
| `kCardSuperBomb` | `card/card_super_bomb.png` |

17 张卡面的画布、边框与像素密度已经统一。替换其中一张时仍要保持 **512×768、2:3、正面视角、无文字**；日文名称由游戏 Font 绘制，不能烧进 PNG。

### 立绘差分的偷懒技巧

**米雅**

整张重画太贵喵。通行做法：**身体一张 + 表情小图若干**，游戏里叠着画
（先画身体，再画脸盖上去）。

我们第 8 章的系统「一张差分一个文件」也**完全够用** —— 复制底图、改表情、导出，
三张脸就是三个文件。

> 上个项目米雅用 PowerShell + System.Drawing 生成过素材。
> 这次的立绘更适合手绘或约稿，但**占位阶段**主人复制 `Player.png` 改名就行，别卡在美术上喵。

---

## 二、声音（`Assets/Sounds/`，现有引擎支持 WAV 与 MP3）

| 文件 | 时长建议 | 风格 |
|------|----------|------|
| bgm_title.wav | 1~2 分钟循环 | 静谧、和风 |
| bgm_stage1/2/3.wav | 按实际曲目 | 三关道中音乐；第 19 章在开场对话后启动 |
| bgm_boss1/2/3.wav | 按实际曲目 | 三关 BOSS 音乐；第 20 章在战前对话结束后切换 |
| se_shot.wav | <0.1s | 轻、软（每秒播十几次，**必须不吵**）|
| se_enemydie.wav | ~0.3s | 破裂声 |
| se_playerdie.wav | ~0.5s | 重爆炸，**要痛** |
| se_bomb.wav | ~1s | 轰鸣 + 上扬 |
| se_item.wav | <0.15s | 清脆叮咚 |
| se_graze.wav | <0.1s | 金属薄叮（密集连响要好听）|
| se_spell.wav | ~0.8s | 仪式感（钟声/刀鸣）|
| se_ok.wav | <0.2s | 菜单确认 |
| P.mp3 | 现有素材 | 第 29 章迷你八卦炉启动，只在按 C 的第一帧播放一次 |
| breaking.mp3 | 现有素材 | 第 29 章护盾破碎与可见清弹；持续清弹期间不能逐帧重播 |

> **米雅的音量心法**（第 12 章）：**音量 ∝ 重要性 ÷ 频率。**
> 高频的射击声要轻，重要的被弹声要痛。这张表的「风格」列已经暗示了这一点喵。

**⚠️ BGM 找【标注「ループ対応 / seamless loop」的曲子**，
否则循环点会有「咔哒」—— 第 12 章那位接缝妖的回声形态。

**格式转换**：任何素材拖进 Audacity → 文件 → 导出 → **WAV(Microsoft) 16-bit PCM**。
（改后缀是没用的，第 12 章说过喵。）

---

## 三、素材来源与授权（重要，主人务必读）

**米雅**

主人，这一节米雅要收起卖萌，认真说喵。**二次创作有红线，踩了会给自己惹麻烦。**

1. **自绘/自作**：最干净。像素风用 Aseprite，立绘用任何绘画软件。

2. **免费素材站**（使用前**逐个确认**授权条款）：
   - 音效：効果音ラボ（soundeffect-lab.info）、魔王魂（maou.audio）
   - BGM：DOVA-SYNDROME、魔王魂；东方风同人授权曲注意作者规约
   - 图：いらすとや不适合游戏；东方二创素材社区有大量「素材向」立绘/弹幕图，
     **看清「可用于二次创作游戏」的授权**

3. **🚫 红线（不可协商）**：
   - **不要**解包任何东方正作提取贴图/音乐/音效
   - 东方角色的二创请遵守**《东方 Project 二次创作指引》**（上海爱丽丝幻乐团官方公布）：
     非营利或符合规定的同人贩售、标注二创身份等
   - 发布时在说明文件里写明**素材出处与作者**

> 复习 README：**我们 1:1 复刻的是【系统与手感】，不是素材。**
> 系统随便抄，素材要授权喵。

---

## 四、替换素材的姿势

**米雅**

所有素材路径都写在各模块 `Initialize` 或数据表（`stagedata.cpp`）里。

**替换 = 同名覆盖文件，或改一行路径字符串。**

> **任何素材替换都不需要动逻辑代码喵。**
>
> 如果主人发现「换个背景居然要改 `game.cpp` 的逻辑」——
> **那说明有路径散落在逻辑里了，把它提到数据表去。**
>
> 这是第 11 章「内容与引擎分离」的日常体检：**内容的改动，永远只碰内容文件。**
