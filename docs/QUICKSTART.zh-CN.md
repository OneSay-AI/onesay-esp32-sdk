# 快速入门：在ESP32-S3-BOX-3上与AI Agent对话

[English](QUICKSTART.md) | [简体中文](QUICKSTART.zh-CN.md)

使用[`examples/box3_agent_call`](../examples/box3_agent_call)参考示例，将ESP32-S3-BOX-3接入OneSay AI Agent，作为Agent的麦克风和扬声器进行实时语音对话。

## 工作方式

1. 账号所有者创建**设备**（Device）及其麦克风**音频源**（Source），并一次性授予该设备**长期委托**（Standing Delegation）。
2. 开发板读取NVS中的Agent预设（`agent_prof`，值为`call`），调用`onesay_esp32_device_agent_call_start`发起通话，再调用`onesay_esp32_device_agent_call_connect_audio`加入专属房间。
3. OneSay将AI Agent派发进入房间。LiveKit按加入令牌权限自动订阅Agent音轨，开发板响起提示音后即可开始双向语音对话。

## 准备工作

- **ESP32-S3-BOX-3**开发板和USB数据线。
- **ESP-IDF v6.0.2**（按乐鑫[v6.0.2快速入门](https://docs.espressif.com/projects/esp-idf/zh_CN/v6.0.2/esp32s3/get-started/index.html)安装），并在已激活ESP-IDF环境的终端中操作（`. $IDF_PATH/export.sh`，Windows下运行`export.ps1`或`export.bat`）。
- **`idf-component-manager==3.1.2`**（`python -m pip install idf-component-manager==3.1.2`），以及`PATH`中可用的`patch`工具（供`setup_codec_board.py`使用）。
- 已开通Agent额度与设备发起通话能力的**OneSay账号和项目**。

## 1. 配置设备与长期委托

在OneSay控制台或通过[OneSay API](https://developers.onesay.com/zh-CN/docs/reference/api/)完成以下准备：

1. 创建**设备**（Device），记下`dev_id`、`prj_id`、`penv_id`、`app_id`、麦克风音频源ID（`src_id`）及一次性激活码。
2. 调用`POST /device-provisioning/exchange`（携带`Idempotency-Key`请求头）或在固件中调用`onesay_esp32_control_exchange_provisioning`兑换一次性激活码，并妥善保存返回的设备密钥。
3. 将设备密钥文本编码为十六进制字符串（供NVS写入）：

   ```bash
   python -c "import sys; print(sys.argv[1].encode().hex())" "$SECRET"
   ```

4. 以设备所有者身份为该设备创建长期委托（`POST /devices/{device_id}/standing-delegations`，需完成所有者用户同意）。

## 2. 克隆并初始化工程

在已激活ESP-IDF 6.0.2环境的终端中，将参考示例复制到仓库外的新目录，并安装SDK组件：

```bash
git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git
cd onesay-esp32-sdk
cp -r examples/box3_agent_call ~/my_call
git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git ~/my_call/components/onesay
cd ~/my_call
python -m pip install idf-component-manager==3.1.2
python setup_codec_board.py
```

`setup_codec_board.py`会下载`tempotian/codec_board`、校验其SHA-256哈希，并应用ESP-IDF 6兼容补丁。

**其他地域节点（可选）：** 省略NVS中的`environment`键时，固件默认使用SDK内置的生产环境地址（`ONESAY_ENVIRONMENT_PRODUCTION`）。如需连接其他地域节点，请在运行`idf.py set-target`之前将两个地址追加到`sdkconfig.defaults`，并在NVS中将`environment`设为`0`：

```text
CONFIG_ONESAY_CUSTOM_CONTROL_API_URL="https://..."
CONFIG_ONESAY_CUSTOM_REALTIME_URL="wss://..."
```

不要在之后通过`idf.py menuconfig`修改这两个地址——修改`sdkconfig`会脱离SDK清单重新解析依赖。如需更改自定义地址，请删除`sdkconfig`、`dependencies.lock`和`build`，修改`sdkconfig.defaults`后重新执行`idf.py set-target esp32s3`。

## 3. 配置并烧录NVS

示例从NVS命名空间`onesay_board`读取凭据、Wi-Fi配置和Agent预设。复制`nvs.example.csv`为`nvs.csv`（切勿提交`nvs.csv`，其中以明文保存密钥），填入Wi-Fi信息、十六进制`dev_secret`、资源ID（`dev_id`、`prj_id`、`penv_id`、`app_id`、`src_id`），并添加Agent预设行：

```csv
agent_prof,data,string,call
```

`call`是设备所在环境的实时AI Agent的预设，也是OneSay目前提供的唯一预设；其他值会被拒绝，返回`resource_not_found`。设置`agent_prof`后，无需填写`room_id`、`rtc_app_sess`、`rtc_conn_dlg`和`key_rtc_conn`。

生成并烧录NVS分区：

```bash
python make_nvs.py nvs.csv nvs.bin
python -m esptool --chip esp32s3 write-flash 0x9000 nvs.bin
```

`make_nvs.py`会校验文件中没有残留占位符且`dev_secret`为合法十六进制；任何失败都会清理`nvs.bin`，防止写入无效镜像。用于量产硬件时，请自行启用ESP-IDF的NVS加密和Flash加密。

## 4. 开发板配置要点

示例默认配置包括：

| 配置项 | 值 | 作用 |
| --- | --- | --- |
| 应用分区 | 3 MB（`partitions.csv`） | 容纳包含音频与回声消除的固件（约2.1 MB） |
| 主任务栈 | 20 KiB | 在主任务上执行中枢API TLS握手 |
| RTC信令任务栈 | 8 KiB（`ONESAY_RTC_SIGNALING_TASK_STACK_SIZE`） | 处理LiveKit信令帧 |
| PSRAM | 开启（`CONFIG_SPIRAM_FETCH_INSTRUCTIONS=y`） | 存放编码器栈并保障实时音频调度 |
| 串口日志级别 | `WARN` | 避免日志泄露地址或标识符，仅输出结构化摘要行 |

可通过可选的NVS键`spk_volume`调整扬声器音量（`0`–`100`，默认`70`），避免回声消除参考信号削波。

## 5. 构建、烧录与对话

```bash
idf.py set-target esp32s3
idf.py build
idf.py -p <port> flash monitor
```

1. 上电后，开发板自动连接Wi-Fi、同步可信UTC时间、上报设备能力并向OneSay发起AI Agent通话。
2. **等待提示音响起后再说话。** 在首次收到Agent音频之前（最长75秒），麦克风发送静音以防首句丢失。
3. **通话中按`BOOT`键挂断**（`"end":"button"`）；摘要行打印后，**再次按`BOOT`键**即可直接发起下一通通话，无需重启开发板。

每通通话结束都会输出一行不含敏感内容的JSON摘要：

```text
ONESAY_AGENT_CALL {json}
```

摘要包含各步骤状态、结束原因、`first_audible_ms`、渲染计数、插话计时及堆/栈指标，不包含ID、凭据或音频内容。

## 常见问题

| 现象 | 常见原因与排查 |
| --- | --- |
| 联网前即拒绝启动 | 配置不完整或缺少NVS键——查看`ONESAY_BOARD_CONFIG {json}`中的`missing_keys` |
| 30秒后Wi-Fi连接失败 | 查看`ONESAY_BOARD_WIFI_FAIL {json}`中的`hint`、`reasons`和`rssi`——详见[`examples/box3_agent_call/README.zh-CN.md`](../examples/box3_agent_call/README.zh-CN.md) |
| 发起通话时返回`server_error` | 错误码为`resource_not_found`时，检查Agent预设（`agent_prof`应为`call`），并确认开发板有处于活动状态的麦克风音频源；其他错误码请根据`server_error`检查长期委托、设备能力上报或项目额度 |
| 已连接但听不到Agent声音 | 检查长期委托及`spk_volume`设置 |
| 通话结束并带有`end_reason` | OneSay结束了通话（例如`budget_exceeded`、`delegation_revoked`或`quota_exceeded`）；问题解决后按`BOOT`发起新通话 |

## 下一步

- [ESP32-S3-BOX-3参考示例README](../examples/box3_agent_call/README.zh-CN.md)
- [与板级解耦的`agent_call`示例](../examples/agent_call/README.zh-CN.md)
- [组件参考（英文）](COMPONENT.md)
- [OneSay API参考](https://developers.onesay.com/zh-CN/docs/reference/api/)
- [OneSay JavaScript SDK](https://github.com/OneSay-AI/onesay-js-sdk)
