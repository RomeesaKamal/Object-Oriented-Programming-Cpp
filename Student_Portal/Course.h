#ifndef COURSE_H
#define COURSE_H

#include <string>
using namespace std;

class Course
{
private:
    int courseID;
    string courseName;
    int creditHours;
    string teacherUsername;

public:
    Course();
    Course(int id, string name, int credits, string teacher = "unassigned");

    int getCourseID();
    string getCourseName();
    int getCreditHours();
    string getTeacherUsername();

    void getCourseDetails();
    void updateCourse();

    // ---------- File Handling (Persistence Layer) ----------
    static const string COURSES_FILE;

    static void addCourse();
    static void viewAllCourses();
    static bool courseExists(int id);
    static bool loadCourseByID(int id, Course &outCourse);
    static bool assignTeacher(int courseID, const string &teacherUsername);
    static bool updateCourseInFile(const Course &c);
    static int nextCourseID();
};

#endif
