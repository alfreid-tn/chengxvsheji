#pragma once
// 排名模块：班级总分/平均分排名、单科排名，支持升降序与同分并列。
// 教师菜单和学生菜单共用同一套排序逻辑。
#include <string>
#include <vector>

#include "Student.h"
#include "Grade.h"

namespace sms {

// 排序方向：降序（成绩高在前）或升序（成绩低在前）
enum class RankOrder { Desc, Asc };
enum class RankMetric { Average, Total };

// 一条排名结果
struct RankEntry {
    const Student* student;   // 学生档案指针
    int total;                 // 已录入科目总分
    int courseCount;           // 已录入科目门数
    double average;            // 平均分
    int courseScore;           // 单科成绩（单科排名时有效；总分排名为 -1）
    int rank;                  // 名次，同分并列
};

// 计算班级排名。
// students  : 待排名学生（通常为本班学生）
// scores    : 成绩仓储
// courseId  : 为空表示按总分/平均分排名；非空表示按该单科成绩排名
// order     : 降序 / 升序
// metric 为空科目时决定按平均分或总分排；只给有对应成绩的学生排名。
std::vector<RankEntry> buildClassRank(const std::vector<const Student*>& students,
                                      const GradeRepository& scores,
                                      const std::string& courseId,
                                      RankOrder order,
                                      RankMetric metric = RankMetric::Average);

}  // namespace sms
