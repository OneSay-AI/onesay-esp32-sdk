# RTC冒烟测试示例

[English](README.md) | [简体中文](README.zh-CN.md)

完整字段说明请见[英文README](README.md)。

本ESP-IDF应用在带PSRAM的ESP32-S3开发板上端到端检查OneSay SDK：先执行一次语音任务，再建立一次RTC音频会话并按本地配置发送测试数据包（由加入令牌的`canPublishData`权限授权，不发额外中枢API请求）。

## 配置

实现`onesay_rtc_smoke_configure`。在其返回`ONESAY_OK`前，网络与可信UTC时间必须就绪。切勿将密钥硬编码进源码。运行结束会打印一行不含敏感内容的JSON摘要。

## 构建

示例为独立工程模板：复制到新目录，同步`voice_button`源文件，并将SDK放入`components/onesay`。在已激活ESP-IDF 6.0.2环境的终端中运行：

```bash
cd ~
[ -d onesay-esp32-sdk ] || git clone --branch v0.1.11 https://github.com/OneSay-AI/onesay-esp32-sdk.git
[ -d ~/my_app ] || cp -r onesay-esp32-sdk/examples/rtc_smoke ~/my_app
cp onesay-esp32-sdk/examples/voice_button/main/voice_button.c onesay-esp32-sdk/examples/voice_button/main/voice_button.h ~/my_app/main/
[ -d ~/my_app/components/onesay ] || git clone --branch v0.1.11 https://github.com/OneSay-AI/onesay-esp32-sdk.git ~/my_app/components/onesay
cd ~/my_app
python -m pip install idf-component-manager==3.1.2
idf.py set-target esp32s3
idf.py build
```

该命令安装`idf-component-manager` 3.1.2并默认按生产环境构建（配置中选择`ONESAY_ENVIRONMENT_PRODUCTION`使用SDK内置地址）。如需连接其他地域节点，请在运行`idf.py set-target`前于`sdkconfig.defaults`中追加`CONFIG_ONESAY_CUSTOM_CONTROL_API_URL`和`CONFIG_ONESAY_CUSTOM_REALTIME_URL`，并选择`ONESAY_ENVIRONMENT_CUSTOM`。

**RTC需要PSRAM。** 独立镜像约1.2 MB，可适配默认的1500 KiB单应用分区表；接入板级音频与Wi-Fi代码后请使用更大的分区表，并在板级默认配置中启用PSRAM。

## 运行

```bash
idf.py -p <port> flash monitor
```

请保持串口日志为`WARN`级别，避免记录地址或标识符。
