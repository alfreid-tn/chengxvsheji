#include <iostream>
#include <vector>
#include <string>
using namespace std;

struct Student{
	string id;
	string name;
	int score;
};
//录入学生（学生列表，学号，姓名，分数）
bool addStudent(vector<Student>& stulist,const string &id,const string &name,int score)
{
    //成绩校验：0~100
	if(score<0||score>100)
	{
		cout<<"录入失败：成绩越界!"<<endl;
		return false;
		}	
	//简单判断学号不重复
	for(auto &s:stulist)
	{
		if(s.id==id)
		{
			cout<<"录入失败：学号已存在"<<endl;
			return false; 
		}
	 }
	 stulist.push_back({id,name,score});
	 cout<<"录入成功"<<endl;
	 return true; 
 } 
 //改分：根据学号修改分数
 bool changeScore(vector<Student>& stulist,const string&id,int newScore)
 {
 	if(newScore<0||newScore>100)
 	{
 		cout<<"改分失败：成绩越界！"<<endl;
 		return false;
	 }
   for(auto &s:stulist)
  {
  	if(s.id==id)
  	{
  		s.score=newScore;
  		cout<<"改分成功,新分数："<<newScore<<endl;
  		return true;
	  }
  }
  cout<<"改分失败：找不到该学生"<<endl;
  return false;
}
//查询：按学号查询
void queryStudent(const vector<Student>& stulist,const string &id)
{
	for(auto &s:stulist)
	{
		if(s.id==id)
		{
			cout<<"查询结果：学号"<<s.id<<",姓名"<<s.name<<",分数"<<s.score<<endl;
			return;
		}
	}
	cout<<"查询失败：没有该学生"<<endl;
 } 
