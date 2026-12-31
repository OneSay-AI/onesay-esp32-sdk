# 更新日志

[English](CHANGELOG.md) | [简体中文](CHANGELOG.zh-CN.md)

## 0.2.0（预览版）

### 破坏性变更

- **`onesay_rtc_rpc_policy_config_t`新增`agent_callers_only`（结构体大小变更）**。设为`true`时，只有正在房间内的Agent可以调用您的RPC方法，其他调用方会收到固定的应用错误，处理函数不会运行。默认为`false`：任何有权发送数据的参与者都可以调用，与以前相同。SDK最多同时识别四个Agent。以下请求也会被拒绝：在LiveKit房间中隐藏的Agent发出的请求、通过LiveKit服务端API发出的请求，以及设备尚未从房间得知Agent加入时到达的首个请求。该成员位于结构体末尾，结构体大小随之改变：请重新编译固件，并用`{0}`初始化结构体，让未设置的成员保持关闭。
- **`max_request_ids`不再限制可执行的RPC请求次数**。在0.1.13及更早版本中，`onesay_esp32_rtc_configure_rpc_receive`的每份配置最多接受`max_request_ids`个请求，每个房间最多64个，之后的请求全部拒绝。现在每个房间的请求次数不限。SDK始终记住最近64个请求编号，不会再次执行已记住的编号；`max_request_ids`仍须为1到64，但不再起其他作用。如果您的固件把它设为1，让某个动作只执行一次，请把这项检查移到处理函数中。隔了64个更新的请求之后再次到达的旧请求会再执行一次，因此不能重复的动作也需要自行检查。

### 新增

- **通用自定义设备工具组件（`onesay_device_tools`）与参考示例（预览目录）**。在SDK预览目录中新增可复用组件`onesay_device_tools`（参数边界校验与保留工具名校验）以及两套参考示例：`examples/device_tools_175c`（Waveshare ESP32-S3-Touch-AMOLED-1.75C）和`examples/device_tools_serial_printer`（示例层ESC/POS串口热敏打印驱动，核心SDK不包含任何打印机代码）。在服务端开放自定义设备工具前，这些预览文件暂不包含在公开发布归档中。
- **整通通话持续接收`lk.transcription`实时字幕流**。SDK支持在整通通话期间持续接收`lk.transcription`数据流，并改用单调时钟跟踪数据流与RPC过期状态，修复系统时钟回拨导致接收中断的问题。
- **`startDeviceAgentCall`新增房间容量已满错误码`capacity_busy`**。当无可用房间位置时返回`capacity_busy`，开发板示例会准确上报该错误码。
- **BOX-3参考示例新增可选AI语音状态标签（`CONFIG_ONESAY_AI_VOICE_LABEL`）**。`examples/box3_agent_call`增加Kconfig选项`CONFIG_ONESAY_AI_VOICE_LABEL`（`"on"`或`"off"`）；开启`"on"`时按条件引入用于ILI9342C屏幕的`espressif/esp_lcd_ili9341`（`==2.1.0`），并同步更新`THIRD_PARTY_NOTICES.md`。
- **受测组件版本锁与构建防漂移检查**。`idf_component.yml`固定此前开放的24个传递RTC依赖，使全部33个受测RTC组件版本全部锁定；`third_party/idf_compat/tested_components.cmake`与`components.cmake`在构建时自动比对`dependencies.lock`并在版本漂移时中止构建。

### 变更

- **`AgentExecution`的`playback`字段已停用并恒为`null`**。线协议保留该字段以兼容早期固件，但取值恒为`null`。
- **明确限定RTC目标芯片文档范围**。文档明确将RTC目标限定为带PSRAM的ESP32-S3（当前已构建并测试的目标；ESP32-P4尚未构建或测试）。

### 修复

- **传输层、自定义环境与BOX-3音频修复**。WebSocket传输拒绝未知URL；选择`ONESAY_ENVIRONMENT_CUSTOM`且未配置地址时按失败关闭（fail-closed）拦截；消除发布构建中`src/rtc/rpc_owner.c`的未使用日志标签编译告警；修复`examples/box3_agent_call`的麦克风静音键读取（`BSP_MUTE_STATUS`）与`mic_check`双声道数字静音检查。

## 0.1.13（预览版）

### 新增

- **新增已发布的错误码`sandbox_not_configured`**。在生成的Control契约错误码表中补充`sandbox_not_configured`（HTTP 503、不可重试、`resource`），`ONESAY_SPEC_SHA256`仍保持接口协议5（`b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7`）。

### 变更

- **在语音任务连接上，`quota_exceeded`为`ONESAY_ERR_INVALID_ARG`**。它以前是`ONESAY_ERR_RATE_LIMITED`，这个类别表示应用应等待后重试，但这个错误码不可重试。现在它以`ONESAY_ERR_INVALID_ARG`送达，`retryable`为`false`，`content`中保留原始错误码，与Control调用的报告方式一致。以前按任务事件上的`ONESAY_ERR_RATE_LIMITED`识别配额拒绝的代码，请改为读取`content`。

### 修复

