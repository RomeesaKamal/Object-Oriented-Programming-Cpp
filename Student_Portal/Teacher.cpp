#include "Teacher.h"
#include "Course.h"
#include "ResultCard.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
using namespace std;

// Shared data files (same layout as used by Student.cpp)
static const string ASSIGNMENTS_FILE = "data/assignments.txt"; // id|courseID|title|desc|due
static const string SUBMISSIONS_FILE = "data/submissions.txt"; // assignID|student|solution|status
static const string MARKS_FILE       = "data/marks.txt";       // student|courseID|marks
static const string ATTENDANCE_FILE  = "data/attendance.txt";  // student|courseID|date|status

Teacher::Teacher() : User() {}

Teacher::Teacher(string u, string p, string n, string e, string ph)
    : User(u, p, "teacher", n, e, ph) {}

static int nextAssignmentID()
{
    ifstream file(ASSIGNMENTS_FILE);
    int maxID = 0;
    if (!file.is_open()) return 1;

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

// Append a new assignment row to assignments.txt
void Teacher::createAssignment()
{
    int courseID;
    string title, desc, due;

    cout << "Enter Course ID to assign for: ";
    cin >> courseID;

    if (!Course::courseExists(courseID))
    {
        cout << "No such course exists. Ask admin to create it first." << endl;
        return;
    }

    cout << "Enter assignment title: ";
    getline(cin >> ws, title);
    cout << "Enter assignment description: ";
    getline(cin, desc);
    cout << "Enter due date (e.g. 2026-12-30): ";
    getline(cin, due);

    int id = nextAssignmentID();

    ofstream file(ASSIGNMENTS_FILE, ios::app);
    if (!file.is_open())
    {
        cout << "Error: could not open " << ASSIGNMENTS_FILE << " for writing." << endl;
        return;
    }

    file << id << "|" << courseID << "|" << title << "|" << desc << "|" << due << "\n";
    file.close();

    cout << "Assignment created successfully with ID: " << id << endl;
}

// Read submissions.txt and show ones still marked "Pending"
void Teacher::viewPendingAssignments()
{
    ifstream file(SUBMISSIONS_FILE);
    if (!file.is_open())
    {
        cout << "No submissions yet." << endl;
        return;
    }

    cout << "\n--- Pending Submissions ---\n";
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

        if (status != "Pending") continue;

        any = true;
        cout << "Assignment " << assignIdStr << " | Student: " << student
             << " | Solution: " << solution << endl;
    }
    file.close();

    if (!any) cout << "No pending submissions." << endl;
}

// Read every row of submissions.txt (all statuses)
void Teacher::viewUploadedAssignments()
{
    ifstream file(SUBMISSIONS_FILE);
    if (!file.is_open())
    {
        cout << "No submissions yet." << endl;
        return;
    }

    cout << "\n--- All Submitted Assignments ---\n";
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

        any = true;
        cout << "Assignment " << assignIdStr << " | Student: " << student
             << " | Status: " << status << " | Solution: " << solution << endl;
    }
    file.close();

    if (!any) cout << "No submissions yet." << endl;
}

