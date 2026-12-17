# Lab5 —— 多线程聊天室（实验四：多线程程序设计）

东莞理工学院《Qt应用程序开发》实验四作业。subdirs 工程，包含 **ChatServer**（服务器）与 **ChatClient**（客户端）两个子项目，
使用 QTcpServer / QTcpSocket 通信，消息格式为 **JSON（每行一个对象）**。

## 功能

- 服务器：启动/停止监听（端口 1967）、记录连接/登录/广播/私聊/退出日志、在线用户列表
- 客户端：登录（昵称、服务器 IP、端口）；聊天页显示消息、在线用户列表、发送/退出
- 广播：任一客户端消息广播到所有在线成员（自己也会回显）
- **选做·私聊**：下拉框选择目标用户后消息只转发给该用户（服务器中转）
- **选做·线程池**：服务器勾选「线程池广播」后，广播动作投递到 QThreadPool 执行，
  跨线程调用采用 `QMetaObject::invokeMethod(..., Qt::QueuedConnection)` 排队回 worker 线程
- 断线处理：客户端退出/关闭后其他人收到 userdisconnected 并刷新用户列表；
  服务器停止时客户端提示断开并回到登录页，可重新连接；非法 JSON 不会导致服务器崩溃

## 协议（JSON，每行一个）

| type | 方向 | 字段 | 说明 |
| --- | --- | --- | --- |
| login | C→S | username | 登录，重名自动加后缀 |
| newuser | S→C | username | 新用户加入 |
| userlist | S→C | userlist [] | 在线用户列表 |
| message | C→S→C | text, sender, to(可选) | 广播或私聊 |
| userdisconnected | S→C | username | 用户离开 |

## 编译运行

Qt 5.12+ / Qt 5.15.2 + MinGW：

```
qmake Lab5.pro
mingw32-make release
```

先运行 `ChatServer\release\ChatServer.exe` 并点击「启动服务器」，再运行多个 `ChatClient\release\ChatClient.exe` 登录即可。
