#include <iostream>
#include <fstream>
#include <sys/stat.h>
#include "User.h"
#include "Admin.h"
#include "Teacher.h"
#include "Student.h"
using namespace std;

// Make sure the data/ folder and empty data files exist before anything reads/writes them
void ensureDataFiles()
{
#if defined(_WIN32)
    system("if not exist data mkdir data");
#else
    mkdir("data", 0777);
#endif

    const char *files[] = {
        "data/users.txt", "data/courses.txt", "data/enrollments.txt",
        "data/assignments.txt", "data/submissions.txt", "data/marks.txt",
        "data/attendance.txt", "data/results.txt"
    };

    for (const char *f : files)
    {
        ifstream test(f);
        if (!test.good())
        {
            ofstream create(f); // creates an empty file
            create.close();
        }
        test.close();
    }

    // Seed a default admin account on very first run
    ifstream usersFile("data/users.txt");
    bool empty = usersFile.peek() == ifstream::traits_type::eof();
    usersFile.close();

    if (empty)
    {
        User defaultAdmin("admin", "admin123", "admin", "Default Admin", "admin@portal.edu", "0000000000");
        User::registerUser(defaultAdmin);
        cout << "First run detected: created default admin account." << endl;
        cout << "   Username: admin | Password: admin123\n" << endl;
    }
}

void adminMenu(Admin &admin)
{
    int choice;
    do
    {
        cout << "\n===== ADMIN DASHBOARD (" << admin.getName() << ") =====\n";
        cout << "1. Add Student Record\n";
        cout << "2. Manage Login Accounts\n";
        cout << "3. Manage Teachers & Courses\n";
        cout << "4. Enroll Student In Course\n";
        cout << "5. View My Profile\n";
        cout << "6. Update My Profile\n";
        cout << "0. Logout\n";
        cout << "Choice: ";
        cin >> choice;

        switch (choice)
        {
            case 1: admin.addStudentRecord(); break;
            case 2: admin.manageLoginAccounts(); break;
            case 3: admin.manageTeachersAndCourses(); break;
            case 4: admin.enrollStudentInCourse(); break;
            case 5: admin.openProfile(); break;
            case 6: admin.updateProfile(); break;
            case 0: cout << "Logging out...\n"; break;
            default: cout << "Invalid choice.\n";
        }
    } while (choice != 0);
}

void teacherMenu(Teacher &teacher)
{
    int choice;
    do
    {
        cout << "\n===== TEACHER DASHBOARD (" << teacher.getName() << ") =====\n";
        cout << "1. Create Assignment\n";
        cout << "2. View Pending Submissions\n";
        cout << "3. View All Submissions\n";
        cout << "4. Update Submission Status\n";
        cout << "5. Update Student Solution\n";
        cout << "6. Upload Marks\n";
        cout << "7. Mark Attendance\n";
        cout << "8. Generate Result\n";
        cout << "9. View My Profile\n";
        cout << "10. Update My Profile\n";
        cout << "0. Logout\n";
        cout << "Choice: ";
        cin >> choice;

        switch (choice)
        {
            case 1: teacher.createAssignment(); break;
            case 2: teacher.viewPendingAssignments(); break;
            case 3: teacher.viewUploadedAssignments(); break;
            case 4: teacher.updateAssignmentStatus(); break;
            case 5: teacher.updateSolution(); break;
            case 6: teacher.uploadMarks(); break;
            case 7: teacher.markAttendance(); break;
            case 8: teacher.generateResult(); break;
            case 9: teacher.openProfile(); break;
            case 10: teacher.updateProfile(); break;
            case 0: cout << "Logging out...\n"; break;
            default: cout << "Invalid choice.\n";
        }
    } while (choice != 0);
}