// Rewrite submissions.txt updating the status field for one (assignmentID, student) pair
void Teacher::updateAssignmentStatus()
{
    int assignmentID;
    string student, newStatus;

    cout << "Enter Assignment ID: ";
    cin >> assignmentID;
    cout << "Enter student username: ";
    cin >> student;
    cout << "Enter new status (Approved/Rejected/Pending): ";
    cin >> newStatus;

    ifstream inFile(SUBMISSIONS_FILE);
    if (!inFile.is_open())
    {
        cout << "No submissions found." << endl;
        return;
    }

    vector<string> lines;
    string line;
    bool found = false;

    while (getline(inFile, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string idStr, stu, solution, status;
        getline(ss, idStr, '|');
        getline(ss, stu, '|');
        getline(ss, solution, '|');
        getline(ss, status, '|');

        if (atoi(idStr.c_str()) == assignmentID && stu == student)
        {
            stringstream newLine;
            newLine << idStr << "|" << stu << "|" << solution << "|" << newStatus;
            lines.push_back(newLine.str());
            found = true;
        }
        else
        {
            lines.push_back(line);
        }
    }
    inFile.close();

    if (!found)
    {
        cout << "No matching submission found." << endl;
        return;
    }

    ofstream outFile(SUBMISSIONS_FILE, ios::trunc);
    for (size_t i = 0; i < lines.size(); i++)
        outFile << lines[i] << "\n";
    outFile.close();

    cout << "Status updated and saved to file!" << endl;
}

// Rewrite submissions.txt replacing the solution text (teacher correcting on behalf of student)
void Teacher::updateSolution()
{
    int assignmentID;
    string student, newSolution;

    cout << "Enter Assignment ID: ";
    cin >> assignmentID;
    cout << "Enter student username: ";
    cin >> student;
    cout << "Enter corrected solution text: ";
    getline(cin >> ws, newSolution);

    ifstream inFile(SUBMISSIONS_FILE);
    if (!inFile.is_open())
    {
        cout << "No submissions found." << endl;
        return;
    }

    vector<string> lines;
    string line;
    bool found = false;

    while (getline(inFile, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string idStr, stu, solution, status;
        getline(ss, idStr, '|');
        getline(ss, stu, '|');
        getline(ss, solution, '|');
        getline(ss, status, '|');

        if (atoi(idStr.c_str()) == assignmentID && stu == student)
        {
            stringstream newLine;
            newLine << idStr << "|" << stu << "|" << newSolution << "|" << status;
            lines.push_back(newLine.str());
            found = true;
        }
        else
        {
            lines.push_back(line);
        }
    }
    inFile.close();

    if (!found)
    {
        cout << "No matching submission found." << endl;
        return;
    }

    ofstream outFile(SUBMISSIONS_FILE, ios::trunc);
    for (size_t i = 0; i < lines.size(); i++)
        outFile << lines[i] << "\n";
    outFile.close();

    cout << "Solution updated and saved to file!" << endl;
}

// Append (or update) a mark entry in marks.txt
void Teacher::uploadMarks()
{
    string student;
    int courseID;
    float marks;

    cout << "Enter student username: ";
    cin >> student;
    cout << "Enter Course ID: ";
    cin >> courseID;
    cout << "Enter marks (0-100): ";
    cin >> marks;

    // Try to update an existing row first
    ifstream inFile(MARKS_FILE);
    vector<string> lines;
    bool found = false;

    if (inFile.is_open())
    {
        string line;
        while (getline(inFile, line))
        {
            if (line.empty()) continue;
            stringstream ss(line);
            string stu, cidStr, marksStr;
            getline(ss, stu, '|');
            getline(ss, cidStr, '|');
            getline(ss, marksStr, '|');

            if (stu == student && atoi(cidStr.c_str()) == courseID)
            {
                stringstream newLine;
                newLine << stu << "|" << courseID << "|" << marks;
                lines.push_back(newLine.str());
                found = true;
            }
            else
            {
                lines.push_back(line);
            }
        }
        inFile.close();
    }

    if (found)
    {
        ofstream outFile(MARKS_FILE, ios::trunc);
        for (size_t i = 0; i < lines.size(); i++)
            outFile << lines[i] << "\n";
        outFile.close();
    }
    else
    {
        ofstream outFile(MARKS_FILE, ios::app);
        outFile << student << "|" << courseID << "|" << marks << "\n";
        outFile.close();
    }

    cout << "Marks saved to file successfully!" << endl;
}

// Append an attendance record to attendance.txt
void Teacher::markAttendance()
{
    string student, date, status;
    int courseID;

    cout << "Enter student username: ";
    cin >> student;
    cout << "Enter Course ID: ";
    cin >> courseID;
    cout << "Enter date (e.g. 2026-12-14): ";
    cin >> date;
    cout << "Enter status (Present/Absent): ";
    cin >> status;

    ofstream file(ATTENDANCE_FILE, ios::app);
    if (!file.is_open())
    {
        cout << "Error: could not open " << ATTENDANCE_FILE << " for writing." << endl;
        return;
    }

    file << student << "|" << courseID << "|" << date << "|" << status << "\n";
    file.close();

    cout << "Attendance marked and saved to file!" << endl;
}

// Reads marks.txt for a student+course, computes grade and appends to results.txt
void Teacher::generateResult()
{
    string student;
    int courseID;
    string semester;

    cout << "Enter student username: ";
    cin >> student;
    cout << "Enter Course ID: ";
    cin >> courseID;
    cout << "Enter semester (e.g. Fall-2026): ";
    cin >> semester;

    ifstream file(MARKS_FILE);
    if (!file.is_open())
    {
        cout << "No marks file found. Upload marks first." << endl;
        return;
    }

    float marksFound = -1;
    string line;
    while (getline(file, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string stu, cidStr, marksStr;
        getline(ss, stu, '|');
        getline(ss, cidStr, '|');
        getline(ss, marksStr, '|');

        if (stu == student && atoi(cidStr.c_str()) == courseID)
        {
            marksFound = (float)atof(marksStr.c_str());
            break;
        }
    }
    file.close();

    if (marksFound < 0)
    {
        cout << "No marks on record for that student/course. Upload marks first." << endl;
        return;
    }

    Course c;
    string courseName = "Course " + to_string(courseID);
    if (Course::loadCourseByID(courseID, c)) courseName = c.getCourseName();

    if (ResultCard::generateResultForStudent(student, courseName, marksFound, semester))
        cout << "Result generated (Grade: " << ResultCard::calculateGrade(marksFound)
             << ") and saved to file!" << endl;
    else
        cout << "Failed to generate result." << endl;
}
