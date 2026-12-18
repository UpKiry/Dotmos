# Dotmos 1.0.2 · 免密钥版

[安装包](Dotmos.hachiapp) · [主屏](runtime-shots/home.png) · [七日](runtime-shots/week.png) · [逐小时](runtime-shots/hour.png) · [日月](runtime-shots/astro.png)

## 安装与使用

1. Pet Manager → 组件中心 → 我的组件，刷新并选择 Dotmos。已通过 petui publish 发布到本机，版本标识为 0734ea337019b540。其他电脑可导入 Dotmos.hachiapp。
2. 通过 USB 或受信 Wi-Fi 检查目标设备能力，选择「保存并同步」。需要 640×480 WASM、组件网络、设备时钟与组件凭据存储，WASM 模块 131013 字节，固定 2 页内存。请在设备上配置 Wi-Fi 并校准时间。
3. 首次打开按 SW1 选地区。上下选行，左右调整省、市、区县，SW1 保存，SW2 取消。开启精确坐标后可调整经纬度和步长。电脑端也可在组件详情填写「地区,纬度,经度」，例如 郑州金水区,34.8000,113.6700，使用英文逗号、不加空格。以实际所在地替换示例值。只保存一个地点。中国境内使用，坐标仅做范围检查，不做国界判定。地区库较旧，遇到区划变化请核对坐标。
4. 主屏向左查看日月、农历与节气，向右查看七日预报，向下查看气象详情，向上查看预警可用状态。预报页上下切换七日、逐小时与降水，逐小时页左右移动游标。SW1 返回主屏，SW2 打开设置。默认 60 秒回主屏，配置时不自动返回。退出依设备全局设置。组件静音。
5. 设置可切换自动、浅色和深色，开关微动，调整自动返回时长或立即刷新。出现连接失败时检查设备 Wi-Fi、日期、固件能力和两个服务域名的可达性。Mac 关闭后运行依赖固件直接联网。当前仅在组件运行时请求，关闭组件后不后台轮询。

## 数据源选择

- [Open-Meteo 免费条款](https://open-meteo.com/en/terms)允许非商业用途，低于每天 10000、每小时 5000、每分钟 600 次。实况与七日合并每 15 分钟一次，逐小时和颗粒物每小时请求，持续运行约 144 次 HTTP 请求/日，另有手动刷新与失败重试。请求次数不等同于服务商加权计量。无可用性保证。
- [预报](https://open-meteo.com/en/docs)和[空气质量](https://open-meteo.com/en/docs/air-quality-api)来自 Open-Meteo 与 CAMS 模型，依据 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 做取整、汇总和可视化。经纬度通过 HTTPS 发送至 api.open-meteo.com 和 air-quality-api.open-meteo.com。今日降水为小时降水概率最大值，降水量为毫米，PM2.5、PM10 为微克/立方米。无中国 AQI、当地预警或分钟级预报。天气预警请继续以当地发布为准。
- [和风天气](https://dev.qweather.com/docs/configuration/api-host/)使用每个账号专属域名，PetUI 要求打包时声明固定源，暂未接入。[彩云预警](https://docs.caiyunapp.com/weather-api/v2/v2.6/5-alert.html)不在免费赠送范围。
- 地区参考点来自 [geo-region-coords](https://github.com/pyecharts/geo-region-coords)，许可见 location_data.h。农历与节气表依据 [lunar_python](https://github.com/6tail/lunar-python)，支持 2024–2040 年。日出日落使用天气源，月相、月出月落为近似计算，月球按八个阶段绘制。

## 本地测试

运行 ~/.claw-pet/authoring/petui build app.c package Dotmos.hachiapp。执行 validate、verify-wasm 和 profile-wasm，使用根目录 game.trace。官方解释器预览没有网络。python3 tests/profile.py 用临时测试模块注入公开响应检查预算。node tests/run.mjs 在成品模块上用模拟宿主回放 tests 下的实测响应，另以合成天气测试图形分支。swift tests/render.swift home week hour astro detail settings location rain offline 生成桌面绘制帧。封面来自实测响应的 home 帧，文字使用 macOS 字体，真机字形可能不同。

已验证本地组件库选中记录、WASM 一致性和干净库安装预演。实际设备能力未上报，未验证真机同步、断开电脑联网、凭据持久化、按键手感与动效帧率。完整交互设计见 DESIGN.md，以本文记录的免密钥版能力为准。

## 1.0.2 导航和 Mac 定位助手

底栏的红色箭头是摇杆方向。主屏左看日月、上查预警状态、下看详情、右看预报。逐小时页面左右换时刻，上下换预报类型。设置、位置页的 SW1 和 SW2 从包内绑定生成。改变按键定义后先执行 python3 art.py 再构建。

Mac 可以使用[附近的 Wi-Fi 信息](https://support.apple.com/en-cn/guide/mac-help/mh35873/mac)定位。PetUI 0.1.308 未向 WASM 暴露周围接入点或系统位置，桌搭子本身不自动定位，不使用 IP 猜测地区。

1. 打开工作区内的 [Dotmos Location.app](Dotmos%20Location.app)，点击「获取位置」，允许 macOS 定位。此工具为当前 Mac 本地编译和签名，其他 Mac 可运行 sh mac/build.sh 重新生成。
2. 让 Mac 与桌搭子位于同一地点，核对地区及定位精度，必要时修正地名。修改文字只影响显示名称，不会改变坐标。无法定位或误差过大时可改用设备端手动设置。
3. 点「复制配置」，粘贴到 Pet Manager 的 Dotmos 所在地字段，保存并同步。工具不会自动操作 Pet Manager。剪贴板内容包含经纬度。更换地点时重新获取即可，不需要保持助手运行。

仓库的 v1.0.1 标签保留原始可运行版本。可用 git show v1.0.1:Dotmos.hachiapp > Dotmos-1.0.1.hachiapp 导出旧包。
