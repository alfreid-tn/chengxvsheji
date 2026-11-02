#include <iostream>
#include <vector>
using namespace std;
typedef struct{
    char name[20];
    char num[20];
}Teacher;
int main(){
    vector<Teacher>teacher;
    Teacher t;
    while(1){
        cout<<"请输入教师工号（若需要退出输入，请输入0）:"<<endl;
        cin>>t.num;
        if(t.num[0]=='0')
            break;
        cout<<"请输入教师姓名:"<<endl;
        cin>>t.name;
        teacher.push_back(t);
        cout<<"已添加到教师列表中"<<endl;
    }
    return 0;
}
