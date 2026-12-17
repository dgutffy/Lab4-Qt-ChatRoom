# Lab4-Qt-ChatRoom

Qt 应用程序开发 · 实验四 多线程程序设计 —— 基于 Qt 的多用户聊天室。

## 运行环境

- Qt 5.12.11 + MinGW 64-bit
- Windows 64 位

## 项目结构

```
Lab4.pro                 总工程（subdirs）
ChatServer/              服务器子项目
  Chatserver.h/.cpp      QTcpServer，管理所有连接与广播
  serverworker.h/.cpp    单个客户端连接（QTcpSocket + QDataStream + JSON）
  mainwindow.h/.cpp/.ui  服务器界面与日志
ChatClient/              客户端子项目
  chatclient.h/.cpp      客户端网络层
  mainwindow.h/.cpp/.ui  登录页 / 聊天页（QStackedWidget）
```

## 功能

- 客户机 / 服务器模型，多客户端同时在线
- 消息广播到所有成员，不重不漏
- 在线用户列表实时同步（服务器广播完整 userlist，客户端清空重建）
- 客户端主动退出、异常断开均能自动清理，服务器不崩溃
- 昵称重复检测、连接失败提示、服务器启停状态明确
- 选做：私聊（双击用户列表中的名字）

## 消息协议

客户端与服务器之间使用 `QDataStream` 发送长度前缀 + UTF-8 JSON：

| type | 方向 | 字段 | 说明 |
|---|---|---|---|
| login | C → S | text=昵称 | 登录 |
| message | C → S | text=内容 | 群发消息 |
| logout | C → S | — | 主动退出 |
| private | C → S | target=昵称, text=内容 | 私聊（选做） |
| newuser | S → C | username | 有新用户加入 |
| message | S → C | sender, text | 广播消息 |
| userlist | S → C | userlist=昵称数组 | 全量在线列表 |
| userdisconnected | S → C | username | 某用户离开 |
| private | S → C | sender, target, text | 私聊转发 |
| error | S → C | text=原因 | 昵称重复、未登录等 |

## 运行方法

1. 用 Qt Creator 打开 `Lab4.pro`，套件选 `Desktop Qt 5.12.11 MinGW 64-bit`，构建。
2. 先运行 **ChatServer**，点击“启动服务器”（监听 8888 端口）。
3. 再运行 **ChatClient**（可多开），服务器地址填 `127.0.0.1`，使用不同昵称登录。
4. 也可以直接运行 `启动服务器.bat` 和 `启动客户端.bat`（已配置 Qt 运行库路径）。

## 说明

本实现与课堂视频一致：服务器采用 Qt 事件驱动的单线程模型（`readyRead` 触发，不阻塞界面），
线程池（选做）未实现。
