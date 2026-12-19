# 第三方数据与工具

- 天气预报及测试样本来自 [Open-Meteo](https://open-meteo.com/)，空气质量数据来自 [Copernicus Atmosphere Monitoring Service (CAMS)，经 Open-Meteo 提供](https://open-meteo.com/en/docs/air-quality-api)。数据按 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 署名使用。Dotmos 对数值做取整、汇总、AQI 估算与点阵绘制，部分回放场景采用合成数据。复用数据或截图时请保留来源和修改说明。
- [免费 API 使用条款](https://open-meteo.com/en/terms)单独约束接口调用。源码的 MIT 授权不提供商业 API 使用权。
- 历史版本中的地区坐标与 Doto 字形分别保留其版本内的许可说明，当前安装包不使用这两项资源。

## 农历与节气

[src/astro.h](src/astro.h) 中的历法边界根据 [lunar-python](https://github.com/6tail/lunar-python) 生成。下列许可来自[上游项目](https://github.com/6tail/lunar-python/blob/master/LICENSE)。

```text
MIT License

Copyright (c) 2020 6tail

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
