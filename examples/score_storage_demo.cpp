#include <fstream>
#include <iostream>
#include <string>
using namespace std;
int main(int argc, char* argv[]) {
    const char* filePath = "scores_demo.txt";

    if (argc != 2) {
        cerr << "请输入 save 或 read。\n";
        return 1;
    }

    const string action = argv[1];

    if (action == "save") {
        ofstream file(filePath);
        file << "S001 C001 60\n";
        file.close();

        if (!file) {
            cerr << "成绩保存失败。\n";
            return 1;
        }

        cout << "已保存 S001 C001 60\n";
        return 0;
    }

    if (action == "read") {
        ifstream file(filePath);
        string studentId;
        string courseId;
        int score;

        if (!(file >> studentId >> courseId >> score)) {
            cerr << "成绩读取失败，请先运行 save。\n";
            return 1;
        }

        cout << "读到成绩 " << studentId << ' '
                  << courseId << ' ' << score << '\n';
        return 0;
    }

    cerr << "请输入 save 或 read。\n";
    return 1;
}