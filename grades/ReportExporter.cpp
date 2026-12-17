#include "ReportExporter.h"
#include "ClassStats.h"
#include "Common.h"

#include "Common.h"
#include "OperationLog.h"
#include "Student.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#endif

namespace sms {
namespace {

bool dirExists(const std::string& path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0 && (st.st_mode & S_IFDIR) != 0;
}

// 递归创建目录（ASCII 路径，避免 Windows 窄字符流的中文路径问题）
bool ensureDir(const std::string& path) {
    if (path.empty()) return false;
    if (dirExists(path)) return true;
    const auto pos = path.find_last_of("/\\");
    if (pos != std::string::npos && pos > 0) {
        if (!ensureDir(path.substr(0, pos))) return false;
    }
#ifdef _WIN32
    if (_mkdir(path.c_str()) != 0) return dirExists(path);
#else
    if (mkdir(path.c_str(), 0755) != 0) return dirExists(path);
#endif
    return true;
}

std::string fmt2(double v) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << v;
    return oss.str();
}

// 20261217_213000 -> 2026-12-17 21:30:00
std::string readableTime(const std::string& stamp) {
    if (stamp.size() < 15) return stamp;
    return stamp.substr(0, 4) + "-" + stamp.substr(4, 2) + "-" + stamp.substr(6, 2) + " " +
           stamp.substr(9, 2) + ":" + stamp.substr(11, 2) + ":" + stamp.substr(13, 2);
}

struct StudentRank {
    std::string id;
    std::string name;
    std::string classId;
    int total = 0;
    int count = 0;
};

}  // namespace

ReportExporter::ReportExporter(const StudentRepository& students,
                               const GradeRepository& grades,
                               const SubjectRepository& subjects,
                               std::string exportRoot,
                               const OperationLog* log, std::vector<std::string> classIds)
    : students_(students), grades_(grades), subjects_(subjects),
      exportRoot_(std::move(exportRoot)), log_(log), classIds_(std::move(classIds)) {}

std::vector<std::string> ReportExporter::subjectList() const {
    std::vector<std::string> out = subjects_.all();
    if (!out.empty()) return out;
    for (const auto& g : grades_.all()) {
        if (std::find(out.begin(), out.end(), g.subject) == out.end())
            out.push_back(g.subject);
    }
    return out;
}

std::string ReportExporter::writeReport(const std::string& category,
                                        const std::string& stamp,
                                        const std::string& content) const {
    if (stamp.size() < 8) return "";
    const std::string date =
        stamp.substr(0, 4) + "-" + stamp.substr(4, 2) + "-" + stamp.substr(6, 2);
    const std::string dir = exportRoot_ + "/" + date + "/" + category;
    if (!ensureDir(dir)) return "";
    const std::string path = dir + "/" + category + "_" + stamp + ".txt";
    return writeTextFile(path, content) ? path : "";
}

std::string ReportExporter::exportStudentInfo(const std::string& stamp) {
    std::ostringstream oss;
    oss << "报表名称：学生信息表\n"
        << "生成时间：" << readableTime(stamp) << "\n"
        << "学生总数：" << students_.inClasses(classIds_).size() << "\n"
        << "学号|姓名|性别|年级|班级|联系方式\n";
    for (const auto* student : students_.inClasses(classIds_)) {
        const auto& s = *student;
        oss << s.id << '|' << s.name << '|' << s.gender << '|' << s.grade << '|'
            << s.classId << '|' << s.phone << '\n';
    }
    return writeReport("student_info", stamp, oss.str());
}

std::string ReportExporter::exportGradeSheet(const std::string& stamp) {
    const auto subs = subjectList();
    std::ostringstream oss;
    oss << "报表名称：全科成绩单\n"
        << "生成时间：" << readableTime(stamp) << "\n"
        << "说明：平均分按已录入科目计算；未录入显示“未录入”。\n"
        << "学号|姓名|班级";
    for (const auto& sub : subs) oss << '|' << subjects_.label(sub);
    oss << "|总分|平均分\n";

    for (const auto* student : students_.inClasses(classIds_)) {
        const auto& s = *student;
        int total = 0;
        int count = 0;
        oss << s.id << '|' << s.name << '|' << s.classId;
        for (const auto& sub : subs) {
            const Grade* g = grades_.find(s.id, sub);
            if (g) {
                oss << '|' << g->score;
                total += g->score;
                ++count;
            } else {
                oss << "|未录入";
            }
        }
        oss << '|' << total << '|' << (count ? fmt2(static_cast<double>(total) / count) : "0.00")
            << '\n';
    }
    return writeReport("grade_sheet", stamp, oss.str());
}