void studentMenu(Student &student)
{
    int choice;
    do
    {
        cout << "\n===== STUDENT DASHBOARD (" << student.getName() << ") =====\n";
        cout << "1. View Courses\n";
        cout << "2. View Assignments\n";
        cout << "3. Upload Assignment Solution\n";
        cout << "4. View Assignment Status\n";
        cout << "5. View Marks\n";
        cout << "6. View Attendance\n";
        cout << "7. View Results\n";
        cout << "8. View My Profile\n";
        cout << "9. Update My Profile\n";
        cout << "0. Logout\n";
        cout << "Choice: ";
        cin >> choice;

        switch (choice)
        {
            case 1: student.viewCourses(); break;
            case 2: student.viewAssignments(); break;
            case 3: student.uploadAssignmentSolution(); break;
            case 4: student.viewAssignmentStatus(); break;
            case 5: student.viewMarks(); break;
            case 6: student.viewAttendance(); break;
            case 7: student.viewResults(); break;
            case 8: student.openProfile(); break;
            case 9: student.updateProfile(); break;
            case 0: cout << "Logging out...\n"; break;
            default: cout << "Invalid choice.\n";
        }
    } while (choice != 0);
}

int registerMenu()
{
    string u, p, n, e, ph, role;
    cout << "\n===== CREATE A NEW ACCOUNT =====\n";
    cout << "Enter desired username: ";
    cin >> u;

    if (User::usernameExists(u))
    {
        cout << "That username is already taken.\n";
        return 1;
    }

    cout << "Enter password: ";
    cin >> p;
    cout << "Enter role (student/teacher): ";
    cin >> role;

    if (role != "student" && role != "teacher")
    {
        cout << "Invalid role. Only 'student' or 'teacher' can self-register (admin accounts are created separately).\n";
        return 1;
    }

    cout << "Enter full name: ";
    getline(cin >> ws, n);
    cout << "Enter email: ";
    getline(cin, e);
    cout << "Enter phone: ";
    getline(cin, ph);

    User newUser(u, p, role, n, e, ph);
    if (User::registerUser(newUser))
        cout << "Account created successfully! You can now log in.\n";
    else
        cout << "Something went wrong saving your account.\n";

    return 0;
}

int main()
{
    ensureDataFiles();

    cout << "=========================================\n";
    cout << "   WELCOME TO THE STUDENT PORTAL SYSTEM   \n";
    cout << "=========================================\n";

    int mainChoice;
    do
    {
        cout << "\n1. Login\n2. Register (Student/Teacher)\n0. Exit\nChoice: ";
        cin >> mainChoice;

        if (mainChoice == 1)
        {
            string username, password;
            cout << "Username: ";
            cin >> username;
            cout << "Password: ";
            cin >> password;

            User loggedInUser;
            if (!User::authenticate(username, password, loggedInUser))
            {
                cout << "Invalid username or password.\n";
                continue;
            }

            cout << "\nLogin successful! Welcome, " << loggedInUser.getName()
                 << " (" << loggedInUser.getRole() << ")\n";

            if (loggedInUser.getRole() == "admin")
            {
                Admin admin(loggedInUser.getUsername(), password, loggedInUser.getName(),
                            loggedInUser.getEmail(), loggedInUser.getPhone());
                adminMenu(admin);
            }
            else if (loggedInUser.getRole() == "teacher")
            {
                Teacher teacher(loggedInUser.getUsername(), password, loggedInUser.getName(),
                                 loggedInUser.getEmail(), loggedInUser.getPhone());
                teacherMenu(teacher);
            }
            else if (loggedInUser.getRole() == "student")
            {
                Student student(loggedInUser.getUsername(), password, loggedInUser.getName(),
                                 loggedInUser.getEmail(), loggedInUser.getPhone());
                studentMenu(student);
            }
            else
            {
                cout << "Unknown role on this account. Contact admin.\n";
            }
        }
        else if (mainChoice == 2)
        {
            registerMenu();
        }
        else if (mainChoice == 0)
        {
            cout << "Goodbye!\n";
        }
        else
        {
            cout << "Invalid choice.\n";
        }

    } while (mainChoice != 0);

    return 0;
}
