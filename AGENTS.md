# Dotmos 开发交接

你正在维护一个已有用户安装的 PetUI 气象站。用中文与用户沟通。当前随仓库交付的基线是 1.4.1。开始前先读 [README](README.md)，按需查 [开发手册](docs/DEVELOPMENT.md) 和 [架构与数据契约](docs/ARCHITECTURE.md)。无需读取原聊天或用户机器上的历史记忆。

## 从这里开始

1. 在仓库根目录执行 `git status -sb` 和 `git log -3 --oneline`。保留用户尚未提交的改动。版本号查 `package/component.json`，已发布文件是根目录 `Dotmos.hachiapp`。
2. 本机若有 PetUI 技能，读取 `~/.agents/skills/petui/SKILL.md` 和对应参考。使用 Pet Manager 提供的 `~/.claw-pet/authoring/petui`，可用环境变量 `PETUI` 指定等效入口。不要把 SDK、个人路径或凭据复制进仓库。
3. 运行 `make check` 建立基线。无 PetUI 时 `make replay` 只能检查已交付版本。无历史标签时无法做旧版迁移测试。说明实际跑过的范围。

## 按改动找文件

| 改动 | 入口 | 回归检查 |
|---|---|---|
| 导航、触屏、切页、全局颜色与设置 | app.c、package/buttons.json、package/component.json | game.trace、tests/run.mjs、make check、make screens |
| 点阵、天气图与曲线 | src/ui.h、src/sprites.h、tools/art.py | make art、make check、make screens |
| 日期、节气、月相 | src/astro.h、tests/moon.mjs | 跨日、月界、2024 至 2040 年边界、图数一致性 |
| 所在地与电脑配置 | src/config.h、package/pc/wasm-config.json | tests/run.mjs、make migration |
| HTTPS、缓存、字段单位 | src/net.h、src/model.h、package/runtime/widget.json | tests/fixtures、make check、make migration |

## 必须保留的行为

- 单地点、中国境内、免密钥免费方案，设备独立运行、全程静音。所在地只在电脑端组件详情手动填写地区名称、纬度、经度；设备没有位置选择页，不做 IP 自动定位，不按地区名称查坐标，不内置行政区划。旧坐标与缓存兼容，缺坐标的旧位置配置提示到电脑端补填。PetUI 的 WASM 宿主只提供管理端共享地区的天气摘要和 UV 结果，不开放地区名或经纬度读取；不要重新加入 IP 或离线区划绕过这个边界。已移除预警页，不得声称当地无预警；AQI 为模型浓度估算，不冒充官方数据。
- 640×480 原生画布，默认 60 秒回主页，设置流程例外。新页面或明显视觉改动先展示原尺寸设计供确认。键位提示跟随实际映射，不占用系统 SW3。
- 真机曾出现透明精灵竖向拖影和单位问号。保留不透明背景、逐行编码、自绘箭头和单位符号。对比 [主屏](docs/screens/home.png) 与 [七日](docs/screens/week.png)。
- 不直接编辑 `src/generated/`。保留组件 ID `dotmos`、旧配置兼容和缓存迁移。不要用真实所在地、私人 IP、Token 或定位日志做样本。
- 根目录 `app.c`、`game.trace`、`package/` 为 Pet Manager 项目入口。普通开发只生成 `build/`。实际发布时再更新版本、运行帧封面和根目录安装包，勿把原始设计稿用作最终封面。

## 交付前

跑 `make check`，涉及存储时追加 `make migration`。涉及显示时跑 `make screens` 并人工查看相关页面。检查 `git diff --check`。分别说明本地校验、模拟回放、本地库发布、设备同步、真机结果。当前最值得补的是目标板上的手动配置读取、清空位置、AQI 显示与缺测提示、断电恢复和旧配置升级证据。

## 版本与交付

- 小修补完成后递增修订号（如 1.3.0 → 1.3.1）；增补核心功能等完成后递增次版本号（如 1.3.x → 1.4.0）。先选定并写入 `package/component.json`，更新对应版本说明与相关运行截图。
- 每次完成并通过检查后，先提交改动，再运行 `petui publish build/Dotmos.hachiapp` 发布到用户本地组件库，最后交由用户测试。未获要求不要发布到社区；根目录 `Dotmos.hachiapp` 保持与已发布版本一致。
