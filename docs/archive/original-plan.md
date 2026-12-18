> 此文件记录最初的实施计划，命令和目录已变化。请使用 [开发手册](../DEVELOPMENT.md)。

# Dotmos Implementation Plan

Goal: 将 DESIGN.md 的单地点气象站实现为有界 WASM，通过 Pet Manager 原生工具交付。
Architecture: C 头文件分离预报快照、绘制与历法，异步 HTTPS，设备本地持久化。用 Node 实例化成品模块回放真实响应，官方解释器验证 trace。

- [x] 获取郑州样例 HTTPS，检查时区、字段、缺失与响应预算，记录服务限制。
- [x] model.h 定义快照和共享绘制接口，app.c 处理按键、配置、时间、自动返回。无数据须显示未知。
- [x] ui.h 绘制主屏、预报、详情和状态，astro.h 计算历法。用历史日期和负温数据验证。
- [x] net.h 解析独立服务，按位置隔离缓存。检查断网和抑制重试。
- [x] package 生成元数据，petui build app.c package Dotmos.hachiapp 后 verify-wasm、profile-wasm、validate。回放主操作并截取真实帧替换封面。
- [x] petui publish 后检查本地库与使用说明，列出无法真机验证项。
