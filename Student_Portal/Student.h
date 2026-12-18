#ifndef STUDENT_H
#define STUDENT_H

#include "User.h"

class Student : public User
{
public:
    Student();
    Student(string u, string p, string n, string e, string ph);

    void viewCourses();
    void viewAssignments();
    void uploadAssignmentSolution();
    void viewAssignmentStatus();
    void viewMarks();
    void viewAttendance();
    void viewResults();

    // ---------- File Handling (Persistence Layer) ----------
    static const string ENROLLMENTS_FILE;
    static const string ASSIGNMENTS_FILE;
    static const string SUBMISSIONS_FILE;
    static const string MARKS_FILE;
    static const string ATTENDANCE_FILE;
};

#endif
