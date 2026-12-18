#include "Admin.h"
#include "Course.h"
#include "User.h"
#include <iostream>
#include <fstream>
using namespace std;

static const string ENROLLMENTS_FILE = "data/enrollments.txt"; // studentUsername|courseID

Admin::Admin() : User() {}

Admin::Admin(string u, string p, string n, string e, string ph)
    : User(u, p, "admin", n, e, ph) {}

// Register a brand-new student account into data/users.txt
void Admin::addStudentRecord()
{
    string u, p, n, e, ph;

    cout << "Enter new student's username: ";
    cin >> u;

    if (User::usernameExists(u))
    {
        cout << "That username already exists. Choose another." << endl;
        return;
    }

    cout << "Enter password: ";
    cin >> p;
    cout << "Enter full name: ";
    getline(cin >> ws, n);
    cout << "Enter email: ";
    getline(cin, e);
    cout << "Enter phone: ";
    getline(cin, ph);

    User newStudent(u, p, "student", n, e, ph);

    if (User::registerUser(newStudent))
        cout << "Student record added and saved to file successfully!" << endl;
    else
        cout << "Failed to save student record." << endl;
}

// List users and let admin reset a password or view accounts by role
void Admin::manageLoginAccounts()
{
    int choice;
    cout << "\n1. View All Accounts\n2. View Students Only\n3. View Teachers Only\n4. Reset a Password\nChoice: ";
    cin >> choice;

    switch (choice)
    {
        case 1:
            User::listAllUsers();
            break;
        case 2:
            User::listAllUsers("student");
            break;
        case 3:
            User::listAllUsers("teacher");
            break;
        case 4:
        {
            string username, newPassword;
            cout << "Enter username to reset password for: ";
            cin >> username;

            if (!User::usernameExists(username))
            {
                cout << "No such user found." << endl;
                return;
            }

            cout << "Enter new password: ";
            cin >> newPassword;

            // Read the matching record so we can rebuild it with the new password
            ifstream file(User::USERS_FILE);
            User toUpdate;
            string line;
            while (file.is_open() && getline(file, line))
            {
                if (line.empty()) continue;
                size_t a = line.find('|'); string uu = line.substr(0, a);
                if (uu != username) continue;
                size_t b = line.find('|', a + 1); string pp = line.substr(a + 1, b - a - 1);
                size_t c = line.find('|', b + 1); string rr = line.substr(b + 1, c - b - 1);
                size_t d = line.find('|', c + 1); string nn = line.substr(c + 1, d - c - 1);
                size_t ee = line.find('|', d + 1); string emailv = line.substr(d + 1, ee - d - 1);
                string phonev = line.substr(ee + 1);
                toUpdate = User(uu, newPassword, rr, nn, emailv, phonev);
                break;
            }
            file.close();

            if (User::saveProfileUpdate(toUpdate))
                cout << "Password reset and saved to file!" << endl;
            else
                cout << "Failed to save new password." << endl;
            break;
        }
        default:
            cout << "Invalid choice." << endl;
    }
}

// Update the teacherUsername field for a course in data/courses.txt
void Admin::assignCoursesToTeacher()
{
    int courseID;
    string teacherUsername;

    Course::viewAllCourses();
    cout << "Enter Course ID to assign: ";
    cin >> courseID;
    cout << "Enter teacher's username: ";
    cin >> teacherUsername;

    if (!Course::courseExists(courseID))
    {
        cout << "No such course." << endl;
        return;
    }

    if (Course::assignTeacher(courseID, teacherUsername))
        cout << "Teacher assigned and saved to file successfully!" << endl;
    else
        cout << "Failed to assign teacher." << endl;
}

// Append a (student, course) pair to data/enrollments.txt
void Admin::enrollStudentInCourse()
{
    string studentUsername;
    int courseID;

    cout << "Enter student's username: ";
    cin >> studentUsername;
    cout << "Enter Course ID: ";
    cin >> courseID;

    if (!Course::courseExists(courseID))
    {
        cout << "No such course." << endl;
        return;
    }

    ofstream file(ENROLLMENTS_FILE, ios::app);
    if (!file.is_open())
    {
        cout << "Error: could not open " << ENROLLMENTS_FILE << " for writing." << endl;
        return;
    }

    file << studentUsername << "|" << courseID << "\n";
    file.close();

    cout << "Student enrolled in course and saved to file!" << endl;
}

// Submenu wrapping course creation / viewing / teacher assignment
void Admin::manageTeachersAndCourses()
{
    int choice;
    cout << "\n1. Add New Course\n2. View All Courses\n3. Assign Teacher to Course\nChoice: ";
    cin >> choice;

    switch (choice)
    {
        case 1: Course::addCourse(); break;
        case 2: Course::viewAllCourses(); break;
        case 3: assignCoursesToTeacher(); break;
        default: cout << "Invalid choice." << endl;
    }
}
