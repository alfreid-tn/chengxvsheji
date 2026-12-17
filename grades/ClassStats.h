#pragma once

#include <vector>
using namespace std;

namespace sms {

struct ClassStats {
    int count;
    int highest;
    int lowest;
    double average;
    int passCount;//及格数量
    int failCount;//不及格数量
    double passRatePercent;
};

// scores 只包含同一个班级、同一门课已录入且已校验的成绩（0～100）。
// 成功时把统计结果写入 result。空列表或人数超过 int 能表示的范围时返回 false。
bool calculateClassStats(const vector<int>& scores, ClassStats& result);

}  // namespace sms