- **任务语音连接接受接口协议5的欢迎消息**。服务发送的`connection.welcome`带有`contract_protocol`（协商后的接口协议），而事件解码器会拒绝这条欢迎消息，听写连接因此在加入房间之前就以`protocol_sequence_conflict`失败。现在解码器在`contract_protocol`等于SDK的接口协议5时接受它，其他取值或成员仍会被拒绝。
- **可以解码带`content_blocked`的`task.failed`**。该错误码映射为`ONESAY_ERR_PROVIDER`，与它的旧值`provider_invalid_response`一致，事件保留原始错误码；解码器不再拒绝这条事件。
- **任务的`error`事件无论带哪个服务端错误码都能解码，余额耗尽会如实报告**。解码器以前只认一份手写的错误码列表，带其他错误码的`error`事件都会被拒绝，例如账户无力支付听写任务时的`budget_exceeded`，或同意被拒绝；设备因此以`protocol_sequence_conflict`失败，而不是报告真正的原因。现在解码器按SDK生成的错误码表（`onesay_control_contract.h`）确定每个错误码的类别。余额耗尽（`budget_exceeded`）以`ONESAY_ERR_INVALID_ARG`送达，`retryable`为`false`，并保留原始错误码，与Control调用的报告方式一致，不会归入需要等待后重试的类别；请按`content`识别它。可重试的配额和频率类错误码为`ONESAY_ERR_RATE_LIMITED`，同意和委托的拒绝为`ONESAY_ERR_GRANT`，可重试的503（如`capability_authority_unavailable`）为`ONESAY_ERR_SERVICE_UNAVAILABLE`，无效的请求（如`task_profile_input_unsupported`）为`ONESAY_ERR_INVALID_ARG`。原来已有类别的错误码保持不变，`quota_exceeded`除外（见“变更”）。事件在`content`中保留原始错误码。本版本SDK没有列出的错误码（服务以后的版本可能新增）以`ONESAY_ERR_INVALID_ARG`送达并保留原始错误码，不会再被当作协议错误；只有不是小写下划线格式的错误码才会被拒绝。
- **`task.failed`和`signal.failed`事件带有错误码的`retryable`**。这两种事件没有`retryable`成员，所以`retryable`以前总是`false`；现在SDK按错误码表设置它，例如`content_blocked`和`no_speech`为`false`，`provider_unavailable`为`true`。

## 0.1.12（预览版）

### 破坏性变更

- **零初始化配置默认使用生产环境（`ONESAY_ENVIRONMENT_PRODUCTION = 0`）**。`ONESAY_ENVIRONMENT_PRODUCTION`改为`0`，`ONESAY_ENVIRONMENT_CUSTOM`改为`1`，因此用`{0}`或`memset`初始化的`onesay_client_config_t`会直接使用SDK内置地址连接OneSay生产环境。之前依赖零值连接自定义节点的固件需要显式选择`ONESAY_ENVIRONMENT_CUSTOM`。

### 新增

- **通过Kconfig在编译期选择生产环境区域（`ONESAY_PRODUCTION_REGION`）**。新增生成头文件`include/onesay_esp32_regions.h`与`include/onesay_esp32_endpoints.h`，支持在Kconfig中选择`CONFIG_ONESAY_REGION_PRIMARY`（默认：`https://api.onesay.com/v1`与`wss://realtime.onesay.com/v1`）或`CONFIG_ONESAY_REGION_CELL2`（`https://api.onesay.cloud/v1`与`wss://realtime.onesay.cloud/v1`），未选中的区域主机字符串不会编入固件`.rodata`。
- **生成的契约表补充公开错误码与授权（保持接口协议5）**。`onesay_control_contract.h`新增已发布的Agent预设授权与错误码（`agent.profile.read`、`agent.profile.update`、`agent_profile_version_stale`、`agent_profile_invalid`、`agent_profile_binding_requires_republish`）及RFC 8628硬件配对错误码（`device_already_claimed`、`pairing_code_invalid`、`pairing_session_expired`），`ONESAY_SPEC_SHA256`仍保持接口协议5（`b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7`）。

### 变更

- **生产环境项目开箱即可构建，无需填写自定义地址**。发布版Kconfig新增`CONFIG_ONESAY_CUSTOM_ENVIRONMENT`，仅当`CONFIG_ONESAY_CUSTOM_CONTROL_API_URL`或`CONFIG_ONESAY_CUSTOM_REALTIME_URL`被修改为非`custom.invalid`默认值时才默认开启（否则为关闭）。`CONFIG_ONESAY_CUSTOM_ENDPOINTS_CHECK`现依赖于`CONFIG_ONESAY_CUSTOM_ENVIRONMENT`，因此仅使用生产环境的项目无需手动关闭该检查即可直接构建，而使用其他地域节点的项目仍会在构建时校验两个地址。
- **开发板示例的`nvs.example.csv`与发布README默认面向生产环境**。导出的`box3_agent_call`的`nvs.example.csv`不再写入`environment,data,string,0`，烧录后默认连接生产环境；连接其他地域的节点时，在NVS中写入`environment`键为`0`并在`idf.py set-target`之前于`sdkconfig.defaults`配置两个自定义地址即可。
- **设备发起的通话使用Agent预设`call`**。示例文档（`agent_call`、`box3_agent_call`和快速入门）把`device_agent_profile`和NVS键`agent_prof`设为`call`，即所在环境的实时AI Agent，也是OneSay提供的唯一Agent预设。对于其他预设，服务会在创建任何内容之前拒绝，返回404 `resource_not_found`（`details.resource`为`agent_profile`），`control->last_error.code`保存这个代码。

