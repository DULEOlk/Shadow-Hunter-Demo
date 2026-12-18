# 暗影猎人试玩项目

这是 Unreal Engine 5.6 第三人称战斗原型。

## 项目库

GitHub 仓库：https://github.com/DULEOlk/Shadow-Hunter-Demo

本地交付目录：`ShadowHunter_Submission`

## 演示视频

- `演示视频/暗影猎人试玩演示.mp4`
- `演示视频/暗影猎人试玩演示.mkv`

## 运行项目

1. 使用 Unreal Engine 5.6 打开 `Demo_005.uproject`（首次打开会提示重新编译 C++ 模块，选择"是"）
2. 编译 `Demo_005Editor`（需要 Visual Studio 2022 并安装"使用 C++ 的游戏开发"工作负载，MSVC 14.38 工具链）
3. 运行训练场
4. 左键短按攻击，长按束缚，右键派影或召回，E 使用影子技能，R 重置

> 注意：项目路径必须全英文。请克隆到不含中文的路径（例如 `D:\Projects\Shadow-Hunter-Demo`）。
> Unreal 的 MSVC 编译工具链无法处理中文路径，会导致编译失败、项目打不开。

## 内容

- 可玩的 Unreal 项目
- 暗影猎人角色与战斗策划文档
- 移动、动作、武器和暗影表现设计
- 验收清单与提交说明
- 演示视频

## 克隆仓库

```powershell
git clone https://github.com/DULEOlk/Shadow-Hunter-Demo.git
```

克隆后直接运行第 1 步即可（`Binaries/`、`Intermediate/` 等生成目录已由 `.gitignore` 排除，首次打开时自动重新生成）。