std::string ReportExporter::exportRanking(const std::string& stamp) {
    const auto subs = subjectList();
    std::ostringstream oss;
    oss << "报表名称：成绩排名表\n"
        << "生成时间：" << readableTime(stamp) << "\n"
        << "说明：总分/平均分排名按已录入成绩汇总；同分并列名次。\n\n";

    std::vector<StudentRank> rows;
    for (const auto* student : students_.inClasses(classIds_)) {
        const auto& s = *student;
        StudentRank r{s.id, s.name, s.classId, 0, 0};
        for (const auto& g : grades_.all()) {
            if (g.studentId == s.id) {
                r.total += g.score;
                ++r.count;
            }
        }
        rows.push_back(std::move(r));
    }

    std::vector<StudentRank> ranked;
    std::vector<std::string> noGrade;
    for (const auto& r : rows) {
        if (r.count > 0) ranked.push_back(r);
        else noGrade.push_back(r.id + " " + r.name);
    }
    std::sort(ranked.begin(), ranked.end(), [](const StudentRank& a, const StudentRank& b) {
        if (a.total != b.total) return a.total > b.total;
        return a.id < b.id;
    });

    oss << "【总分排名】\n排名|学号|姓名|班级|总分|平均分|已录科目数\n";
    int lastRank = 0;
    for (size_t i = 0; i < ranked.size(); ++i) {
        // 并列名次：与上一名同分则沿用上一名的名次
        int rank = static_cast<int>(i) + 1;
        if (i > 0 && ranked[i].total == ranked[i - 1].total) rank = lastRank;
        lastRank = rank;
        const auto& r = ranked[i];
        oss << rank << '|' << r.id << '|' << r.name << '|' << r.classId << '|' << r.total
            << '|' << fmt2(static_cast<double>(r.total) / r.count) << '|' << r.count << '\n';
    }
    if (!noGrade.empty()) {
        oss << "未录入任何成绩的学生：";
        for (size_t i = 0; i < noGrade.size(); ++i) {
            if (i) oss << "、";
            oss << noGrade[i];
        }
        oss << '\n';
    }

    for (const auto& sub : subs) {
        struct SubRow {
            std::string id;
            std::string name;
            std::string classId;
            int score;
        };
        std::vector<SubRow> list;
        for (const auto* student : students_.inClasses(classIds_)) {
            const auto& s = *student;
            const Grade* g = grades_.find(s.id, sub);
            if (g) list.push_back({s.id, s.name, s.classId, g->score});
        }
        std::sort(list.begin(), list.end(), [](const SubRow& a, const SubRow& b) {
            if (a.score != b.score) return a.score > b.score;
            return a.id < b.id;
        });
        oss << "\n【单科排名 - " << subjects_.label(sub) << "】\n排名|学号|姓名|班级|成绩\n";
        int lastSubjectRank = 0;
        for (size_t i = 0; i < list.size(); ++i) {
            int rank = static_cast<int>(i) + 1;
            if (i > 0 && list[i].score == list[i - 1].score) rank = lastSubjectRank;
            lastSubjectRank = rank;
            oss << rank << '|' << list[i].id << '|' << list[i].name << '|' << list[i].classId
                << '|' << list[i].score << '\n';
        }
    }
    return writeReport("ranking", stamp, oss.str());
}

std::string ReportExporter::exportStatistics(const std::string& stamp) {
    const auto subs = subjectList();
    std::ostringstream oss;
    oss << "报表名称：班级成绩统计报表\n"
        << "生成时间：" << readableTime(stamp) << "\n"
        << "说明：及格线 60 分；及格率 = 及格人数 / 已录入人数。\n\n";

    std::vector<std::string> classes;
    for (const auto* student : students_.inClasses(classIds_)) {
        const auto& cls = student->classId;
        if (std::find(classes.begin(), classes.end(), cls) == classes.end()) classes.push_back(cls);
    }
    std::sort(classes.begin(), classes.end());

    for (const auto& cls : classes) {
        int studentCount = 0;
        int gradeCount = 0;
        double sum = 0;
        for (const auto* student : students_.inClasses(classIds_)) {
            const auto& s = *student;
            if (s.classId != cls) continue;
            ++studentCount;
            for (const auto& g : grades_.all()) {
                if (g.studentId == s.id) {
                    ++gradeCount;
                    sum += g.score;
                }
            }
        }
        oss << "===== 班级：" << cls << " =====\n";
        oss << "学生数|已录成绩条数|总平均分\n";
        oss << studentCount << '|' << gradeCount << '|'
            << (gradeCount ? fmt2(sum / gradeCount) : "—") << "\n";
        oss << "科目|已录入人数|平均分|最高分|最低分|及格人数|不及格人数|及格率\n";

        for (const auto& sub : subs) {
            std::vector<int> values;
            for (const auto* student : students_.inClasses({cls})) {
                const Grade* grade = grades_.find(student->id, sub);
                if (grade) values.push_back(grade->score);
            }
            ClassStats stats;
            oss << subjects_.label(sub) << '|';
            if (!calculateClassStats(values, stats)) {
                oss << "0|—|—|—|0|0|—\n";
            } else {
                oss << stats.count << '|' << fmt2(stats.average) << '|'
                    << stats.highest << '|' << stats.lowest << '|' << stats.passCount << '|'
                    << stats.failCount << '|' << fmt2(stats.passRatePercent) << "%\n";
            }
        }
        oss << '\n';
    }
    return writeReport("statistics", stamp, oss.str());
}

std::string ReportExporter::exportLogs(const std::string& stamp) {
    if (!log_) return "";
    const auto entries = log_->all();
    std::ostringstream oss;
    oss << "报表名称：操作日志\n"
        << "生成时间：" << readableTime(stamp) << "\n"
        << "日志条数：" << entries.size() << "\n"
        << "时间|账号|角色|操作|详情\n";
    for (const auto& e : entries) {
        oss << e.time << '|' << e.userId << '|' << e.role << '|' << e.action << '|'
            << e.detail << '\n';
    }
    if (entries.empty()) oss << "（暂无操作日志）\n";
    return writeReport("operation_log", stamp, oss.str());
}

std::vector<std::string> ReportExporter::exportAll(const std::string& stamp) {
    std::vector<std::string> paths;
    const std::string p1 = exportStudentInfo(stamp);
    const std::string p2 = exportGradeSheet(stamp);
    const std::string p3 = exportRanking(stamp);
    const std::string p4 = exportStatistics(stamp);
    const std::string p5 = exportLogs(stamp);
    for (const auto& p : {p1, p2, p3, p4, p5})
        if (!p.empty()) paths.push_back(p);
    return paths;
}

}  // namespace sms
