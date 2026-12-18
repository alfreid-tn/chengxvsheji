#pragma once

#include "Menu.h"

namespace sms {

class TeacherMenu : public Menu {
public:
    TeacherMenu(SchoolData& data, const User& teacher,
                const std::filesystem::path& chartTemplate);

private:
    void showMenu() const override;
    bool handleChoice(int choice) override;
    bool hasClasses(const string& action) const;
    bool teachesClass(const std::string& classId) const;
    std::string selectClass(const string& action) const;

    void listStudents() const;
    void searchStudents() const;
    void editStudent();
    void recordGrade();
    void showClassRank() const;
    void showClassStats() const;
    void showClassDistribution() const;
    void importClassGrades();
    void exportReports() const;
    void searchGrades() const;

    const std::vector<std::string> classes_;
    const std::filesystem::path chartTemplate_;
};

}  // namespace sms
