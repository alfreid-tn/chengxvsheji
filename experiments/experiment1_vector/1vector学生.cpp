#include <iostream>
#include <vector>
using namespace std;
typedef struct{
    char name[20];
    char num[20];
}Student;
int main(){
    vector<Student>student;
    Student s;
    while(1){
        cout<<"请输入学生学号（若需要退出输入，请输入0）:"<<endl;
        cin>>s.num;
        if(s.num[0]=='0')
            break;
        cout<<"请输入学生姓名:"<<endl;
        cin>>s.name;
        student.push_back(s);
        cout<<"已添加到学生列表中"<<endl;
    }
    return 0;
}
