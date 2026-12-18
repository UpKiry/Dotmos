# Dotmos 开发交接

你正在维护一个已有用户安装的 PetUI 气象站。用中文与用户沟通。当前随仓库交付的基线是 1.1.0。开始前先读 [README](README.md)，按需查 [开发手册](docs/DEVELOPMENT.md) 和 [架构与数据契约](docs/ARCHITECTURE.md)。无需读取原聊天或用户机器上的历史记忆。

## 从这里开始

1. 在仓库根目录执行 `git status -sb` 和 `git log -3 --oneline`。保留用户尚未提交的改动。版本号查 `package/component.json`，已发布文件是根目录 `Dotmos.hachiapp`。
2. 本机若有 PetUI 技能，读取 `~/.agents/skills/petui/SKILL.md` 和对应参考。使用 Pet Manager 提供的 `~/.claw-pet/authoring/petui`，可用环境变量 `PETUI` 指定等效入口。不要把 SDK、个人路径或凭据复制进仓库。
3. 运行 `make check` 建立基线。无 PetUI 时 `make replay` 只能检查已交付版本。无历史标签时无法做旧版迁移测试。说明实际跑过的范围。

## 按改动找文件

| 改动 | 入口 | 回归检查 |
|---|---|---|
| 导航、切页、全局颜色与设置 | app.c、package/buttons.json | game.trace、make screens |
| 点阵、天气图与曲线 | src/ui.h、src/sprites.h、tools/art.py | make art、make check、make screens |
| 日期、节气、月相 | src/astro.h | 跨日、月界、2024 至 2040 年边界 |
| IP 定位、手动地点、电脑配置 | src/config.h、src/location.h、package/pc/wasm-config.json | tests/run.mjs、make migration |
| HTTPS、缓存、字段单位 | src/net.h、src/model.h、package/runtime/widget.json | tests/fixtures、make check、make migration |

## 必须保留的行为

- 单地点、中国境内、免密钥免费方案，设备独立运行、全程静音。用户已移除独立 Mac 定位助手。IP 仅估算城市，必须经用户确认，不自动替换已保存位置。预警不可用时不可声称当地无预警。
- 640×480 原生画布，默认 60 秒回主页，设置和定位流程例外。新页面或明显视觉改动先展示原尺寸设计供确认。键位提示跟随实际映射，不占用系统 SW3。
- 真机曾出现透明精灵竖向拖影和单位问号。保留不透明背景、逐行编码、自绘箭头和单位符号。对比 [主屏](docs/screens/home.png) 与 [七日](docs/screens/week.png)。
- 不直接编辑 `src/generated/`。保留组件 ID `dotmos`、旧配置兼容和缓存迁移。不要用真实所在地、私人 IP、Token 或定位日志做样本。
- 根目录 `app.c`、`game.trace`、`package/` 为 Pet Manager 项目入口。普通开发只生成 `build/`。实际发布时再更新版本、运行帧封面和根目录安装包，勿把原始设计稿用作最终封面。

## 交付前

跑 `make check`，涉及存储时追加 `make migration`。涉及显示时跑 `make screens` 并人工查看相关页面。检查 `git diff --check`。分别说明本地校验、模拟回放、本地库发布、设备同步、真机结果。当前最值得补的是 1.1.0 在目标板上的 IP 识别、区县确认、断电恢复与旧配置升级证据。用户没有要求发布时不要自动更改本地组件库。
