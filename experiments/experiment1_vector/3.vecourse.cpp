#include <iostream>
#include <vector>
#include <string>
using namespace std;

typedef struct {
    string num;     
    string name;    
    double credit;  
} Course;

int main() {
    vector<Course> courses;

    Course c1;
    c1.num = "C001";
    c1.name = "高等数学";
    c1.credit = 5.0;
    courses.push_back(c1);

    Course c2;
    c2.num = "C002";
    c2.name = "大学英语";
    c2.credit = 2.0;
    courses.push_back(c2);

    Course c3;
    c3.num = "C003";
    c3.name = "C++程序设计";
    c3.credit = 3.0;
    courses.push_back(c3);

    for (int i = 0; i < courses.size(); i++) {
        cout << courses[i].num << " "
             << courses[i].name << " "
             << courses[i].credit << endl;
    }

    return 0;
}