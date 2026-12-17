#include "Distribution.h"

#include <iostream>
#include <iomanip>
#include <fstream>

namespace sms {

namespace {

// 成绩归入哪一段；越界（<0 或 >100）返回 -1，不计入统计。
int bandOf(int score) {
    if (score < 0 || score > 100) return -1;
    if (score < 60) return 0;
    if (score < 70) return 1;
    if (score < 80) return 2;
    if (score < 90) return 3;
    return 4;
}

// 初始化五个分数段
ScoreDistribution makeEmpty() {
    ScoreDistribution d;
    d.total = 0;

    const char* labels[5] = {"不及格", "及格", "中等", "良好", "优秀"};
    int lo[5] = {0, 60, 70, 80, 90};
    int hi[5] = {59, 69, 79, 89, 100};

    for (int i = 0; i < 5; ++i) {
        Band b;
        b.label = labels[i];
        b.minScore = lo[i];
        b.maxScore = hi[i];
        b.count = 0;
        d.bands.push_back(b);
    }
    return d;
}

}  // namespace

ScoreDistribution buildCourseDistribution(const std::vector<const Student*>& students,
                                          const ScoreRepository& scores,
                                          const std::string& courseId) {
    ScoreDistribution d = makeEmpty();

    for (const Student* s : students) {
        const Score* sc = scores.find(s->id, courseId);
        if (!sc) continue;  // 缺该科成绩，不计入
        int band = bandOf(sc->score);
        if (band < 0) continue;
        d.bands[band].count++;
        d.total++;
    }
    return d;
}

ScoreDistribution buildAllDistribution(const std::vector<const Student*>& students,
                                       const ScoreRepository& scores) {
    ScoreDistribution d = makeEmpty();

    for (const Student* s : students) {
        std::vector<const Score*> list = scores.byStudent(s->id);
        for (const Score* sc : list) {
            int band = bandOf(sc->score);
            if (band < 0) continue;
            d.bands[band].count++;
            d.total++;
        }
    }
    return d;
}

void printDistribution(const ScoreDistribution& d) {
    if (d.total == 0) {
        std::cout << "暂无成绩可统计。\n";
        return;
    }

    std::cout << std::fixed << std::setprecision(1);
    std::cout << "分数段分布（共 " << d.total << " 份成绩）：\n";

    for (const Band& b : d.bands) {
        double percent = d.total > 0 ? b.count * 100.0 / d.total : 0.0;

        // 简易柱状条：每 5% 画一个 #，最少为 0
        int bars = static_cast<int>(percent / 5.0 + 0.5);

        std::cout << "  " << b.minScore << "~" << b.maxScore << "  "
                  << b.label << "  "
                  << b.count << " 人（占比 " << percent << "%）  ";
        for (int i = 0; i < bars; ++i) std::cout << '#';
        std::cout << "\n";
    }
}

bool exportDistributionJs(const ScoreDistribution& d, const std::string& jsPath) {
    std::ofstream out(jsPath, std::ios::trunc);
    if (!out) return false;

    out << "// 由程序自动生成，勿手改\n";
    out << "window.DISTRIBUTION = {\n";
    out << "  total: " << d.total << ",\n";
    out << "  bands: [\n";
    out << std::fixed << std::setprecision(1);
    for (size_t i = 0; i < d.bands.size(); ++i) {
        const Band& b = d.bands[i];
        double percent = d.total > 0 ? b.count * 100.0 / d.total : 0.0;
        out << "    { label: \"" << b.label << "\", range: \""
            << b.minScore << "–" << b.maxScore << "\", count: " << b.count
            << ", percent: " << percent << " }";
        if (i + 1 < d.bands.size()) out << ",";
        out << "\n";
    }
    out << "  ]\n";
    out << "};\n";
    return out.good();
}

}  // namespace sms
