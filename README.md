# ctp-multi-account

 **CTP 多账户接入**工程：提供一个 TCP Server（`ctp_server`）统一管理多账户的交易/行情连接，并提供一个交互式 TCP Client（`ctp_client`）用于测试登录、查询、下单撤单、订阅行情等。

项目默认支持两种构建方式：

- **Stub 模式（默认）**：不依赖真实 CTP SDK，可在没有 CTP 动态库的环境下编译运行，用于联调协议与服务端逻辑。
- **真实 CTP SDK 模式**：链接你本地的 CTP/SimNow SDK（`thosttraderapi_*`/`thostmduserapi_*`），可对接 SimNow 前置做真实登录/行情/交易测试。

---

## 目录结构

- `src/server/`：服务端实现（TCP server、session、多账户管理、CTP adapter）
- `src/client/`：交互式命令行客户端（连接 server，发送协议消息）
- `include/ctp_multi_account/`：公共头文件（协议、配置、日志、server/session 等）
- `config/example.yaml`：示例配置（端口、日志目录、SimNow 前置与账户列表）
- `third_party/ctp/include/`：CTP 头文件（示例自带）
- `ctp_stub/`：CTP API 的 stub，实现 `CTP_USE_STUB=TRUE` 时用于编译
- `scripts/`：启动脚本
- `logs/`：运行日志输出目录（运行时生成）

---

## 依赖

- CMake ≥ 3.14
- C++17 编译器（GCC/Clang）
- `spdlog`
  - 若系统未安装，CMake 会自动通过 FetchContent 拉取 `spdlog v1.11.0`

---

## 快速开始（Stub 模式，推荐先跑通）

在项目根目录执行：

```bash
mkdir -p build
cmake -S . -B build -DCTP_USE_STUB=TRUE
cmake --build build -j
```

启动 server：

```bash
mkdir -p logs
./bin/ctp_server --port 7788 --log-dir logs --config ./config/example.yaml
```

另开一个终端启动 client：

```bash
mkdir -p logs
./bin/ctp_client --server 127.0.0.1:7788 --log-dir logs --config ./config/example.yaml
```

进入 client 交互后输入：

```text
help
ping
login
query_account
query_position rb2505
sub_md rb2505,ag2504
exit
```

日志位置：

- `logs/ctp_server.log`
- `logs/ctp_client.log`

---

## 配置文件（`config/example.yaml`）

配置用于：

- server 监听端口与日志目录
- client 的“免输参数登录体验”（`login` 不带参数时，会从配置里取第一组账户）
- SimNow 的 `broker_id/app_id/auth_code/front_trade/front_md` 等

示例结构：

```yaml
server:
  port: 7788
  log_dir: logs

simnow:
  broker_id: "9999"
  app_id: simnow_client_test
  auth_code: "0000000000000000"
  front_trade: "tcp://182.254.243.31:40001"
  front_md: "tcp://182.254.243.31:40011"
  accounts:
    - user_id: "******"
      password: "******"
```

推荐本地使用方式：

- **复制一份**：`cp config/example.yaml config/local.yaml`
- **把真实账号密码写到 `config/local.yaml`**，
- 运行时用 `--config ./config/local.yaml`

---

## Client 命令说明

Client 支持的命令在 `src/client/main.cpp` 的 `print_help()` 里（运行 `help` 也会打印），常用的有：

- `ping`：连通性测试
- `login`：
  - `login`：使用配置文件里第一组账号
  - `login <user_id>`：在配置文件的 `simnow.accounts` 中按 `user_id` 查找
  - `login <broker_id> <user_id> <password> [app_id] [auth_code] [front_trade] [front_md]`：显式指定
- `query_account [user_id]`
- `query_position <instrument_id> [user_id]`
- `order <instrument_id> <price> <volume> <B|S> <O|C> [exchange_id] [user_id]`
- `cancel <order_ref> [order_sys_id] [exchange_id] [instrument_id] [user_id]`
- `sub_md <instrument_id1,instrument_id2,...> [user_id]`
- `disconnect_account <user_id>`：断开某个账户的后端会话
- `shutdown_server`：请求 server 退出（用于测试）
- `exit`

---

## 使用真实 CTP SDK（SimNow）

工程默认 `CTP_USE_STUB=TRUE`。要切到真实 SDK，需要：

1. 准备 CTP SDK 的头文件与动态库  
   **本仓库已经内置了头文件**：`third_party/ctp/include/*.h`，你只需要准备动态库即可。
2. 动态库放置方式有两种：

  CMake 顶层已经设置：

  ```cmake
  set(CTP_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ctp" CACHE PATH "CTP SDK root")
  ```

  你只需要把官方 SDK 的 so 库放到：

  - `third_party/ctp/lib/libthosttraderapi_se.so`
  - `third_party/ctp/lib/libthostmduserapi_se.so`

  然后在项目根目录执行：

  ```bash
  mkdir -p build
  cmake -S . -B build -DCTP_USE_STUB=FALSE
  cmake --build build -j
  ```

---

## 构建产物

- `bin/ctp_server`：TCP server（多账户管理 + CTP adapter）
- `bin/ctp_client`：交互式 client

