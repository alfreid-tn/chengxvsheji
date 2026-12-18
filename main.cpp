#include "AdminMenu.h"
#include "AppData.h"
#include "Common.h"
#include "Menu.h"
#include "StudentMenu.h"
#include "TeacherMenu.h"

#include <exception>
#include <iostream>
#include <memory>
#include <string>

using namespace std;
using namespace sms;
namespace fs = filesystem;

namespace {

static void showWelcomeMenu()
{
    cout<<"              欢迎登录！\n";
    cout<<"╔═══════════════════════════════════════════════╗\n";
    cout<<"║                学生管理系统                   ║\n";
    cout<<"╠═══════════════════════════════════════════════╣\n";
    cout<<"║                                               ║\n";
    cout<<"║            1.学生登录                         ║\n";
    cout<<"║                                               ║\n";
    cout<<"║            2.教师登录                         ║\n";
    cout<<"║                                               ║\n";
    cout<<"║            3.管理员登录                       ║\n";
    cout<<"║                                               ║\n";
    cout<<"║            0.退出当前系统                     ║\n";
    cout<<"║                                               ║\n";
    cout<<"╚═══════════════════════════════════════════════╝\n\n";
    cout<<"请选择您的操作： ";
}



int runApplication(const fs::path& directory, const fs::path& chartTemplate) {
    if (!prepareDataDirectory(directory)) {
        cerr << "无法准备数据文件，请检查课程、成绩和旧数据的格式与读写权限。\n";
        return 1;
    }

    SchoolData data(directory);
    if (!data.load()) {
        cerr << "加载数据失败，请检查 " << directory.string() << " 中的数据文件。\n";
        return 1;
    }
    if (data.users.all().empty()) {
        cout << "尚无账号，请先用 --init-admin 初始化，或用 --demo 启动演示。\n";
        return 0;
    }

    while (true) {
        showWelcomeMenu();
        User user;
        // 登录成功后，由父类指针管理实际的角色菜单。
        unique_ptr<Menu> menu;
        switch (askChoice()) {
            case 1:
                if (login(data, Role::Student, user)) {
                    menu = make_unique<StudentMenu>(data, user);
                }
                break;
            case 2:
                if (login(data, Role::Teacher, user)) {
                    menu = make_unique<TeacherMenu>(data, user, chartTemplate);
                }
                break;
            case 3:
                if (login(data, Role::Admin, user)) {
                    menu = make_unique<AdminMenu>(data, user);
                }
                break;
            case 0: cout << "再见。\n"; return 0;
            default: cout << "无效选项，请输入 0-3。\n"; break;
        }

        // 父类统一运行流程，再通过虚函数调用对应角色的菜单。
        if (menu && !menu->run()) {
            cerr << "无法重载数据，请检查数据文件后重新启动。\n";
            return 1;
        }
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    initConsole();
    const string mode = argc > 1 ? argv[1] : "";
    const bool demo = mode == "--demo";
    const bool initAdmin = mode == "--init-admin";
    if (mode == "--help" || argc > 3 || (argc == 3 && !demo && !initAdmin) ||
        (mode.rfind("-", 0) == 0 && !demo && !initAdmin)) {
        cout << "用法：" << argv[0] << " [数据目录] | --demo [演示目录] | --init-admin [数据目录]\n";
        return mode == "--help" ? 0 : 1;
    }

    try {
        const fs::path chartTemplate = fs::absolute(argv[0]).parent_path() / "score_distribution.html";
        if (initAdmin) return initAdministrator(argc == 3 ? argv[2] : "data") ? 0 : 1;
        if (demo) {
            const fs::path directory = argc == 3 ? argv[2] : "demo-data";
            if (!seedDemoData(directory)) {
                cerr << "无法创建演示数据，请使用空目录或之前使用过的演示目录。\n";
                return 1;
            }
            return runApplication(directory, chartTemplate);
        }
        return runApplication(mode.empty() ? "data" : mode, chartTemplate);
    } catch (const exception& error) {
        cerr << "程序无法继续：" << error.what() << '\n';
        return 1;
    }
}
