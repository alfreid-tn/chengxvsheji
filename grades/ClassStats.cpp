#include "ClassStats.h"//班级单科统计

#include <climits>//获取整数类型的取值上限和下限

using namespace std;

namespace sms {

bool calculateClassStats(const vector<int>& scores, ClassStats& result) {
    if (scores.empty() || scores.size() > INT_MAX) {
        return false;
    }

    const int passingScore = 60;
    ClassStats stats;
    stats.count = (int)scores.size();
    // 用第一条成绩作为最高分和最低分的起点。
    stats.highest = scores[0];
    stats.lowest = scores[0];
    stats.average = 0.0;
    stats.passCount = 0;
    stats.failCount = 0;
    stats.passRatePercent = 0.0;

    double total = 0.0;
    for (int score : scores) {
        total += score;
        if (score > stats.highest) {
            stats.highest = score;
        }
        if (score < stats.lowest) {
            stats.lowest = score;
        }
        if (score >= passingScore) {
            ++stats.passCount;
        }
    }

    stats.average = total / stats.count;
    stats.failCount = stats.count - stats.passCount;
    stats.passRatePercent = 100.0 * stats.passCount / stats.count;
    result = stats;
    return true;
}

}  // namespace sms