### 修复

- **对齐同意摘要与状态迁移解析逻辑**。`onesay_consent_parse_digest_input`仅对声明了`server_bound`的操作强制校验该字段；未提供服务端时间戳时，同意快照迁移校验跳过本地时钟过期拦截。

## 0.1.11（预览版）

### 破坏性变更

- **接口协议5（`ONESAY_ACTION_INPUT_SPEC_SHA256`已更新）**。生成的头文件现已携带接口协议5的注册表摘要（`b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7`），与停用更早接口协议的配套服务端发布保持一致。连接到已升级的环境前，请用`v0.1.11`重新构建并烧录固件；开发板上已有的NVS配置保持兼容。
- **从生成的契约中移除已停用的通话中中枢操作、操作动作与授权**。生成的中枢操作表移除了`createRTCPublication`、`updateRTCSubscriptions`和`updateRTCPacketPolicy`，同时移除了已停用的操作（`rtc.publication.create`、`rtc.subscription.update`、`rtc.packet.policy.update`和`rtc.agent_output.subscribe`），生成的授权列表移除了已停用的房内授权（`room.join`、`signal.audio.*`、`signal.data.*`、`rtc.subscription.configure`、`rtc.packet.*`、`rtc.stream.*`和`rtc.rpc.*`）。`endRTCPublication`与全部`livekit.*`授权保持不变。

### 变更

- **示例与生成的C绑定对齐接口协议5**。生成的头文件和`rtc_smoke`均已对齐接口协议5，设备发起通话（`onesay_esp32_device_agent_call_start`、`onesay_esp32_device_agent_call_connect_audio`、`onesay_esp32_device_agent_call_read`）及LiveKit ESP32重连行为保持不变。

## 0.1.10（预览版）

### 变更

