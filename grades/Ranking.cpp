#include "Ranking.h"

#include <algorithm>

namespace sms {

namespace {

// 取某学生某科成绩；没有成绩返回 -1
int scoreOf(const GradeRepository& scores, const std::string& sid,
            const std::string& courseId) {
    const Grade* s = scores.find(sid, courseId);
    return s ? s->score : -1;
}

// 取某学生已录入科目的总分与门数
int totalOf(const GradeRepository& scores, const std::string& sid, int& count) {
    std::vector<const Grade*> list = scores.byStudent(sid);
    int total = 0;
    for (const auto* s : list) total += s->score;
    count = static_cast<int>(list.size());
    return total;
}

double rankKey(const RankEntry& e, bool byCourse, RankMetric metric) {
    if (byCourse) return e.courseScore;
    if (metric == RankMetric::Total) return e.total;
    return e.average;
}

}  // namespace

std::vector<RankEntry> buildClassRank(const std::vector<const Student*>& students,
                                      const GradeRepository& scores,
                                      const std::string& courseId,
                                      RankOrder order, RankMetric metric) {
    std::vector<RankEntry> entries;
    bool byCourse = !courseId.empty();
    bool desc = (order == RankOrder::Desc);

    for (const Student* s : students) {
        int count = 0;
        int total = totalOf(scores, s->id, count);
        if (count == 0) continue;
        double average = static_cast<double>(total) / count;

        int courseScore = -1;
        if (byCourse) {
            courseScore = scoreOf(scores, s->id, courseId);
            if (courseScore < 0) continue;  // 缺该科成绩，不进单科榜
        }

        RankEntry e;
        e.student = s;
        e.total = total;
        e.courseCount = count;
        e.average = average;
        e.courseScore = courseScore;
        e.rank = 0;
        entries.push_back(e);
    }

    std::sort(entries.begin(), entries.end(),
              [&](const RankEntry& a, const RankEntry& b) {
                  double ka = rankKey(a, byCourse, metric);
                  double kb = rankKey(b, byCourse, metric);
                  if (ka != kb) return desc ? ka > kb : ka < kb;
                  return a.student->id < b.student->id;  // 同分按学号兜底
              });

    for (size_t i = 0; i < entries.size(); ++i) {
        if (i == 0) {
            entries[i].rank = 1;
        } else {
            double prev = rankKey(entries[i - 1], byCourse, metric);
            double cur = rankKey(entries[i], byCourse, metric);
            if (cur == prev) {
                entries[i].rank = entries[i - 1].rank;  // 同分并列
            } else {
                entries[i].rank = static_cast<int>(i) + 1;
            }
        }
    }

    return entries;
}

}  // namespace sms
