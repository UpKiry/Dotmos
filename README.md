# Dotmos 1.1.0 · 免密钥版

[安装包](Dotmos.hachiapp) · [主屏](runtime-shots/home.png) · [七日](runtime-shots/week.png) · [逐小时](runtime-shots/hour.png) · [日月](runtime-shots/astro.png)

## 安装与使用

1. Pet Manager → 组件中心 → 我的组件，刷新并选择 Dotmos。已通过 petui publish 发布到本机，版本标识为 b9808f31b0b1401e。其他电脑可导入 Dotmos.hachiapp。
2. 通过 USB 或受信 Wi-Fi 检查目标设备能力，选择「保存并同步」。需要 640×480 WASM、组件网络、设备时钟与组件凭据存储，WASM 模块 137941 字节，固定 2 页内存。请在设备上配置 Wi-Fi 并校准时间。
3. 新装首次打开会向 [ipwho.is](https://ipwhois.io/documentation) 发起 HTTPS 请求，按网络出口 IP 估算城市。代理、运营商和 USB 转发可能导致偏差。SW1 确认，向下拨动进入区县校正，SW2 取消。失败时 SW1 可手选。已设置地点时通过「设置 → IP 定位」重新查询。确认后保存为固定坐标，不持续跟踪。
4. 主屏向左查看日月、农历与节气，向右查看七日预报，向下查看气象详情，向上查看预警可用状态。预报页上下切换七日、逐小时与降水，逐小时页左右移动游标。SW1 返回主屏，SW2 打开设置。默认 60 秒回主屏，配置时不自动返回。退出依设备全局设置。组件静音。
5. 设置可切换自动、浅色和深色，开关微动，调整自动返回时长或立即刷新。出现连接失败时检查设备 Wi-Fi、日期、固件能力和服务域名的可达性。Mac 关闭后运行依赖固件直接联网。当前仅在组件运行时请求，关闭组件后不后台轮询。

## 数据源选择

- [Open-Meteo 免费条款](https://open-meteo.com/en/terms)允许非商业用途，低于每天 10000、每小时 5000、每分钟 600 次。实况与七日合并每 15 分钟一次，逐小时和颗粒物每小时请求，持续运行约 144 次 HTTP 请求/日，另有手动刷新与失败重试。请求次数不等同于服务商加权计量。无可用性保证。
- [预报](https://open-meteo.com/en/docs)和[空气质量](https://open-meteo.com/en/docs/air-quality-api)来自 Open-Meteo 与 CAMS 模型，依据 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 做取整、汇总和可视化。经纬度通过 HTTPS 发送至 api.open-meteo.com 和 air-quality-api.open-meteo.com。今日降水为小时降水概率最大值，降水量为毫米，PM2.5、PM10 为微克/立方米。无中国 AQI、当地预警或分钟级预报。天气预警请继续以当地发布为准。
- [和风天气](https://dev.qweather.com/docs/configuration/api-host/)使用每个账号专属域名，PetUI 要求打包时声明固定源，暂未接入。[彩云预警](https://docs.caiyunapp.com/weather-api/v2/v2.6/5-alert.html)不在免费赠送范围。
- 地区参考点来自 [geo-region-coords](https://github.com/pyecharts/geo-region-coords)，许可见 location_data.h。农历与节气表依据 [lunar_python](https://github.com/6tail/lunar-python)，支持 2024–2040 年。日出日落使用天气源，月相、月出月落为近似计算，月球按八个阶段绘制。

## 本地测试

运行 ~/.claw-pet/authoring/petui build app.c package Dotmos.hachiapp。执行 validate、verify-wasm 和 profile-wasm，使用根目录 game.trace。官方解释器预览没有网络。python3 tests/profile.py 用临时测试模块注入公开响应检查预算。node tests/run.mjs 在成品模块上用模拟宿主回放 tests 下的实测响应，另以合成天气测试图形分支。swift tests/render.swift home week hour astro detail settings location rain offline 生成桌面绘制帧。封面来自实测响应的 home 帧，文字使用 macOS 字体，真机字形可能不同。

已验证本地组件库选中记录、WASM 一致性和干净库安装预演。实际设备能力未上报，未验证真机同步、断开电脑联网、凭据持久化、按键手感与动效帧率。完整交互设计见 DESIGN.md，以本文记录的免密钥版能力为准。

## Pet Manager 原生配置

选择组件详情中的「Dotmos · 所在地与显示」。只保存一个位置。旧版单行位置与天气缓存会在设备上尝试迁移。建议先启动新版，再修改配置。

- 自动定位（公网 IP）会在设备上显示[城市确认](runtime-shots/ip.png)，仅在确认后采用新位置。按下方向进入[区县校正](runtime-shots/refine.png)。查询失败或境外出口时不自动覆盖旧地点。
- 地区名称填写「郑州市中原区」等市及区县名，不加省份。使用离线参考点。只填城市时采用首个区县的参考点。匹配失败时检查区划或手选。
- 精确坐标分别填写纬度、经度，建议使用十进制度数，地区名可选。仅检查坐标范围，不判定国界。
- 外观可选自动、浅色、深色。显示偏好可多选「关闭场景微动」与「使用华氏度」，默认微动及摄氏度。自动返回支持 30 秒、60 秒、3 分钟、关闭。
- 7 个配置字段和一个 444 字节天气快照共用 8 个凭据槽位。发布包不含个人坐标。配置界面和设备 HTTPS 直连仍需在实际设备验证。

本地 Git 保留 v1.0.1 和 v1.0.2。测试跨版本迁移可运行 git show v1.0.2:Dotmos.hachiapp > /tmp/Dotmos-prev.hachiapp 后执行 LEGACY=/tmp/Dotmos-prev.hachiapp node tests/run.mjs。
