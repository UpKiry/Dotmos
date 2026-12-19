# 本地开发与发布

从 [项目首页](../README.md) 了解用户流程，从 [架构说明](ARCHITECTURE.md) 了解状态与持久化。当前版不需要 npm install、pip install 或后端服务。

## 1. 获取完整工作副本

已有工作区时直接进入根目录。首次从 GitHub 获取源码请保留完整历史及标签，下载源码 ZIP 无法直接运行旧版迁移测试。

```sh
git clone https://github.com/UpKiry/Dotmos.git
cd Dotmos
git status -sb
git tag --list
make doctor
make check
```

如使用离线交接文件，把第一条命令换成 `git clone Dotmos.bundle Dotmos`。离线 bundle 自带历史，克隆出来的 origin 指向该文件。它不会接收推送。无需为本地开发创建远端。只有源文件副本时仍能构建，迁移用例还需要旧标签或另一份旧安装包。

## 2. 环境与命令

已验证环境为 macOS arm64、Pet Manager 的 PetUI 0.1.308、Python 3.15.2、Node.js 26.10.0、make、unzip。截图另外使用 Apple Swift、AppKit 与 sips。上述是验证版本，未逐个测试最低版本。

先在 Pet Manager 打开「组件中心」，检查 `$HOME/.claw-pet/authoring/petui` 是否存在。若工具安装在其他路径，执行 `export PETUI="/完整路径/petui"`。Makefile 还接受 PYTHON、NODE 覆盖。项目不自带 hachi.h，工具在编译时提供。技能可用时查阅 ~/.agents/skills/petui/ 下的 SKILL.md、references/hachiapp.md、references/component-network.md、sdk/hachi.h。

| 命令 | 做什么 | 主要结果 |
|---|---|---|
| make doctor | 查询工具及版本 | 终端输出 |
| make replay | 无 PetUI 环境下回放根目录已发布包 | build/reports/release-replay.log |
| make build | 比对生成文件，执行官方构建 | build/Dotmos.hachiapp |
| make check | doctor、构建、校验、按键回放、预算、兼容性、安装预演、Node 测试与带数据探针 | build/reports/ |
| make migration | 从 v1.0.2 启动旧实例，验证旧配置和天气缓存的离线恢复，再做升级预演 | migration.log、upgrade.json |
| make screens | 构建并回放，导出 640×480 图及 64×48 缩略图 | build/screens/ |
| make compare | 按解包后的文件内容对比根目录包和新包，忽略 ZIP 时间 | 文件名差异或 WASM SHA-256 |
| make art | 重新生成受版本管理的图形头文件 | src/generated/art.h |

普通目标不会发布、同步、刷新外部样本或覆盖根目录包。make compare 只用于预期发布内容不变的重构或发布前一致性检查。功能改动出现差异是正常的。测试命令共享 build/frames，请依次运行，不要在同一工作区并发执行多个回放。

### 缺少 Pet Manager 时

```sh
make replay
# 有另一个 1.0.2 安装包时也可启动迁移测试
LEGACY=/path/to/previous.hachiapp node tests/run.mjs Dotmos.hachiapp
```

这两条仅运行已编译包。测试新 C 代码必须用 PetUI 重新编译。指定其他候选包时把路径作为 tests/run.mjs 的首个参数。

## 3. 测试如何解读

