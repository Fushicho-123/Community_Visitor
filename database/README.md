# 数据库说明

## 当前数据库

Web 版注册/登录信息保存在：

```text
database\community_visitor.db
```

程序首次启动时会自动创建这个数据库和 `users` 表，不需要手动建表。

## 查看注册信息

1. 安装并打开 **DB Browser for SQLite**。
2. 点击“打开数据库”，选择 `database\community_visitor.db`。
3. 在“数据库结构”中确认有 `users` 表。
4. 在“浏览数据”中选择 `users` 表，即可看到所有注册用户。

或者在“执行 SQL”中运行：

```sql
SELECT id, username, role, created_at FROM users ORDER BY id;
```

`users` 表的字段：

| 字段 | 说明 |
|---|---|
| `id` | 用户 ID，自增主键 |
| `username` | 用户名，唯一，不区分大小写 |
| `password_hash` | PBKDF2-HMAC-SHA256 加盐哈希，不是明文密码 |
| `salt` | 随机盐 |
| `role` | `admin` / `guard` / `user` |
| `created_at` | 创建时间（UTC） |

默认账号：

| 用户名 | 初始密码 | 角色 |
|---|---|---|
| `admin` | `admin123` | 管理员 |
| `guard` | `guard123` | 门岗 |

新注册的账号角色为 `user`。每注册一个账号，`users` 表就会多一行。密码哈希和盐也保存在这一行里。

## 运行时文件

- `community_visitor.db`：当前数据库文件。
- `community_visitor.db-wal`、`community_visitor.db-shm`：SQLite 运行时临时文件。程序运行时不要手动删除它们。
- 如需备份，先停止 C++ 服务，再复制 `community_visitor.db`；或者同时复制 `-wal` 和 `-shm` 文件。
- `legacy\sqlite_demo.db`：早期控制台 SQLite 演示数据库，与当前 Web 用户无关，可以保留作记录。

## 重置数据库

停止 C++ 服务后，删除 `database\community_visitor.db`（以及同名的 `-wal`、`-shm` 文件），重新启动程序即可重新自动建表并生成 `admin`、`guard` 两个默认账号。

数据库文件被 `.gitignore` 忽略，不会提交到 Git。
