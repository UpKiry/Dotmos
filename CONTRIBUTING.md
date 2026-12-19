# 参与 Dotmos 开发

## 报告问题

请在 [Issues](https://github.com/UpKiry/Dotmos/issues) 写明组件版本、设备型号、固件和 Pet Manager 版本，注明是真机还是桌面回放。列出起始页面、按键顺序、预期和实际表现。联网问题请补充设备时钟是否准确、上次成功更新时间和重启后的表现。

请用公开示例坐标复现。提交前遮盖真实位置、IP、设备标识和凭据，不要上传完整诊断包或组件库。

## 提交改动

1. Fork 仓库，从 main 新建分支。先读[开发手册](docs/DEVELOPMENT.md)和[架构与数据契约](docs/ARCHITECTURE.md)。
2. 只有 Node.js、make 和 unzip 时可运行 `make replay` 检查已发布安装包。验证源码改动需安装 Pet Manager 并运行 `make check`。
3. 修改配置、存档或缓存时运行 `make migration`，需要 v1.0.2 标签。修改显示时在 macOS 运行 `make screens`，检查 640×480 原图。调整图形请编辑 tools/art.py，再运行 `make art`。
4. 运行 `git diff --check`。在 Pull Request 中说明改动原因、复现步骤、执行过的检查与尚未验证的设备行为。界面改动请附前后截图。

普通贡献无需发布到本地组件库或替换根目录安装包。请保留组件 ID 和旧配置兼容性，勿提交 SDK、个人配置或 build/ 产物。
