#pragma once

#include <cstddef>
#include <vector>

namespace sms {

using std::size_t;
using std::vector;

struct ClassStats {
    size_t count;
    int highest;
    int lowest;
    double average;
    size_t passCount;
    size_t failCount;
    double passRatePercent;
};

// scores 只包含同一个班级、同一门课已录入且已校验的成绩（0～100）。
// 有成绩时把统计结果写入 result 并返回 true，空列表返回 false。
bool calculateClassStats(const vector<int>& scores, ClassStats& result);

}  // namespace sms