- [game.trace](../game.trace) 是唯一活动的官方回放，按包中实体映射与触点验证页面、设置和触屏反馈，包含 `observe`、`event 1/2/3` 与 `appeared`/`unchanged` 断言。正常预览没有真实数据。若更改首屏、导航或文案，检查 trace 及 tests/profile.py 中注入样本后的起始步骤。
- [tests/run.mjs](../tests/run.mjs) 直接加载包内 WASM，模拟时钟、实体键、触点、持久化与异步 HTTPS。覆盖手动配置空态与异常态、旧坐标/缓存迁移、清除位置、24 小时游标、自动返回、温标、缓存恢复、多种天气、AQI 边界，以及十字滑动、底栏点按、逐小时慢拖/快滑/取消和设置行点按。输出的 build/frames/*.json 是绘图指令。Node 回放无法测出固件指令成本或真机手感。
- [tests/moon.mjs](../tests/moon.mjs) 同样加载包内 WASM，回放一个完整朔望月（每 4 小时取帧）和首页夜间晴天，核对生成表与界面月相：360 档亮度、亮点数四舍五入等于显示百分比、上下弦镜像、满/新月无缺格，以及首页和日月页同相位同掩码。
- [tests/profile.py](../tests/profile.py) 临时编译带公开响应的测试模块，执行官方解释器预算检查。它按源代码中的 network() 调用点注入，编译体积和页数可能比成品大。禁止发布探针。成品预算看 build/reports/budget.json，探针看 probe.log。若出现 nearLimit，先核对具体调用及所属页面。
- [tools/render.swift](../tools/render.swift) 在 Mac 上合成回放指令。看负温、超过两位的温度、长地区名、缺测、雨雪、月相、AQI 与 PM 单位、底栏和小缩略图。不要用截图证明设备联网成功。
- [tests/fixtures](../tests/fixtures) 是固定样本，有时间与天气断言。显式运行 `sh tools/sample.sh` 会用示例坐标访问天气和空气服务，写入 build/live/。替换样本前检查时间、字段、数据许可与相关断言。请勿使用个人定位。
- 修改图形或按键后先 make art。离线行政区划表和生成脚本已在 1.3.0 移除；组件只接受电脑端手填地区名称与经纬度，不要重新引入 IP 定位或地区名称查坐标。原始农历生成脚本未随库提供。

## 4. 发布与回退

1. 核实发布范围，更新 package/component.json 版本，保留 id。执行 make check、make migration、make screens。检查所需页面，确认静音与设备能力。用本次真实模块回放的代表帧替换 package/pc/cover.png，不含私人信息。按需更新 docs/screens。
2. 封面替换后重新执行 make check。检查兼容性和体积。将通过测试的 build/Dotmos.hachiapp 复制到根目录再执行 make compare。将源码、必要的生成文件、封面与同版本发布包一起提交。
3. 仅在要发布到本地组件库时执行以下命令。确认「我的组件」版本，核对本地 selected/dotmos.json 和正式 library 下对应版本。不要手工改库。发布到本地不等于社区发布。

```sh
"${PETUI:-$HOME/.claw-pet/authoring/petui}" publish Dotmos.hachiapp
```

4. 在 Pet Manager 核对 USB 或受信 Wi-Fi 连接与固件能力，用户点击「保存并同步」。只在目标板上实测后记录结果。版本标签仅在确认对应提交后创建，不移动旧标签。
5. 要取出原发布包又不改工作树，可用 `git show v1.1.0:Dotmos.hachiapp > /tmp/Dotmos-v1.1.0.hachiapp`。回退二进制不会自动还原旧存储结构。保留用户配置，先在测试设备验证降级。

### 真机验收清单

- 新装后确认主页显示「请到电脑端设置所在地」，此时不发送任何天气请求；电脑端手动填写地区名称、纬度和经度后，设备约 5 秒内读取并开始请求。分别测试名称留空、过长名称、缺少一个坐标、越界坐标和清空三个字段的提示；确认不会请求 ipwho.is 或地区查询。
- 电脑端依次测试地区名称、坐标、温标、主题与动效配置。升级测试先在 1.1.0/1.2.0 保存位置及缓存，再用当前版（1.4.1）断网启动；旧版只保存地区名称而没有坐标时，应提示到电脑端补填经纬度。1.0.2 的离线迁移仍由 make migration 覆盖。
- 已配置有效地点时，另测改为缺失或越界坐标。设置页应提示配置无效，天气继续使用原地点；三个位置字段全部清空后才停止请求。随后填入有效坐标，核对新地点与缓存隔离。
- 核对主页与详情页的 AQI 数值、等级、颜色和缺测提示；与官方数据有差异是预期情况，界面须保持“模型浓度估算”的说明。
- 拔掉 USB，关闭电脑，等到至少一次天气刷新，核对数据时间、断网标识、重连与重启缓存。核对实体键、短渐显和月亮竖条问题。
- 触屏前核对实际设备握手 `widgetPointer=p4-pointer-v1` 与 `touchInput.ready=true`。逐项测试：主页四向快滑与对应方向、各子页只朝主页方向滑动、底栏点按与按住反色、逐小时列点选、慢拖左右方向与手指一致、慢拖预览与提交、快滑回主页不提交、滑出/CANCEL 恢复，以及设置点行确认、说明页点按返回、未设置主页点设置；同时确认全部实体键路径仍可用。桌面触摸回放不能替代方向、偏移、手感与快速输入验证。
- 记录设备型号、固件版本、组件版本、通过或失败及复现步骤。诊断资料先去掉 IP、精确坐标、设备标识和凭据。
