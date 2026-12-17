#pragma once
// 成绩分数段分布：统计各分数段人数与占比，作为饼图/柱状图的数据源。
#include <string>
#include <vector>
#include "Student.h"
#include "Score.h"

namespace sms {

struct Band {
    std::string label;   // 不及格 / 及格 / 中等 / 良好 / 优秀
    int minScore;       // 段下限（含）
    int maxScore;       // 段上限（含）
    int count;          // 该段人数（成绩份数）
};

struct ScoreDistribution {
    std::vector<Band> bands;
    int total;          // 纳入统计的成绩份数
};

// 统计给定学生集合在某门课上的分数段分布；缺该科成绩的学生不计入。
ScoreDistribution buildCourseDistribution(const std::vector<const Student*>& students,
                                         const ScoreRepository& scores,
                                         const std::string& courseId);

// 统计给定学生集合在所有已录入科目上的成绩分布（不区分课程）。
ScoreDistribution buildAllDistribution(const std::vector<const Student*>& students,
                                       const ScoreRepository& scores);

// 控制台打印分布表：每段显示区间、人数、占比和简易柱状条。
void printDistribution(const ScoreDistribution& d);

// 把分布结果导出为 JS 数据文件（window.DISTRIBUTION = {...}），供 web_ui 页面加载真实数据。
// 写出成功返回 true；文件无法打开时返回 false，网页回退演示数据。
bool exportDistributionJs(const ScoreDistribution& d, const std::string& jsPath);

}  // namespace sms
