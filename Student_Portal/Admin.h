#ifndef ADMIN_H
#define ADMIN_H

#include "User.h"

class Admin : public User
{
public:
    Admin();
    Admin(string u, string p, string n, string e, string ph);

    void addStudentRecord();
    void manageLoginAccounts();
    void assignCoursesToTeacher();
    void enrollStudentInCourse();
    void manageTeachersAndCourses();
};

#endif
