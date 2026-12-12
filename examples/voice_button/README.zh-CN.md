# 语音按钮示例

[English](README.md) | [简体中文](README.zh-CN.md)

完整字段说明请见[英文README](README.md)。

本ESP-IDF应用演示纯语音任务（听写）流程。它以`components/onesay`引入OneSay组件，仅包含公开的OneSay头文件，本身不包含GPIO、麦克风驱动或网络传输实现。

## 配置

实现`onesay_voice_button_configure`：提供设备凭据的安全读取与擦除回调、设备与项目ID、已授权音频源与房间、就绪的网络与可信UTC时间、经过校验的证书，以及输出16 kHz单声道16位PCM的回调。默认实现会在打开连接前返回`ONESAY_ERR_AUTH`。采集、GPIO、I2S、编解码器与回声消除由固件侧提供。

## 构建

示例为独立工程模板：复制到新目录并将SDK放入`components/onesay`，在已激活ESP-IDF 6.0.2环境的终端中运行：

```bash
cd ~
[ -d onesay-esp32-sdk ] || git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git
[ -d ~/my_app ] || cp -r onesay-esp32-sdk/examples/voice_button ~/my_app
[ -d ~/my_app/components/onesay ] || git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git ~/my_app/components/onesay
cd ~/my_app
python -m pip install idf-component-manager==3.1.2
idf.py set-target esp32s3
idf.py build
```

该命令安装`idf-component-manager` 3.1.2并默认按生产环境构建（配置中选择`ONESAY_ENVIRONMENT_PRODUCTION`使用SDK内置地址）。如需连接其他地域节点，请在运行`idf.py set-target`前于`sdkconfig.defaults`中追加`CONFIG_ONESAY_CUSTOM_CONTROL_API_URL`和`CONFIG_ONESAY_CUSTOM_REALTIME_URL`，并选择`ONESAY_ENVIRONMENT_CUSTOM`。

## 运行

```bash
idf.py -p <port> flash monitor
```

请保持串口日志为`WARN`级别，避免记录地址或标识符。
