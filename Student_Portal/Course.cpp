#include "Course.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
using namespace std;

// courses.txt line format: courseID|courseName|creditHours|teacherUsername
const string Course::COURSES_FILE = "data/courses.txt";

Course::Course()
{
    courseID = 0;
    courseName = "";
    creditHours = 0;
    teacherUsername = "unassigned";
}

Course::Course(int id, string name, int credits, string teacher)
{
    courseID = id;
    courseName = name;
    creditHours = credits;
    teacherUsername = teacher;
}

int Course::getCourseID() { return courseID; }
string Course::getCourseName() { return courseName; }
int Course::getCreditHours() { return creditHours; }
string Course::getTeacherUsername() { return teacherUsername; }

void Course::getCourseDetails()
{
    cout << "Course ID     : " << courseID << endl;
    cout << "Course Name   : " << courseName << endl;
    cout << "Credit Hours  : " << creditHours << endl;
    cout << "Teacher       : " << teacherUsername << endl;
}

void Course::updateCourse()
{
    cout << "Enter new course name: ";
    getline(cin >> ws, courseName);
    cout << "Enter new credit hours: ";
    cin >> creditHours;

    if (updateCourseInFile(*this))
        cout << "Course updated and saved to file successfully!" << endl;
    else
        cout << "Failed to save course update (course ID not found)." << endl;
}

// =======================================================
//                  FILE HANDLING SECTION
// =======================================================

int Course::nextCourseID()
{
    ifstream file(COURSES_FILE);
    int maxID = 100; // courses start at 101
    if (!file.is_open()) return maxID + 1;

    string line;
    while (getline(file, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string idStr;
        getline(ss, idStr, '|');
        int id = atoi(idStr.c_str());
        if (id > maxID) maxID = id;
    }
    file.close();
    return maxID + 1;
}

bool Course::courseExists(int id)
{
    Course temp;
    return loadCourseByID(id, temp);
}

bool Course::loadCourseByID(int id, Course &outCourse)
{
    ifstream file(COURSES_FILE);
    if (!file.is_open()) return false;

    string line;
    while (getline(file, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string idStr, name, creditStr, teacher;
        getline(ss, idStr, '|');
        getline(ss, name, '|');
        getline(ss, creditStr, '|');
        getline(ss, teacher, '|');

        if (atoi(idStr.c_str()) == id)
        {
            outCourse = Course(id, name, atoi(creditStr.c_str()), teacher);
            file.close();
            return true;
        }
    }
    file.close();
    return false;
}

// Interactive: prompt for course info and append to courses.txt
void Course::addCourse()
{
    string name;
    int credits;

    cout << "Enter course name: ";
    getline(cin >> ws, name);
    cout << "Enter credit hours: ";
    cin >> credits;

    int id = nextCourseID();

    ofstream file(COURSES_FILE, ios::app);
    if (!file.is_open())
    {
        cout << "Error: could not open " << COURSES_FILE << " for writing." << endl;
        return;
    }

    file << id << "|" << name << "|" << credits << "|unassigned\n";
    file.close();

    cout << "Course added successfully with Course ID: " << id << endl;
}

void Course::viewAllCourses()
{
    ifstream file(COURSES_FILE);
    if (!file.is_open())
    {
        cout << "No courses found." << endl;
        return;
    }

    cout << "\n------------------------------------------------------------\n";
    cout << "ID    Course Name               Credits   Teacher\n";
    cout << "------------------------------------------------------------\n";

    string line;
    bool any = false;
    while (getline(file, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string idStr, name, creditStr, teacher;
        getline(ss, idStr, '|');
        getline(ss, name, '|');
        getline(ss, creditStr, '|');
        getline(ss, teacher, '|');

        any = true;
        cout.width(6); cout << left << idStr;
        cout.width(26); cout << left << name;
        cout.width(10); cout << left << creditStr;
        cout << teacher << endl;
    }
    file.close();

    if (!any) cout << "(no courses yet)" << endl;
    cout << "------------------------------------------------------------\n";
}

// Rewrite courses.txt setting teacherUsername for a given courseID
bool Course::assignTeacher(int courseID, const string &teacherUsername)
{
    ifstream inFile(COURSES_FILE);
    if (!inFile.is_open()) return false;

    vector<string> lines;
    string line;
    bool found = false;

    while (getline(inFile, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string idStr, name, creditStr, teacher;
        getline(ss, idStr, '|');
        getline(ss, name, '|');
        getline(ss, creditStr, '|');
        getline(ss, teacher, '|');

        if (atoi(idStr.c_str()) == courseID)
        {
            stringstream newLine;
            newLine << idStr << "|" << name << "|" << creditStr << "|" << teacherUsername;
            lines.push_back(newLine.str());
            found = true;
        }
        else
        {
            lines.push_back(line);
        }
    }
    inFile.close();

    if (!found) return false;

    ofstream outFile(COURSES_FILE, ios::trunc);
    if (!outFile.is_open()) return false;
    for (size_t i = 0; i < lines.size(); i++)
        outFile << lines[i] << "\n";
    outFile.close();
    return true;
}

// Rewrite courses.txt replacing the line matching c.getCourseID()
bool Course::updateCourseInFile(const Course &c)
{
    ifstream inFile(COURSES_FILE);
    if (!inFile.is_open()) return false;

    vector<string> lines;
    string line;
    bool found = false;

    while (getline(inFile, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string idStr;
        getline(ss, idStr, '|');

        if (atoi(idStr.c_str()) == c.courseID)
        {
            stringstream newLine;
            newLine << c.courseID << "|" << c.courseName << "|" << c.creditHours << "|" << c.teacherUsername;
            lines.push_back(newLine.str());
            found = true;
        }
        else
        {
            lines.push_back(line);
        }
    }
    inFile.close();

    if (!found) return false;

    ofstream outFile(COURSES_FILE, ios::trunc);
    if (!outFile.is_open()) return false;
    for (size_t i = 0; i < lines.size(); i++)
        outFile << lines[i] << "\n";
    outFile.close();
    return true;
}
