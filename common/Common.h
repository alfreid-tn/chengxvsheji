#pragma once
// 全组共用的小工具：控制台编码、输入清洗、字符串处理
#include <string>
#include <vector>
#include <iostream>

using namespace std;

namespace sms {

// Windows 控制台默认 GBK，UTF-8 源码里的中文会显示成乱码。
// 程序启动时调用一次，把控制台切到 UTF-8。
void initConsole();

// 安全读取一整行，避免 getline 与 cin >> 混用后读到空行
string readLine(const string& prompt);

// 读取菜单编号，输入结束时返回 0，非法输入返回 -1。
int askChoice(int maxChoice = 12);

// 把账号或课程编号转换成可安全用于目录和文件名的字符。
string fileKey(const string& id);

// 去首尾空白
string trim(const string& s);
vector<string> splitFields(const string& line);

// 整段输入必须合法，失败时保留原输出值。
bool parseIntInRange(const string& text, int minimum, int maximum, int& value);
bool parseNonNegativeNumber(const string& text, double& value);

// 判断两个文件路径是否指向同一个文件。
bool sameFile(const string& first, const string& second);

// 先写临时文件，完整写入后再替换正式文件。
bool writeTextFile(const string& path, const string& text);

// 当前本地时间 "YYYY-MM-DD HH:MM:SS"
string nowTimestamp();

// 紧凑时间戳 "YYYYMMDD_HHMMSS"，用于报表文件名
string nowStamp();

// 数据文件定位：优先 ./data/xxx，其次 ../data/xxx（在 build 目录里运行时）
string resolveDataPath(const string& filename);

// 报表根目录定位：优先 ./exports，其次 ../exports；都不存在时返回 ./exports
string resolveExportRoot();

}  // namespace sms
