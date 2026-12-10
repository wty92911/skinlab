<div align="center">

<img src="app/icons/128x128.png" width="72" alt="SkinLab">

# SkinLab

**英雄联盟客户端数据结构与渲染流程的学习研究项目**

[![CI](https://github.com/wty92911/skinlab/actions/workflows/ci.yml/badge.svg)](https://github.com/wty92911/skinlab/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/wty92911/skinlab?include_prereleases&label=release)](https://github.com/wty92911/skinlab/releases)
[![License: PolyForm Noncommercial](https://img.shields.io/badge/license-PolyForm%20Noncommercial%201.0.0-c96442)](LICENSE)
![Platform](https://img.shields.io/badge/platform-Windows%2011%20x64-5e5d59)

简体中文 · [English](README.en.md)

<img src="docs/images/screenshot.jpg" width="760" alt="SkinLab 界面（浅色 / 深色）">

</div>

> [!WARNING]
> **请在使用前阅读：**
> - SkinLab 是个人学习与研究项目，源码公开，用于研究游戏客户端如何组织角色数据、如何在渲染线程刷新模型。它**不是商业换肤软件，也不提供任何付费服务**。
> - 外观改动只在你的电脑本地生效，其他玩家看不到。
> - 修改游戏内存**违反《英雄联盟》用户协议，可能导致账号受到处罚**。本项目**不提供任何免封保证**，风险由使用者自行承担。
> - 体验之后如果喜欢某款皮肤，**请在游戏内购买官方正版**，支持游戏的持续开发。
> - **禁止任何商业使用**，详见[许可](#许可)。
> - 本项目与 Riot Games、腾讯无关，亦未获其认可或赞助。“英雄联盟”及相关名称、美术资源归其各自所有者。

## 功能

- **无限视距（实验性）**：每次接入默认关闭。勾选底栏的“启用无限视距”后可用滚轮拉远镜头，取消勾选恢复原限制。关闭 SkinLab 时也会尝试恢复。未接入或未识别到视距特征时复选框置灰。实际镜头效果仍待训练模式验证。该功能可能影响对局公平，存在账号处罚风险。

- **自动识别**：进入对局后自动识别当前英雄，无需手动选择进程或输入 PID。
- **点选即生效**：皮肤以原画卡片展示，支持搜索与按稀有度筛选；点击即在本地切换，可一键恢复原皮。
- **记住选择**：按英雄保存上次成功选择的皮肤／炫彩，下次进入对局自动应用；正常退出仍恢复本局原皮，点击“恢复原皮”会清除该英雄的记忆。
- **炫彩**：带炫彩的皮肤卡片右上角显示色点与款数。选中皮肤后，英雄卡下方展开色板，悬停可预览炫彩模型（官网有图时），点选即切换。炫彩有独立编号，与普通皮肤共用同一条更新流程。
- **终极形态**：已适配的终极皮肤选中后，英雄卡下方出现形态切换栏。
- **武器与华洛**：女帝卡特琳娜、MVP T1 厄运小姐的武器可正常显示；奎因 R 飞行中的华洛随皮肤更新，落地后重新 R 也会同步。
- **DJ 娑娜 终极天后**：补齐形态配置初始化，Q/W/E 技能特效已在训练模式确认恢复；三种主题形态的切换仍待适配。
- **变身与召唤物**：豹女、蜘蛛、纳尔、龙女、克烈的已适配形态随皮肤同步；提莫蘑菇、发条魔球与蚂蚱等已适配召唤物共用更新与恢复流程，发条放球后的本体模型层也随皮肤同步。
- **自动接入**：连接时解析当前游戏的代码特征与英雄数据，兼容的小更新可直接接入，无需等待版本白名单更新。
- **退出即还原**：关闭窗口时先恢复原皮并停止会话；正常停止后，同一局重新打开即可再次接入。<kbd>Insert</kbd> 显示／隐藏窗口。
- **单窗口运行**：重复启动会提示 SkinLab 已在运行，并显示原窗口，不建立第二个会话。
- **浅色／深色主题**跟随系统。

元素使拉克丝提供十种元素形态，选中皮肤后可在英雄卡下方手动切换。目录中的皮肤和炫彩均可直接点选；皮肤卡只展示稀有度、炫彩数量和可切换形态。

适配按具体机制逐项验证，目录可选择不代表所有特殊行为均已适配。MVP T1 女枪 R 后自动换枪和三套 W 特效轮换仍待适配，其他范围与限制见 [适配说明](docs/ADAPTATION.md) 和 [待办](docs/TODO.md)。

换肤刷新已避开会重载技能槽的资源通知，以减少冷却显示及进化／武器技能状态被覆盖的问题；螳螂、厄菲留斯仍待训练模式回归。蚂蚱已有被动罩子等持久特效可能暂时沿用旧外观。

## 下载

从 [Releases](https://github.com/wty92911/skinlab/releases) 下载 `SkinLab_*_x64-setup.exe`。每个版本的说明突出当前已验证的游戏版本，并列出皮肤目录版本和变更记录，附带 `SHA256SUMS.txt` 用于校验。

当前已验证游戏版本：**16.23.843.7614（国服）**。接入时自动解析当前游戏代码与英雄数据，兼容的小更新无需等待版本白名单更新。

16.24.845.8005 的接入校验已修复并确认帧线程接入；卡兹克点选切肤已通过，恢复与进化外观仍待训练模式回归，详见适配说明。

- 系统要求：**Windows 11 x64**。根据此前测试，**Windows 10 无法使用**。
- 启动时需要管理员权限（与游戏进程权限一致才能接入）。
- 安装包未做代码签名，Windows 可能提示“未知发布者”。由于程序会向游戏进程加载组件，部分安全软件可能报毒；请自行判断，可阅读源码或自行构建。

## 工作原理

```
SkinLab.exe ──stdin/stdout JSON──▶ skinlab-observe-host.exe ──共享内存命令──▶ 游戏内 skinlab-observe.dll
   (Tauri UI + 控制器)                (校验版本、加载组件)                   (特征扫描、DX11 帧线程刷新)
```

1. 通过本机 Live Client 接口（`127.0.0.1:2999`）识别当前英雄。
2. 读取游戏文件的 SHA256，确保控制器与 host 连接的是同一份文件；版本清单仅作参考，不作为接入白名单。
3. 组件在游戏进程内对代码段做特征扫描，解析出本地玩家、角色数据栈、皮肤编码参数等位置，全部唯一且回读一致才继续。
4. 换肤命令在游戏的渲染（Present）线程上执行：写入编码后的皮肤编号并调用数据栈刷新。

游戏更新后的适配方法见 [`docs/ADAPTATION.md`](docs/ADAPTATION.md)。

## 从源码构建

需要 Rust stable 1.90+（MSVC）、x64 MinGW-w64 g++ 和 Node.js。

```powershell
git clone https://github.com/wty92911/skinlab.git
cd skinlab
cargo xtask native     # 编译原生组件到 out/session/
cargo xtask verify     # 用自建 WARP 窗口做端到端检查，不连接游戏
cargo run -p skinlab   # 开发运行
```

PowerShell 构建入口也可用 `scripts/build-session.ps1`，内部调用同一条 `cargo xtask native` 流程。已有对局载入旧 DLL 时，使用 `powershell -NoProfile -ExecutionPolicy Bypass -File scripts/build-session.ps1 -Bundle session-dev1` 构建到新目录；开发运行与 `cargo xtask verify` 会读取 `out/current.json` 指向的新产物。安装包构建使用 `out/session/`。

同局调试更新：先正常关闭 SkinLab 并确认还原成功，再构建新 bundle、执行 `cargo xtask verify`，重新运行开发版即可。兼容的帧桥接口会在原帧线程交接新组件逻辑，旧 DLL 保持驻留；接口不兼容或旧会话恢复失败时才需下一局。详见适配说明。

Windows 开发构建继承终端权限，连接游戏时请从管理员终端运行；正式发布版仍在启动时请求管理员权限。

在 macOS / Linux 上也可以开发界面和控制器：`cargo run -p skinlab` 默认进入演示模式（内存后端，不启动任何进程）。更多见 [CONTRIBUTING.md](CONTRIBUTING.md)。

## 项目结构

| 路径 | 内容 |
| --- | --- |
| `crates/skinlab-core` | 皮肤目录、已适配构建、Live Client 解析、host 协议、错误分类（纯逻辑） |
| `crates/skinlab-session` | 游戏发现、构建校验、host 进程驱动、自动接入状态机 |
| `app/` | Tauri 2 外壳与界面（`app/ui`，原生 HTML/CSS/JS） |
| `xtask/` | 原生构建、fixture 验证、目录更新、发版 |
| `native/` | C++ host、会话 DLL、DX11 帧桥接、特征扫描、WARP 测试窗口 |
| `data/` | 随版本发布的皮肤目录与已适配构建 |
| `docs/` | 适配说明、后续计划 |

## 许可

本项目以 [PolyForm Noncommercial License 1.0.0](LICENSE) 发布：**源码公开，可用于学习、研究、个人非商业用途；禁止任何商业使用**，包括但不限于售卖、付费分发、收费代装、捆绑推广或作为付费服务的一部分。转发或修改须保留 `LICENSE` 中以 `Required Notice:` 开头的声明。

> 该许可限制了商业用途，因此按 OSI 的定义它属于“源码公开（source-available）”而非严格意义上的开源许可。

如需商业授权，请不要使用本项目。

## 致谢

- 皮肤名称与编号来自腾讯英雄联盟官网公开数据；原画按需从官网 CDN 加载，炫彩色板颜色在生成目录时取自 [CommunityDragon](https://communitydragon.org)。仓库不包含任何游戏美术资源。
- 早期研究参考了社区中公开的本地换肤实现思路。
