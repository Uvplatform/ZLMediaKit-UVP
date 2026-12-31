<div align="center">

# ZLMediaKit-UVP · UVP-GB28181 官方配套流媒体分支

**基于 [ZLMediaKit/ZLMediaKit](https://github.com/ZLMediaKit/ZLMediaKit)（MIT License）持续同步构建的 UVP 媒体节点基线**

[![GitHub stars](https://img.shields.io/github/stars/Uvplatform/ZLMediaKit-UVP?style=flat-square)](https://github.com/Uvplatform/ZLMediaKit-UVP/stargazers)
[![License: MIT](https://img.shields.io/badge/License-MIT-3DA639?style=flat-square)](LICENSE)
[![Upstream: ZLMediaKit](https://img.shields.io/badge/Upstream-ZLMediaKit%20master-1F6FEB?style=flat-square)](https://github.com/ZLMediaKit/ZLMediaKit)

<p>
  <a href="https://github.com/Uvplatform/uvp-gb28181"><b>UVP-GB28181 主平台</b></a> ·
  <a href="https://gb28181.uvplatform.com">在线演示</a> ·
  <a href="https://uvplatform.com/">官网</a> ·
  <a href="https://gitee.com/Frank-Coding/ZLMediaKit-UVP">Gitee 镜像</a> ·
  <a href="./README_en.md">English</a>
</p>

</div>

> **分支说明与上游致谢**：本仓库是开源项目 [ZLMediaKit](https://github.com/ZLMediaKit/ZLMediaKit) 的 UVP 生态配套维护分支，用于保障 [UVP-GB28181](https://github.com/Uvplatform/uvp-gb28181) 绿色安装包、Docker 镜像与多媒体节点调度在 GB/T 28181 RTP/PS 收流、Hook 回调及协议互转上的版本基线一致与可复现构建。核心流媒体引擎全部归功于 ZLMediaKit 上游社区，遵循原始 MIT 许可证。

## UVP 开源生态全家桶

| 项目 | 角色 | 什么时候用 |
| --- | --- | --- |
| [UVP-GB28181](https://github.com/Uvplatform/uvp-gb28181)（[Gitee](https://gitee.com/Frank-Coding/uvp-gb28181)） | 国标上级平台（Go + Vue 3 + ZLM） | 需要一套可观测、开箱即用的 GB/T 28181-2016/2022 接入与管理平台 |
| [UVP GB28181 Sim](https://github.com/Uvplatform/uvp-gb28181-sim)（[Gitee](https://gitee.com/Frank-Coding/uvp-gb28181-sim)） | 手机端单设备模拟器（Android / iOS） | 手边只有手机、出差现场，扫码快速跑通注册 → 点播 → 回放全链路 |
| [UVP GB28181 Sim Desktop](https://github.com/Uvplatform/uvp-gb28181-sim-desktop)（[Gitee](https://gitee.com/Frank-Coding/uvp-gb28181-sim-desktop)） | 桌面端模拟器 + 万级压测工具（Rust + Tauri 2） | 办公室 / 机房长时间联调、215/216 多级目录、摸底上级平台承载上限 |
| [uvp-gb28181-openapi](https://github.com/Uvplatform/uvp-gb28181-openapi)（[Gitee](https://gitee.com/Frank-Coding/uvp-gb28181-openapi)） | OpenAPI v1 接入套件（121 接口 · Python/Java/Go + Postman/Apifox） | 业务系统、AI 视觉分析网关或指挥大屏免抓包对接国标平台 |
| **ZLMediaKit-UVP**（本项目） | 配套流媒体服务分支（基于 ZLMediaKit） | 需要与 UVP-GB28181 同步基线的流媒体节点源码构建与私有化定制 |

---

> 以下保留上游 **ZLMediaKit** 官方文档原文，供流媒体编译、API 与功能查阅：

[English](./README_en.md) | 简体中文

![logo](https://raw.githubusercontent.com/ZLMediaKit/ZLMediaKit/master/www/logo.png)

# 一个基于 C++11 的高性能运营级流媒体服务框架

[![license](https://img.shields.io/badge/license-MIT-green.svg)](https://github.com/ZLMediaKit/ZLMediaKit/blob/master/LICENSE)
[![linux](https://github.com/ZLMediaKit/ZLMediaKit/actions/workflows/linux.yml/badge.svg)](https://github.com/ZLMediaKit/ZLMediaKit/actions/workflows/linux.yml)
[![macos](https://github.com/ZLMediaKit/ZLMediaKit/actions/workflows/macos.yml/badge.svg)](https://github.com/ZLMediaKit/ZLMediaKit/actions/workflows/macos.yml)
[![windows](https://github.com/ZLMediaKit/ZLMediaKit/actions/workflows/windows.yml/badge.svg)](https://github.com/ZLMediaKit/ZLMediaKit/actions/workflows/windows.yml)
[![android](https://github.com/ZLMediaKit/ZLMediaKit/actions/workflows/android.yml/badge.svg)](https://github.com/ZLMediaKit/ZLMediaKit/actions/workflows/android.yml)
[![docker](https://img.shields.io/docker/pulls/zlmediakit/zlmediakit)](https://hub.docker.com/r/zlmediakit/zlmediakit/tags)

推一路流，就能用 RTSP、RTMP、HLS、HTTP-FLV、WebRTC、SRT 等协议播放。可以直接部署成服务器，也可以作为 SDK 嵌入你的程序。

**[文档](https://docs.zlmediakit.com/zh/)** | [安装教程](https://docs.zlmediakit.com/zh/tutorial) | [RESTful API](https://docs.zlmediakit.com/zh/guide/media_server/restful_api) | [Web Hook](https://docs.zlmediakit.com/zh/guide/media_server/web_hook_api) | [工作原理](https://docs.zlmediakit.com/zh/reference/architecture)

## 为什么用 ZLMediaKit

- **协议齐全，自动互转。** 直播、监控和实时通话的协议都能接入，不用为每种协议另搭一个服务。可以设成有人观看时才转换，节省 CPU。
- **用 API 控制。** 拉流、转推、录制、截图和踢人都有 [RESTful API](https://docs.zlmediakit.com/zh/guide/media_server/restful_api)。推流和播放的鉴权、上下线等事件，通过 [Web Hook](https://docs.zlmediakit.com/zh/guide/media_server/web_hook_api) 通知你的业务服务器。
- **单机承载高。** 在 4 核 8 线程的服务器上，[实测](https://docs.zlmediakit.com/zh/reference/test/performance_testing) 32,200 个 RTSP 播放只用了 235% 的 CPU（满载是 800%），码流为 200 kbps。
- **延时低。** 画面秒开，延时在 500 毫秒以内，[最低可达 100 毫秒](https://docs.zlmediakit.com/zh/reference/test/delay_test)。
- **WebRTC 功能完整。** 支持 WHIP、WHEP、simulcast、datachannel 和 P2P，单端口多线程，客户端换网络不断线。
- **断线重连和集群。** RTSP、RTMP 和 WebRTC 推流短暂中断后重连，观众无感知。观众可以先打开播放，等流上线。多台服务器可以组成溯源集群。
- **跨平台。** 支持 Linux、macOS、Windows、Android 和 iOS，支持 x86、ARM、RISC-V、MIPS、龙芯和申威。

## 支持的协议

| 协议 | 推流到服务器 | 服务器去拉流 | 播放 | 转推到其他服务器 |
| :-- | :-: | :-: | :-: | :-: |
| RTSP、RTSPS | ✅ | ✅ | ✅ | ✅ |
| RTMP、RTMPS | ✅ | ✅ | ✅ | ✅ |
| WebRTC（WHIP、WHEP） | ✅ | ✅ | ✅ | ✅ |
| SRT | ✅ | ✅ | ✅ | ✅ |
| GB28181、RTP（PS、TS、ES，ehome 只收不发） | ✅ | ✅ TCP 主动模式 | | ✅ |
| HTTP-FLV | | ✅ | ✅ | |
| HTTP-TS | | ✅ | ✅ | |
| HLS（TS） | | ✅ | ✅ | |
| HLS（fMP4）、DASH | | | ✅ | |
| HTTP-fMP4 | | | ✅ | |
| WebSocket（FLV、TS、fMP4） | | | ✅ | |

- 编码：H264、H265、AAC、G711、Opus、MP3、VP8、VP9、AV1。其他编码见[功能清单](https://docs.zlmediakit.com/zh/guide)。
- 录制成 MP4 和 HLS，MP4 可以点播并拖动进度。
- 表里没有的格式，可以用 FFmpeg 拉进来。

## 快速开始

1. 启动服务器：

   ```bash
   docker run -id -p 1935:1935 -p 8080:80 -p 8443:443 -p 8554:554 -p 10000:10000 -p 10000:10000/udp -p 8000:8000 -p 8000:8000/udp -p 9000:9000/udp zlmediakit/zlmediakit:master
   ```

2. 推一路测试画面，需要先安装 [FFmpeg](https://ffmpeg.org/download.html)：

   ```bash
   ffmpeg -re -f lavfi -i testsrc2=size=1280x720:rate=25 -f lavfi -i sine=frequency=440 -c:v libx264 -preset veryfast -pix_fmt yuv420p -g 50 -c:a aac -f flv rtmp://127.0.0.1/live/test
   ```

3. 另开一个终端播放：

   ```bash
   ffplay -rtsp_transport tcp rtsp://127.0.0.1:8554/live/test
   ```

同一路流也可以用其他协议播放，例如把下面的地址放进 VLC：

| 协议 | 地址 |
| :-- | :-- |
| RTMP | `rtmp://127.0.0.1/live/test` |
| HTTP-FLV | `http://127.0.0.1:8080/live/test.live.flv` |
| HLS | `http://127.0.0.1:8080/live/test/hls.m3u8` |
| HTTP-TS | `http://127.0.0.1:8080/live/test.live.ts` |

更多地址见[播放地址规则](https://docs.zlmediakit.com/zh/guide/media_server/play_url_rules)。用 WebRTC 播放要先设置 `rtc.externIP`，见 [WebRTC 使用说明](https://docs.zlmediakit.com/zh/guide/protocol/webrtc/webrtc_compilation_and_use)。

## 下载和安装

- **Docker：** `zlmediakit/zlmediakit:master` 跟随 master 分支更新。`zlmediakit/zlmediakit:master_py` 另外带有 Web 管理界面 [PyMKUI](https://github.com/ZLMediaKit/pymkui)。
- **编译好的程序：** 在 [issue #483](https://github.com/ZLMediaKit/ZLMediaKit/issues/483) 下载服务器和 SDK。
- **vcpkg：** 见[用 vcpkg 安装](https://docs.zlmediakit.com/zh/guide/install/install_zlmediakit_using_vcpkg)。
- **自己编译：** 见[安装教程](https://docs.zlmediakit.com/zh/tutorial)。

## 作为 SDK 使用

其他语言和程序可以调用 [C API](https://github.com/ZLMediaKit/ZLMediaKit/tree/master/api/include)。用 C++ 开发可以参考[测试程序](https://github.com/ZLMediaKit/ZLMediaKit/tree/master/tests)和[工作原理](https://docs.zlmediakit.com/zh/reference/architecture)。

## 谁在使用

- 开源项目：[wvp-GB28181-pro](https://github.com/648540858/wvp-GB28181-pro)、[AKStream](https://github.com/chatop2020/AKStream)、[FastBee](https://github.com/beecue/FastBee)、[osgverse](https://github.com/xarray/osgverse)、[srs-sip](https://github.com/ossrs/srs-sip)
- 芯片和开发板厂商的示例或文档：[瑞芯微](https://github.com/airockchip/rknn-toolkit2)、[地瓜机器人](https://github.com/D-Robotics/rdk_doc)、[嘉楠](https://github.com/kendryte/k230_rtos_docs)

出处和更多案例见[使用案例](https://docs.zlmediakit.com/zh/more/use_cases)。你也在用的话，欢迎到 [issue #511](https://github.com/ZLMediaKit/ZLMediaKit/issues/511) 留言。

配套的管理平台、播放器和各语言 SDK 见[合作项目](https://docs.zlmediakit.com/zh/more/collaborative_projects)。

## 闭源专业版

[专业版](https://github.com/xia-chu/zlmediakit-pro)在开源版的基础上增加了转码、JT1078、IPTV、S3 云存储、WebRTC 集群和 AI 推理等功能，详见[专业版介绍](https://docs.zlmediakit.com/zh/more/pro_edition)。

## 使用信息上报

程序启动 5 分钟后会用 HTTP 向 `report.zlmediakit.com` 发送一次使用信息，之后每小时一次，用来统计在线实例的数量。

- **发送：** 操作系统、CPU 架构、编译器、C++ 标准版本和编译类型、软件版本（含 git 提交、分支名和编译时间）、程序名、启动时间、编译时开启的功能、一个随机字符串，以及配置文件里 `[protocol]` 一节的全部内容，其中包括录像的保存路径。服务器还能看到来源 IP。
- **不发送：** 流名、播放地址、密钥和观众信息。
- **关闭：** 编译时加上 `-DDISABLE_REPORT=ON`。

## 参与和提问

- 问用法：先查[文档](https://docs.zlmediakit.com/zh/)和[常见问题](https://docs.zlmediakit.com/zh/guide/faq)，再到 [Discussions](https://github.com/ZLMediaKit/ZLMediaKit/discussions) 和其他用户交流。
- 报告 bug、建议功能：提交 [issue](https://github.com/ZLMediaKit/ZLMediaKit/issues/new/choose)。
- 报告安全漏洞：[私下提交](https://github.com/ZLMediaKit/ZLMediaKit/security/advisories/new)，不要公开。
- 提交代码：见[参与贡献](https://docs.zlmediakit.com/zh/contributing)。
- 付费咨询和其他联系方式：见[联系我们](https://docs.zlmediakit.com/zh/more/contact)。

## 授权协议

自有代码使用 [MIT 协议](./LICENSE)，并受 [NOTICE](./NOTICE) 中补充条款约束：须保留服务中 `title`、`Server`、`User-Agent` 等字段里的 `ZLMediaKit` 字样。

项目里有少量第三方代码使用其他协议，商用前请查看[依赖和版权说明](https://docs.zlmediakit.com/zh/reference/resources/dependency)，自行替换或移除。

## 致谢

感谢[老陈](https://github.com/ireader)的 [media-server](https://github.com/ireader/media-server)，本项目的 TS、fMP4、MP4 和 PS 封装都依赖它，老陈也多次给予关键的帮助。感谢[所有贡献者和支持者](https://docs.zlmediakit.com/zh/more/thanks)，以及提供 CLion 的 [JetBrains](https://jb.gg/OpenSourceSupport)。