- **SDK不再按开发板的时钟判断加入凭据**。和LiveKit自己的SDK一样，SDK把连接凭据和发布凭据交给服务，由服务用自己的时钟判断是否过期：LiveKit的服务端允许一分钟的时间差。0.1.9及更早的版本中，开发板时钟比服务慢约5秒以上时（例如开机后SNTP还在对时），`connect_audio`会返回`ONESAY_ERR_INVALID_ARG`；现在可以正常连接。凭据仍会检查是否存在、格式是否正确，时钟回调返回0时仍会拒绝，每次通话仍只连接一次。`onesay_rtc_audio_config_t`和`onesay_esp32_device_agent_call_start`中的`now_unix_ms`保留，但不再用于任何授权判断。
- **`connect_audio`按LiveKit的方式发布麦克风**。通过`onesay_esp32_rtc_prepare`发起的通话不再向服务单独申请发布：麦克风就是创建连接时所有者指定的音源，由LiveKit在连接时按加入凭据的权限、用它自己的默认名称发布，和LiveKit自己的SDK一样。`connect_audio`不再单独向服务发请求；这类通话没有单独的发布，所以`onesay_esp32_rtc_read_audio_binding`返回`ONESAY_ERR_INVALID_ARG`。`onesay_rtc_audio_config_t`中的`source_id`和`delegation_id`保留，只检查格式。用`onesay_esp32_device_agent_call_start`发起的通话不受影响。**这项改动需要服务端配合**：OneSay随本版本为环境开启它，0.1.10的开发板只应在已开启的环境中使用。**agent_call示例不再打印`ONESAY_AGENT_CALL_PUBLICATION pub_...`这一行**：没有单独的发布可以指定，所以请由设备发起Agent通话（设置`device_agent_profile`，即BOX-3开发板的`agent_prof`）；从你自己的应用对0.1.10开发板的麦克风启动Agent，会在之后的版本中提供。
- **重连按LiveKit ESP32 SDK自带的方式出示加入Token，0.1.7起的刷新Token重连已移除**。0.1.7到0.1.9版本中，SDK会保存LiveKit服务器在会话中刷新的Token，并在重连时出示它（临时补丁）。0.1.10移除了这个补丁：LiveKit重连时出示加入时的Token，和client-sdk-esp32 0.3.11一致，所以Token过期后或通话结束后的重连会被拒绝，这时请发起新的通话。Token有效期间，LiveKit自己的重连仍会像以前一样让通话继续。
- **设备通过LiveKit自己的订阅听到Agent，订阅请求已移除**。`onesay_esp32_rtc_update_subscriptions`和`onesay_rtc_subscription_config_t`已删除。LiveKit按加入Token的权限订阅Agent的音轨，所以设备加入之后不再向服务发任何请求。调用过这个函数的代码将无法编译：请删除这次调用。
- **`agent_call`系列示例同步修改**。配置字段`read_agent_output`、`read_agent_output_context`、`agent_output_publication_id`、`agent_output_wait_ms`、`subscription_delegation_id`、`rotate_subscription_key`和`rotate_context`，步骤`SUBSCRIBE`，以及`ONESAY_AGENT_CALL_AWAIT_AGENT_OUTPUT`这一行都已移除；加入之后不再选择委托。请从你的板级代码中删除这些字段。
- **数据包、数据流和RPC改用本地配置，不再请求策略**。`onesay_esp32_rtc_configure_packet_policy`现在接收`onesay_rtc_packet_config_t`（你要发送的主题），不向服务发请求；`onesay_esp32_rtc_read_packet_policy`已删除。数据包用LiveKit参与者标识（`destination_identities`）指定接收方，不填就发给房间里的所有人。`onesay_rtc_send_packet_t`中的`participant_ids`和`participant_count`改为`destination_identities`和`destination_count`。`onesay_esp32_rtc_configure_stream_receive`和`onesay_esp32_rtc_configure_rpc_receive`只接收会话，以及`onesay_rtc_stream_policy_config_t`或`onesay_rtc_rpc_policy_config_t`：Control上下文、bearer、策略输入、委托和时钟参数都已删除（时钟是配置中的一个字段）。数据流和RPC回调中的`participant_id`总是空的：发送方是LiveKit参与者标识。LiveKit按加入Token中的数据权限执行。
- **LiveKit的第一个回答分几段到达时，加入通话不再失败**。WebSocket客户端可能把LiveKit的一条信令消息分几段交给组件，而client-sdk-esp32 0.3.11会把每一段单独解码，所以在某些网络下，通话偶尔还没开始就结束，日志里有`Failed to decode signal res`。构建时会使用[client-sdk-esp32 pull request 144](https://github.com/livekit/client-sdk-esp32/pull/144)（目前在上游仍处于打开、未合入状态）中的`core/signaling.c`文件，内容不改，直到LiveKit的正式版本包含它。分段最多拼接到262,144字节，更长的消息会被丢弃。你的代码和配置都不用改。
- **生成的契约与服务端保持一致**。新增九个`livekit.*`权限，以及错误码`client_permission_denied`、`client_device_not_found`和`content_blocked`（均不可重试）。已有名称没有变化。接口版本与0.1.8、0.1.9相同，所以服务不会以`capability_registry_mismatch`拒绝使用这两个版本的开发板。
- **设备发起的通话需要0.1.9或更高版本**。0.1.8声明了这两个函数，但不能发起通话：两个函数都会在发出请求之前返回`ONESAY_ERR_INVALID_ARG`。

## 0.1.9（预览版）

### 新增

- **SDK会传出202的`retry_after_ms`，设备发起的通话按LiveKit的方式退避**。一次调用因202（房间仍在准备中）返回`ONESAY_ERR_RESOURCE_BUSY`后，`onesay_esp32_control_last_retry_after_ms(context)`会给出服务端的提示（250到5000毫秒；没有时为0）。现有函数都不变。在`agent_call`和`box3_agent_call`中，开发板发起的通话先等这个提示的时间，没有时先等100毫秒，之后每次加倍，最多5秒，并加上最多100毫秒的随机抖动（取自开发板的随机源`esp_random`），最多发起9次（以前：1秒起加倍到5秒，6次）。冷启动现在通常在第二次尝试时就有结果，约在第一次之后四分之一秒。由人发起的通话仍保留6次尝试，因为每次尝试都要请所有者重新同意；提示超过1秒时才用作第一次等待，所以不会比以前更早放弃。控制上下文多了一个字段，请用0.1.9的头文件重新构建。
- **结束原因`not_joined`**。`onesay_esp32_device_agent_call_read`会解码`not_joined`，表示开发板从未加入这次通话（在它加入之前第一次应答就已过期，或者房间在无人加入时关闭了）：请发起新的通话。OneSay只把它发给针对更新接口版本构建的开发板；0.1.9和0.1.8一样，对这类通话读到的是`ended`，所以0.1.8开发板读取通话结果不受影响。
- **生成的契约与服务端保持一致**。Control操作表新增了几行（`getDeviceAgentCall`、`startDeviceAgentCall`），新增两个读取输入（`onesay_action_rtc_connection_presence_read_input.h`、`onesay_action_agent_sandbox_session_read_input.h`），以及`agent_sandbox.*`和`billing.*`授权和三个`billing_*`错误码。已有的名称都没有变化。
- **`agent_call`和`box3_agent_call`的通话摘要新增`first_audible_ms`**。`ONESAY_AGENT_CALL {json}`行的`call`对象新增`first_audible_ms`：从`connect_audio`开始到扬声器第一次写入Agent声音之间的毫秒数，也就是多久才第一次听到Agent，不含扬声器自身的输出延迟；一直没听到Agent时为`null`。示例在自己的扬声器转发层计时，SDK的接口不变。

### 修复

- **0.1.9：Control API调用在发出请求之前断开时会重试**。如果连接或TLS握手在请求的第一个字节发出之前失败（`esp_http_client_open`返回`ESP_ERR_HTTP_CONNECT`，例如`mbedtls_ssl_handshake returned -0x7280`，即握手过程中连接被关闭），SDK最多再试两次，分别在约0.5秒和1秒之后，各加上最多0.25秒的随机抖动，使用同一个`Idempotency-Key`。每次重试打一行警告日志，写明错误；最后一次也失败时，调用仍返回`ONESAY_ERR_WIFI_UNAVAILABLE`，并记录最后的错误。以前一次这样的失败就会结束调用，参考示例因此以`setup_failure`结束准备步骤。请求已经发出的调用不会重试，所以同一个请求不会发两次；服务端证书被拒也不会重试。函数和字段都没有变化。
- **`agent_call`和`box3_agent_call`在LiveKit重连时保持通话**。LiveKit重连期间（`RECONNECTING`，重试次数由LiveKit自己限定），通话会继续等待，重新连上后接着通话，和LiveKit自己的示例一样。只有LiveKit自己宣告失败或断开时通话才结束：记为`ended`，`failure_reason`给出LiveKit的原因；LiveKit没有给出原因时记为`disconnected`。结束原因`connection_expired`不再使用。
  LiveKit重连期间，按键仍然可以结束通话，Agent安静计时从重连结束时重新开始。OneSay的SDK会采用服务器在通话中刷新的Token（`refresh_token`，0.1.7起），所以同一通话中的重连不会因为时间被拒绝；入会Token最长有效6小时，或到通话授权结束为止。通话结束后的重连会被拒绝：请发起新的通话。

### 移除

- **`agent_call`和`box3_agent_call`不再提供通话时长上限的设置**。配置字段`max_call_ms`（默认关闭）和开发板的`BOARD_MAX_CALL_MS`已删除：通话在使用者挂断、Agent或服务结束通话（例如额度用完）、LiveKit结束连接或媒体出错时结束。不再产生结束值`max_duration`，它的编号保留，结果行的编号不变。设置过`max_call_ms`的代码会编译失败，删掉那一行即可。`agent_idle_end_ms`不变（默认关闭）。

### 服务端变化（SDK未变）

- **未开通试用的环境会以403 `capability_not_enabled`拒绝，且不可重试。** 设备所在环境没有为某个操作开通试用（缺少用户同意设置）时，OneSay服务现在返回`capability_not_enabled`，并在`details.required_setup`（`consent_cleanup_scope`、`consent_cleanup_service`或`consent_policy`）和`details.action_id`中说明缺少的设置和对应的操作，不再返回可重试的503 `capability_authority_unavailable`。0.1.8和0.1.9组件都把`capability_not_enabled`解码为不可重试，所以开发板会停止而不是反复重试：请联系OneSay为此环境开通试用。503 `capability_authority_unavailable`现在只表示服务暂时繁忙。

### 升级

- OneSay组件为0.1.9。用0.1.8构建的固件仍可正常使用服务；如需`retry_after_ms`退避和`not_joined`，请用0.1.9重新构建。

## 0.1.8（预览版）

### 新增

- **设备可以自己发起Agent通话**。`onesay_esp32_device_agent_call_start`在设备所有者创建的长期委托下发出一次请求（`startDeviceAgentCall`）；服务创建通话，返回加入凭据和麦克风发布，并在麦克风发布后调度Agent。用`onesay_esp32_device_agent_call_connect_audio`加入，它按LiveKit自己的ESP32路径加入并发布；用`onesay_esp32_rtc_close`关闭，离开房间即结束通话。房间仍在准备时返回`ONESAY_ERR_RESOURCE_BUSY`：自行等待一段有上限的时间，再用新的幂等键重新调用。长期委托只由设备所有者创建和撤销，从不使用设备凭据；此后每次通话都按用量从所有者的账号扣费，直到所有者撤销。设备发起的通话默认关闭：OneSay会按环境逐个开启，开启之前发起请求会以`capability_not_enabled`（403）被拒绝。如果`source_id`不是这台设备自己的、处于活动状态的麦克风，请求会以`resource_not_found`（404）被拒绝。目前设备发起的通话最长持续6小时。
- **OneSay把设备移出通话后，设备可以读取原因**。`onesay_esp32_device_agent_call_read`（`getDeviceAgentCall`）返回这台设备最新的一次通话：它的状态，以及结束后的`end_reason`：`budget_exceeded`、`quota_exceeded`、`delegation_revoked`、`delegation_required`、`grant_missing`、`horizon`或`ended`。
- **`agent_call`和`box3_agent_call`可以由开发板发起通话**。设置`device_agent_profile`（在`box3_agent_call`中是NVS键`agent_prof`）后，示例会发起通话、加入并发布，并自动订阅Agent的声音。不设置时，示例的用法与之前相同：由你启动Agent，并把它的输出交给开发板。如果固件提供`load_device_secret`（BOX-3从NVS读取`dev_secret`），示例会在发起前上报设备的能力报告（尽力而为；用`report_published_us`可在240秒内沿用报告）。LiveKit报告`Participant Removed`后，示例会读取这次通话，结果行会带上`call_state`和`end_reason`。
- **`box3_agent_call`：按BOOT键挂断，再按一次即开始下一通**，在开发板自己发起的通话中无需重启。启动时的那一行会列出每个缺少的设置，结果行会带上服务的错误码（`server_error`）。缺少Wi-Fi设置现在是错误3，缺少其他设置是错误1；错误6只用于凭据问题。

### 变更

- **请更新到这个版本**。它跟随OneSay服务当前的接口约定版本，开发板在上报能力时会带上这个版本。与这个版本一同发布的服务会拒绝用0.1.7构建的固件创建应用会话（`capability_registry_mismatch`）；请用0.1.8重新构建并烧录固件。
- **`onesay_delegation_workspace_kind_t`的取值重新编号**。长期委托为这个枚举增加了取值，因此后面的大多数取值顺延了一位或几位。请基于0.1.8的头文件重新构建，并且不要存储或发送这些取值：它们只供SDK自己使用。
- **新增错误码`capability_not_enabled`**。它加在错误列表的末尾，所以现有错误值的编号都不变。
- **选择自定义环境的发布构建，如果没有设置其URL，构建会停止**（`CONFIG_ONESAY_CUSTOM_ENDPOINTS_CHECK`，默认开启）：Control API URL必须以`https://`开头，Realtime URL必须以`wss://`开头。从不选择自定义环境的固件可以关闭这项检查。
- **所有者的账号无法支付Agent的费用时，发起会以429 `budget_exceeded`被拒绝**：额度已用完，或者所有者是个人账号，而设备发起的通话暂不支持个人账号。这次发起不会创建任何内容。如果Agent即将加入时余额不足，OneSay会在Agent说话前把设备移出通话，读取到的`end_reason`是`budget_exceeded`；之后才达到金额上限的通话读取到的是`ended`。

### 已知问题

- **更正：设备发起的Agent通话在0.1.8中不能使用，请使用0.1.9或更高版本**。在0.1.8中，`onesay_esp32_device_agent_call_start`和`onesay_esp32_device_agent_call_read`会在发出请求之前返回`ONESAY_ERR_INVALID_ARG`，因为发布的操作表里没有这两个操作；0.1.9中两个都有。在0.1.8中不要设置`device_agent_profile`（或NVS键`agent_prof`）：设置后示例会自己发起通话，每次运行都在`prepare`这一步以错误1失败。
- 设备发起的Agent通话尚未在设备上验证。它需要支持`startDeviceAgentCall`的OneSay服务。

## 0.1.7（预览版）

### 新增

- **`onesay_esp32_rtc_read_failure`：用LiveKit自己的说法给出连接失败的原因**。只有在不再重试时，LiveKit才会把连接报告为`FAILED`：服务器移除了参会者或关闭了房间，或者LiveKit的重试已经用完。这时SDK记录LiveKit给出的原因名称（例如`"Room Closed"`或`"Max Retries"`），`onesay_esp32_rtc_read_failure`返回这个原因并把`final`置为true；连接中、已连接或重连中时原因为空。`agent_call`和`box3_agent_call`示例以新的结束原因`ended`结束这样的通话，并打印`failure_reason`。新的通话需要重新准备；SDK不会自动重新加入。

### 变更

- **RTC连接凭据按服务契约的有效期上限接受**。此前SDK只接受有效期不超过65秒的连接凭据；现在接受有效期不超过契约上限（`ONESAY_RTC_CONNECTION_MAX_MATERIAL_TTL_SECONDS`，21600秒）加5秒时钟偏差的凭据，与JavaScript SDK一致。这样SDK可以接受LiveKit默认的6小时加入Token，且不会晚于连接本身的`expires_at`。发布绑定、数据包和订阅凭据仍按60秒的契约。0.1.7跟随更新后服务的契约版本：更新之前的服务会以409 `capability_registry_mismatch`拒绝它的请求，所以请在OneSay更新服务时更新。

### 修复

- **加入Token过期后的重连不再被拒绝**。LiveKit ESP32 SDK 0.3.11会忽略服务器在会话中刷新的Token（`SignalResponse.refresh_token`），所以重连时出示的是已过期的加入Token，通话随之结束。现在SDK在连接中和已连接时都会保存刷新后的Token，重连时出示它，与LiveKit的JavaScript SDK一致（`third_party/livekit_audio_name/refresh-token.patch`，在`audio-track-name.patch`之后应用）。这个补丁是临时方案：服务开始按LiveKit的常规有效期给设备签发加入Token，并通过LiveKit的移除参会者和每次入会时的检查来撤销设备之后，它会被移除。
- **`box3_agent_call`只下载构建实际使用的esp-sr版本**。此前`components/box3_board`对`esp-sr`不限版本（`*`），组件管理器第一次解析时会先下载最新的esp-sr（2.6.1，约187 MB），之后RTC设置才引入`esp_capture` 0.7.11，而它固定使用示例实际构建所用的esp-sr 2.1.5。现在`box3_board`和`esp_capture`一样，随RTC设置声明`esp-sr` `==2.1.5`，所以全新构建只下载2.1.5。固件仍然用2.1.5构建。

### 说明

- 用`git checkout`更新已有的克隆，不会转换已经检出的文件；请重新克隆`v0.1.7`标签。

## 0.1.6（预览版）

### 修复

- **`make_nvs.py`可以配合ESP-IDF 6.0.2使用**。此前，`examples/box3_agent_call/make_nvs.py`在所有系统上都会因`Only .bin extension allowed`而停止：ESP-IDF 6.0.2的`nvs_partition_gen.py`只写入文件名以`.bin`结尾的文件，而脚本的临时文件以`.tmp`结尾。现在临时文件以`.bin`结尾。任何一步失败时，脚本仍然不会留下镜像，之前生成的镜像也会删除。
- **在Windows上克隆后，构建要校验的文件保持不变**。Git for Windows默认在检出时转换换行符（`core.autocrlf=true`），因此构建会停在`Patch hash mismatch`：`third_party/livekit_audio_name/audio-track-name.patch`与它的校验值不再一致。现在仓库带有关闭换行符转换的`.gitattributes`，所以在Windows、macOS和Linux上，每个文件检出后都与发布时完全相同。如果你克隆0.1.5时用了`-c core.autocrlf=false`，或者自己改过`make_nvs.py`，重新克隆0.1.6后这两步都不再需要。

## 0.1.5（预览版）

### 变更

- **Agent的到期时间晚于你请求的时长时也会被接受**。`onesay_esp32_agent_execution_create`此前只接受`expires_at`不晚于开始时间加请求时长的Agent；现在接受更晚的`expires_at`，上限是服务的1200秒，因为服务给Agent的时间可以比请求的更长。超过这个上限的应答仍会被拒绝。

## 0.1.4（预览版）

### 变更

- **`box3_agent_call`的音频与LiveKit的ESP32示例一致**。回声消除改用`esp_capture`自带的AEC源，Agent的声音经`av_render`的FIFO以固定的输出格式播放，与LiveKit的示例相同。示例在开发板的外部RAM中运行代码（`CONFIG_SPIRAM_FETCH_INSTRUCTIONS`）。
- **`box3_agent_call`使用3 MB的应用分区**（LiveKit的minimal分区表：`nvs`、`phy_init`和一个3 MB的应用分区，不含OTA）。请用`idf.py flash`烧录整个镜像；设置分区`nvs`的位置和大小不变。
- **TLS保持LiveKit发布时的样子**。示例配置不再设置`CONFIG_ESP_TLS_SKIP_SERVER_CERT_VERIFY`：服务器证书始终用ESP-IDF的证书包验证。把设置复制到你自己的项目时，只复制README列出的两行`CONFIG_MBEDTLS_HAVE_TIME`。
- **文档写明每条命令在哪里运行**。每条`python`和`idf.py`命令都要在已激活ESP-IDF环境的终端中运行，README链接到Espressif针对ESP-IDF 6.0.2的入门指南。设备密钥改用一行Python转换成十六进制，不再需要`xxd`。
- **服务地址随账号一起提供**。README说明OneSay会把它们和账号信息一起发给你。

- **代理返回的错误按代理的本意读取**。应答不是来自OneSay服务本身时，例如来自服务前面的代理或负载均衡器，SDK按HTTP状态码映射，与LiveKit自己的API客户端一致：502、503和504返回`ONESAY_ERR_SERVICE_UNAVAILABLE`，429返回`ONESAY_ERR_RATE_LIMITED`（两者都可以用同一个幂等键重试），401返回`ONESAY_ERR_AUTH`，403返回`ONESAY_ERR_GRANT`。服务本身返回的临时503（`service_unavailable`及其他可重试的503错误码）也返回`ONESAY_ERR_SERVICE_UNAVAILABLE`。此前这些情况返回的是参数无效错误。示例的重试现在覆盖这些情况。

### 新增

- `examples/box3_agent_call/make_nvs.py`：用ESP-IDF的生成器，从你的`nvs.csv`生成开发板的设置镜像。文件里还留有占位值、或`dev_secret`不是十六进制时，它会拒绝；任何失败都不会留下`nvs.bin`，因此后面的烧录命令会失败，而不会写入空的或旧的镜像。

## 0.1.3（预览版）

### 变更

- **它跟随OneSay服务当前的契约版本**。设备的AppSession不再限制在1200秒以内，它的到期时间也可以在运行中延后。用0.1.2构建的固件会拒绝这样的AppSession，所以请用这个版本重新构建。
- **`agent_call`和`box3_agent_call`不再自行限制通话时长**。通话在Agent结束、服务关闭、连接断开、按下按钮或媒体出错时结束。`max_call_ms`和`agent_idle_end_ms`为0（默认）时关闭；如果你的产品需要时长限制，请自行设置。
- **连接断开会结束通话**。示例不等待SDK自身的重连。通话开始约1分钟之后的断线会报告为`connection_expired`：连接最初的凭据已不再被接受，请重新开始一次通话。
- **示例使用1.9 MiB的应用分区**（`partitions.csv`，不含OTA）。加入Opus和回声消除后，镜像放不进1.5 MiB的单应用分区表。

### 新增

- `onesay_agent_call_mark_app_barge_in`：让你自己的语音检测或按钮在通话期间的任务里打断Agent。

## 0.1.2（预览版）

### 变更

- **它跟随OneSay服务当前的契约版本**。上报设备能力（`onesay_esp32_control_publish_capabilities`）的固件必须用这个版本重新构建；在此之前，当前服务会拒绝上报并返回409 `capability_registry_mismatch`，重试也无法解决。服务更新之前创建的requirements、Delegation和AppSession会被拒绝一次，需要重新创建；这不需要改固件。**BOX-3示例不上报设备能力，所以用0.1.1构建的板子不用重新烧录也能继续使用**。
- SDK的接口和行为与0.1.1相同，已知问题也相同。

## 0.1.1（预览版）

### 变更

- **请用这个版本重新构建固件**。它跟随OneSay服务当前的契约版本。用0.1.0构建的设备在上报能力或打开AppSession时，可能被当前服务拒绝。
- **已知问题**已按我们在当前服务上的测试更新，见README。

### 新增

- **`service_unavailable`**：服务可以回答它暂时不可用。SDK把它报告为`ONESAY_ERR_SERVICE_UNAVAILABLE`，重连策略会在尝试次数上限内重试。

### 已知问题

- **续期错误仍会出现**。较长的通话在运行中会续期它的授权。在当前服务上，上述七次通话中有两次出现续期错误，都没有导致通话结束；在上一个服务版本上，续期迟到让七次长通话中的四次提前结束。请处理好通话提前结束的情况，例如提示用户重新开始一次。
- **通话期间读取Agent状态**。在上一个服务版本上，约每0.65秒读取一次Agent状态的两次通话都提前结束。在当前服务上，约每10秒读取一次的六次通话都跑到了计划的结束。通话期间，读取Agent状态请不要比约每10秒一次更频繁，或者改用事件。
- **通话时长**。通话不能超过设备当前授权的有效期，这个授权持续900秒，目前在通话中不会续期。请求的时长超过剩余时间时，Agent会被截到剩余时间：在我们的测试中，请求840秒，实际得到797到826秒。

## 0.1.0（预览版）

第一个版本。0.x期间API可能变化。

### 新增

- **语音任务：** 基于TLS WebSocket的任务客户端，提供有序事件、确认、重连后重放和明确的溢出处理。
- **RTC音频：** 加入房间，从采集回调发布16 kHz单声道音频，并在渲染回调中接收解码后的音频（8、12、16、24或48 kHz，单声道或双声道），支持带PSRAM的ESP32-S3。ESP32-P4已声明支持，我们尚未构建或运行过。
- 在房间里使用**RTC数据包、数据流和RPC响应**：代码已包含，OneSay服务端还没有提供。
- **AI Agent：** 设备可以作为由人启动和停止的Agent的麦克风和扬声器。
- **中枢API：** Token兑换、设备配置和设备能力上报。
- **示例：** `voice_button`、`rtc_smoke`、`agent_call`，以及ESP32-S3-BOX-3的参考示例`box3_agent_call`。

### 已验证

在一块ESP32-S3-BOX-3上，连接预生产环境：一次语音任务从录好的语音到最终结果；有人听到AI Agent清晰、完整的回答；使用录好的语音进行多轮对话；通话最长约4分钟；由开发板主动结束进行中的通话，通过一次。

### 已知限制

- 尚未在设备上验证：打断Agent、更长时间的通话，以及真人现场的多轮对话。ESP32-P4尚未构建或运行过。
- Agent的输出音轨出现约25秒后，开发板才开始听到它的声音，所以它最开始说的话可能会丢失。
- **ESP32-S3上的静音音频帧**。在ESP32-S3-BOX-3上，即使固件相同，一次通话也可能从最初几秒起每秒收到约50个音频帧，而不是回复之间的约5个，其中大多是数字静音帧。在我们测试的这类通话中，上行音频降到每秒约24帧，约一半的麦克风帧被丢弃，所以Agent可能听不清用户说的话。它在我们的测试中没有结束任何通话。原因我们还不清楚，也还没有规避办法。
- **续期迟到时通话可能提前结束**。较长的通话在运行中会续期它的授权；续期迟到时，服务端会在计划结束之前断开通话。在我们服务的上一个版本上，七次较长的通话中有四次这样结束，在166到460秒之后，其中包括只约每10秒读取一次Agent状态的通话。当前版本上那一次较长的通话没有提前结束，但一次通话不能说明这个问题已经消失。请处理好通话提前结束的情况，例如提示用户重新开始一次。
- **通话期间频繁读取可能导致提前结束**。在我们的测试中，通话期间每秒多次读取Agent状态会让提前结束更容易发生：约每0.65秒读取一次，两次通话都没有跑到计划的结束；约每10秒一次，三次中有一次跑到；不读取，四次中有三次跑到，第四次在Agent启动7秒后结束，原因我们还没有找到。样本很小。通话期间请避免读取Agent状态，改用事件。
- **通话时长**。通话不能超过设备当前授权的有效期，这个授权持续900秒，目前在通话中不会续期。请求的时长超过剩余时间时，Agent会被截到剩余时间：在我们的测试中，请求840秒，实际得到826秒。
- **Agent API最多接受20分钟**。`max_duration_seconds`最大为1,200秒，示例默认取这个上限，超过就拒绝；服务器放开后，之后的版本会跟进。目前通话会更短，因为设备授权把它限制在900秒以内（见“通话时长”）。示例不会因为短暂的静默而结束，所以设备要等服务器关闭连接才知道Agent已停止，这需要多久我们还没有测过。
- 通话目前还不够稳定：测试固件较早的一组五次运行中，四次跑满了4分钟，一次提前结束。
- 因为OneSay服务端还没有提供数据包，`rtc_smoke`会以`FAIL`结束，停在`rtc_packet_policy`，错误为1。
- 通话达到Agent的完整时长时，日志里会出现一次验证失败。这是通话的正常结束。
- 只支持ESP-IDF 6.0.2。根据乐鑫组件的条款，只能用于乐鑫芯片。
