#include "ResultCard.h"
#include <iostream>
#include <fstream>
#include <sstream>
using namespace std;

// results.txt line format: resultID|studentUsername|courseName|marks|grade|semester
const string ResultCard::RESULTS_FILE = "data/results.txt";

ResultCard::ResultCard()
{
    resultID = 0;
    studentUsername = "";
    courseName = "";
    marks = 0.0f;
    grade = "";
    semester = "";
}

ResultCard::ResultCard(int id, string studentU, string course, float m, string g, string sem)
{
    resultID = id;
    studentUsername = studentU;
    courseName = course;
    marks = m;
    grade = g;
    semester = sem;
}

void ResultCard::generateResult()
{
    if (generateResultForStudent(studentUsername, courseName, marks, semester))
        cout << "Result generated and saved to file." << endl;
    else
        cout << "Failed to save result." << endl;
}

void ResultCard::viewResult()
{
    cout << "Result ID : " << resultID << endl;
    cout << "Student   : " << studentUsername << endl;
    cout << "Course    : " << courseName << endl;
    cout << "Marks     : " << marks << endl;
    cout << "Grade     : " << grade << endl;
    cout << "Semester  : " << semester << endl;
}

void ResultCard::getResultDetails()
{
    viewResult();
}

// =======================================================
//                  FILE HANDLING SECTION
// =======================================================

string ResultCard::calculateGrade(float marks)
{
    if (marks >= 85) return "A";
    if (marks >= 75) return "B";
    if (marks >= 65) return "C";
    if (marks >= 50) return "D";
    return "F";
}

int ResultCard::nextResultID()
{
    ifstream file(RESULTS_FILE);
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

// Called by Teacher::generateResult() - computes grade and appends to results.txt
bool ResultCard::generateResultForStudent(const string &studentUsername, const string &courseName,
                                           float marks, const string &semester)
{
    ofstream file(RESULTS_FILE, ios::app);
    if (!file.is_open())
    {
        cout << "Error: could not open " << RESULTS_FILE << " for writing." << endl;
        return false;
    }

    int id = nextResultID();
    string grade = calculateGrade(marks);

    file << id << "|" << studentUsername << "|" << courseName << "|"
         << marks << "|" << grade << "|" << semester << "\n";
    file.close();
    return true;
}

// Called by Student::viewResults() - reads results.txt filtered by username
void ResultCard::viewResultsForStudent(const string &studentUsername)
{
    ifstream file(RESULTS_FILE);
    if (!file.is_open())
    {
        cout << "No results found." << endl;
        return;
    }

    cout << "\n------------------------------------------------------------\n";
    cout << "Course                    Marks     Grade     Semester\n";
    cout << "------------------------------------------------------------\n";

    string line;
    bool any = false;
    while (getline(file, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string idStr, student, course, marksStr, grade, semester;
        getline(ss, idStr, '|');
        getline(ss, student, '|');
        getline(ss, course, '|');
        getline(ss, marksStr, '|');
        getline(ss, grade, '|');
        getline(ss, semester, '|');

        if (student != studentUsername) continue;

        any = true;
        cout.width(26); cout << left << course;
        cout.width(10); cout << left << marksStr;
        cout.width(10); cout << left << grade;
        cout << semester << endl;
    }
    file.close();

    if (!any) cout << "(no results available yet)" << endl;
    cout << "------------------------------------------------------------\n";
}
