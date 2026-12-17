#pragma once
// 全组共用的小工具：控制台编码、输入清洗、字符串处理
#include <string>
#include <vector>
#include <iostream>

namespace sms {

// Windows 控制台默认 GBK，UTF-8 源码里的中文会显示成乱码。
// 程序启动时调用一次，把控制台切到 UTF-8。
void initConsole();

// 安全读取一整行，避免 getline 与 cin >> 混用后读到空行
std::string readLine(const std::string& prompt);

// 去首尾空白
std::string trim(const std::string& s);
std::vector<std::string> splitFields(const std::string& line);

// 先写临时文件，完整写入后再替换正式文件。
bool writeTextFile(const std::string& path, const std::string& text);

// 当前本地时间 "YYYY-MM-DD HH:MM:SS"
std::string nowTimestamp();

// 紧凑时间戳 "YYYYMMDD_HHMMSS"，用于报表文件名
std::string nowStamp();

// 数据文件定位：优先 ./data/xxx，其次 ../data/xxx（在 build 目录里运行时）
std::string resolveDataPath(const std::string& filename);

// 报表根目录定位：优先 ./exports，其次 ../exports；都不存在时返回 ./exports
std::string resolveExportRoot();

}  // namespace sms
