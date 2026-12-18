#include "Student.h"
#include "Course.h"
#include "ResultCard.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
using namespace std;

// enrollments.txt   : studentUsername|courseID
// assignments.txt   : assignmentID|courseID|title|description|dueDate
// submissions.txt   : assignmentID|studentUsername|solutionText|status
// marks.txt         : studentUsername|courseID|marks
// attendance.txt    : studentUsername|courseID|date|status

const string Student::ENROLLMENTS_FILE = "data/enrollments.txt";
const string Student::ASSIGNMENTS_FILE = "data/assignments.txt";
const string Student::SUBMISSIONS_FILE = "data/submissions.txt";
const string Student::MARKS_FILE       = "data/marks.txt";
const string Student::ATTENDANCE_FILE  = "data/attendance.txt";

Student::Student() : User() {}

Student::Student(string u, string p, string n, string e, string ph)
    : User(u, p, "student", n, e, ph) {}

// Read enrollments.txt for this student, then look up course info in courses.txt
void Student::viewCourses()
{
    ifstream file(ENROLLMENTS_FILE);
    if (!file.is_open())
    {
        cout << "You are not enrolled in any course yet." << endl;
        return;
    }

    cout << "\n--- Your Enrolled Courses ---\n";
    string line;
    bool any = false;
    while (getline(file, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string student, courseIdStr;
        getline(ss, student, '|');
        getline(ss, courseIdStr, '|');

        if (student != username) continue;

        Course c;
        if (Course::loadCourseByID(atoi(courseIdStr.c_str()), c))
        {
            any = true;
            cout << "ID " << c.getCourseID() << ": " << c.getCourseName()
                 << " (" << c.getCreditHours() << " credit hrs) - Teacher: "
                 << c.getTeacherUsername() << endl;
        }
    }
    file.close();

    if (!any) cout << "You are not enrolled in any course yet." << endl;
}

// Read assignments.txt and filter to courses the student is enrolled in
void Student::viewAssignments()
{
    ifstream enrollFile(ENROLLMENTS_FILE);
    vector<int> myCourses;
    if (enrollFile.is_open())
    {
        string line;
        while (getline(enrollFile, line))
        {
            if (line.empty()) continue;
            stringstream ss(line);
            string student, courseIdStr;
            getline(ss, student, '|');
            getline(ss, courseIdStr, '|');
            if (student == username) myCourses.push_back(atoi(courseIdStr.c_str()));
        }
        enrollFile.close();
    }

    ifstream file(ASSIGNMENTS_FILE);
    if (!file.is_open())
    {
        cout << "No assignments available." << endl;
        return;
    }

    cout << "\n--- Assignments For Your Courses ---\n";
    string line;
    bool any = false;
    while (getline(file, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string idStr, courseIdStr, title, desc, due;
        getline(ss, idStr, '|');
        getline(ss, courseIdStr, '|');
        getline(ss, title, '|');
        getline(ss, desc, '|');
        getline(ss, due, '|');

        int cid = atoi(courseIdStr.c_str());
        bool enrolled = false;
        for (size_t i = 0; i < myCourses.size(); i++)
            if (myCourses[i] == cid) enrolled = true;
        if (!enrolled) continue;

        any = true;
        cout << "Assignment ID " << idStr << " [Course " << cid << "] " << title
             << " - Due: " << due << "\n   " << desc << endl;
    }
    file.close();

    if (!any) cout << "No assignments available for your courses yet." << endl;
}

// Append the student's submission to submissions.txt
void Student::uploadAssignmentSolution()
{
    int assignmentID;
    string solution;

    cout << "Enter Assignment ID to submit for: ";
    cin >> assignmentID;
    cout << "Enter your solution (single line summary / file path): ";
    getline(cin >> ws, solution);

    ofstream file(SUBMISSIONS_FILE, ios::app);
    if (!file.is_open())
    {
        cout << "Error: could not open " << SUBMISSIONS_FILE << " for writing." << endl;
        return;
    }

    file << assignmentID << "|" << username << "|" << solution << "|Pending\n";
    file.close();

    cout << "Solution submitted successfully and saved to file!" << endl;
}

// Read submissions.txt filtered by this student
void Student::viewAssignmentStatus()
{
    ifstream file(SUBMISSIONS_FILE);
    if (!file.is_open())
    {
        cout << "You have not submitted any assignments yet." << endl;
        return;
    }

    cout << "\n--- Your Submission Status ---\n";
    string line;
    bool any = false;
    while (getline(file, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string assignIdStr, student, solution, status;
        getline(ss, assignIdStr, '|');
        getline(ss, student, '|');
        getline(ss, solution, '|');
        getline(ss, status, '|');

        if (student != username) continue;

        any = true;
        cout << "Assignment ID " << assignIdStr << " -> Status: " << status << endl;
    }
    file.close();

    if (!any) cout << "You have not submitted any assignments yet." << endl;
}

// Read marks.txt filtered by this student
void Student::viewMarks()
{
    ifstream file(MARKS_FILE);
    if (!file.is_open())
    {
        cout << "No marks uploaded yet." << endl;
        return;
    }

    cout << "\n--- Your Marks ---\n";
    string line;
    bool any = false;
    while (getline(file, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string student, courseIdStr, marksStr;
        getline(ss, student, '|');
        getline(ss, courseIdStr, '|');
        getline(ss, marksStr, '|');

        if (student != username) continue;

        any = true;
        Course c;
        string courseName = courseIdStr;
        if (Course::loadCourseByID(atoi(courseIdStr.c_str()), c)) courseName = c.getCourseName();

        cout << courseName << " : " << marksStr << endl;
    }
    file.close();

    if (!any) cout << "No marks uploaded yet." << endl;
}

// Read attendance.txt filtered by this student
void Student::viewAttendance()
{
    ifstream file(ATTENDANCE_FILE);
    if (!file.is_open())
    {
        cout << "No attendance records yet." << endl;
        return;
    }

    cout << "\n--- Your Attendance ---\n";
    string line;
    int present = 0, total = 0;
    while (getline(file, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string student, courseIdStr, date, status;
        getline(ss, student, '|');
        getline(ss, courseIdStr, '|');
        getline(ss, date, '|');
        getline(ss, status, '|');

        if (student != username) continue;

        total++;
        if (status == "Present") present++;
        cout << date << " [Course " << courseIdStr << "] : " << status << endl;
    }
    file.close();

    if (total == 0)
        cout << "No attendance records yet." << endl;
    else
        cout << "Attendance: " << present << "/" << total << " days present." << endl;
}

// Delegates to ResultCard's file-handling helper
void Student::viewResults()
{
    ResultCard::viewResultsForStudent(username);
}
