#ifndef TEACHER_H
#define TEACHER_H

#include "User.h"

class Teacher : public User
{
public:
    Teacher();
    Teacher(string u, string p, string n, string e, string ph);

    void createAssignment();
    void viewPendingAssignments();
    void viewUploadedAssignments();
    void updateAssignmentStatus();
    void updateSolution();
    void uploadMarks();
    void markAttendance();
    void generateResult();
};

#endif
