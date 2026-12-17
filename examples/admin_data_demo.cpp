#include "AdminTools.h"
#include "OperationLog.h"

#include <filesystem>

#include <iostream>

using namespace std;

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "用法：admin_data_demo 测试数据目录\n";
        return 1;
    }

    // 只在独立演示中模拟登录成功，正式菜单传入实际认证的账号。
    sms::User demoAdmin;
    demoAdmin.id = "A001-demo";
    demoAdmin.role = sms::Role::Admin;

    cout << "管理员工具演示，请使用测试数据目录。\n";
    const filesystem::path directory(argv[1]);
    const sms::OperationLog log((directory / "logs.txt").string());
    sms::runAdminTools(demoAdmin, argv[1], log, cin, cout);
    return 0;
}
