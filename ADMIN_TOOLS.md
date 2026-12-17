# 管理员工具与验收

## 编译和运行

在仓库根目录执行以下命令。第二条命令指定一个单独的测试数据目录。

```bash
c++ -std=c++17 -Iadmin -Iaccounts -Istudents -Icommon \
    admin/AdminData.cpp admin/AdminTools.cpp admin/OperationLog.cpp \
    common/Common.cpp \
    students/StudentRepository.cpp examples/admin_data_demo.cpp -o /tmp/admin_data_demo
/tmp/admin_data_demo /tmp/chengxvsheji-admin-demo-data
```

## 验收顺序

1. 选择数据维护，依次新增班级、学生和科目，再录入一笔 59 分。
2. 改分为 60，再输入 `60abc`。检查系统拒绝非法输入，成绩仍为 60。
3. 按账号 `A001-demo` 或用关键词「成绩 修改」检索日志。导出文件保存在测试目录的 `audit_export.txt`。
4. 测试清空日志时输入 `YES`。清空后保留管理员执行清空的记录。

演示入口模拟已登录管理员，正式菜单要传入已认证的用户。

## 接入小组主程序

- **管理员入口**。登录成功后调用 `runAdminTools(me, dataDirectory, data.log, cin, cout)`。数据目录应与其他角色共用。从数据维护子菜单返回后也要重新加载可能改过的档案和成绩。
- **密码存储**。新增、重置或改密时调用 `PasswordHasher::makeSalt()` 和 `PasswordHasher::hash(password, salt)`，在 `users.txt` 里保存 `User::salt` 和 `User::pwdHash`。登录时用 `PasswordHasher::verify(password, user.salt, user.pwdHash)`。新记录使用标准库 `std::hash` 的加盐哈希（`simple-hash$` 前缀），只保存盐和哈希，不存明文。
- **输入校验**。教师录分可用 `parseIntInRange(readLine(prompt), 0, 100, score)`。返回 `false` 时保留原分并显示提示。管理员改分和录入学分已复用这一组校验函数。
- **操作日志**。主程序和管理员工具共用 `OperationLog`。登录、改密、资料查询或修改、批量导入和导出时调用 `data.log.addlog(账号, 角色名称, 操作, 结果)`。失败也要传结果，例如 `data.log.addlog(id, "教师", "登录", "失败")`。个人登录记录仍从 `login_records.txt` 读取。日志只传账号、操作与结果，密码字段不作为日志内容。管理员维护、日志检索和导出已接入演示菜单。
- **数据格式**。学生档案沿用 `学号|姓名|性别|年级|班级编号|联系方式`，班级绑定沿用 `班级编号|教师工号`。合并时核对科目和成绩读写，管理员模块采用 `课程编号|课程名称|学分` 与 `学号|课程编号|成绩`。

正式程序在管理员菜单第 12 项进入这些工具。
