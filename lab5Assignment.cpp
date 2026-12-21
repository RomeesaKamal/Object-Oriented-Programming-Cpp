#include <iostream>
using namespace std;

class Student
{
public:
    // Default Constructor
    Student()
    {
        cout << "Student Constructor" << endl;
    }
    // Parameterized Constructor
    Student(int a)
    {
        cout << "Student Constructor with parameter" << endl;
    }
};

class Teacher
{
public:
    Teacher()
    {
        cout << "Teacher Constructor" << endl;
    }
    Teacher(int a)
    {
        cout << "Teacher Constructor with parameter" << endl;
    }
};

int main(void)
{
    int a = 10;
    Student s1;    // Whenever object created, the defualt constructor will be called.
    Student s2(a); // Whenever object created with parameter, the parameterized constructor will be called.
    Teacher t1;
    Teacher t2(a);
    return 0;
}