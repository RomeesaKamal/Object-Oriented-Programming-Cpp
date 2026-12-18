#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <ctime>
using namespace std;

// ============================================================
// Notification System
// ============================================================
// A Notification is one message for one user (student or teacher).
// We keep it as its own small class so it only knows how to store
// and print itself - nothing else.
class Notification
{
private:
    string message;
    string recipientUsername;
    string timestamp;

public:
    Notification() {}
    Notification(string msg, string recipient)
    {
        message = msg;
        recipientUsername = recipient;
        timestamp = currentTimeString();
    }

    // Turns time(0) into a readable string like "Wed Dec 02 ..."
    static string currentTimeString()
    {
        time_t now = time(0);
        string text = ctime(&now);
        if (!text.empty() && text.back() == '\n')
            text.pop_back(); // ctime() adds a trailing newline we don't want
        return text;
    }

    string getRecipientUsername()
    {
        return recipientUsername;
    }

    void display()
    {
        cout << "[" << timestamp << "] " << message << endl;
    }
};

// NotificationManager is the single place that stores every
// notification in the system and knows how to hand them back out.
// Any class that needs to "send a notification" just calls
// notify(...) on the manager instead of building its own list.
class NotificationManager
{
private:
    vector<Notification> notifications;

public:
    void notify(string message, string recipientUsername)
    {
        Notification n(message, recipientUsername);
        notifications.push_back(n);

        // Print immediately so it behaves like a pop-up alert in this
        // console version of the app.
        cout << "\n*** New Notification for " << recipientUsername << " ***" << endl;
        n.display();
        cout << "*************************************" << endl;
    }

    void showNotificationsFor(string username)
    {
        cout << "\n--- Notifications for " << username << " ---" << endl;
        bool found = false;
        for (int i = 0; i < (int)notifications.size(); i++)
        {
            if (notifications[i].getRecipientUsername() == username)
            {
                notifications[i].display();
                found = true;
            }
        }
        if (!found)
            cout << "No notifications yet." << endl;
    }
};

// Forward declaration: Teacher and Student need a pointer to
// ManagementSystem before it is fully defined later in the file.
class ManagementSystem;

class User
{
protected:
    string username;
    string password;
    string role;
    string name;

public:
    User()
    {
        username = "";
        password = "";
        role = "";
        name = "";
    }
    User(string u, string p, string r, string n)
    {
        username = u;
        password = p;
        role = r;
        name = n;
    }
    bool login(string u, string p)
    {
        return (username == u && password == p);
    }
    string getRole()
    {
        return role;
    }
    string getName()
    {
        return name;
    }
};

class Admin : public User
{
public:
    void adminDashboard()
    {
    }
    // Student Management
    void addStudent(string StudentId);
    void updateStudent(string StudentId);
    void viewStudent(string StudentId);
    void removeStudent(string StudentId);
    void searchStudent(string StudentId);

    // Teacher Management
    void addTeacher(string TeacherId);
    void updateTeacher(string TeacherId);
    void viewTeacher(string TeacherId);
    void removeTeacher(string TeacherId);
    void searchTeacher(string TeacherId);

    // Course Management
    void addCourse(int CourseId);
    void updateCourse(int CourseId);
    void removeCourse(int CourseId);
    // course assignment
    void assignTeacherToCourse(string teacherID, string courseCode);
    void enrollStudentInCourse(string registrationNo, string courseCode);
    // Result Management
    void viewStudentResult(int StudentId);
};

class Teacher : public User
{
protected:
    string employeeID;
    string designation;
    ManagementSystem *mgmtSystem; // shared link to the notification/deadline hub

public:
    Teacher()
    {
        mgmtSystem = nullptr;
    }
    Teacher(string u, string p, string r, string n) : User(u, p, r, n)
    {
        mgmtSystem = nullptr;
    }

    // Call this once after creating the Teacher so it knows which
    // ManagementSystem to send notifications through.
    void linkSystem(ManagementSystem *sys)
    {
        mgmtSystem = sys;
    }

    void teacherDashboard()
    {
    }

    // Triggers a notification to every student enrolled in courseCode.
    // Defined after ManagementSystem's full definition further down.
    void uploadAssignment(string title, string courseCode, string deadline);

    // Triggers a notification to just the one student who got the marks.
    void uploadMarks(string studentUsername, string courseCode,
                      string assessmentType, int marks);
};

class Student : public User
{
protected:
    string registrationNo;
    string department;
    int semester;
    ManagementSystem *mgmtSystem; // shared link to the notification/deadline hub

public:
    Student()
    {
        mgmtSystem = nullptr;
    }
    Student(string u, string p, string r, string n) : User(u, p, r, n)
    {
        mgmtSystem = nullptr;
    }

    void linkSystem(ManagementSystem *sys)
    {
        mgmtSystem = sys;
    }

    void studentDashboard()
    {
    }

    // Shows every notification (assignment posted, marks posted,
    // deadline alerts) addressed to this student.
    // Defined after ManagementSystem's full definition further down.
    void viewNotifications();
};

class Course
{
private:
    int courseID;
    string courseCode;
    string courseName;
    int creditHours;
    string teacherID;

public:
    Course()
    {
        courseID = 0;
        courseCode = "";
        courseName = "";
        creditHours = 0;
        teacherID = "";
    }
    Course(int id, string code, string name, int hours, string teacher)
    {
        courseID = id;
        courseCode = code;
        courseName = name;
        creditHours = hours;
        teacherID = teacher;
    }
    void setCourseID(int id)
    {
        courseID = id;
    }
    void setCourseCode(string code)
    {
        courseCode = code;
    }
    void setCourseName(string name)
    {
        courseName = name;
    }
    void setCreditHours(int hours)
    {
        creditHours = hours;
    }
    void displayCourseDetails()
    {
        cout << "Course ID: " << courseID << endl;
        cout << "Course Code: " << courseCode << endl;
        cout << "Course Name: " << courseName << endl;
        cout << "Credit Hours: " << creditHours << endl;
        cout << "Teacher ID: " << teacherID << endl;
    }
};

class Attendence
{
private:
    string registrationNo;
    string courseCode;
    int totalClasses;
    int attendedClasses;

public:
    Attendence()
    {
        registrationNo = "";
        courseCode = "";
        totalClasses = 0;
        attendedClasses = 0;
    }
    Attendence(string regNo, string code, int total, int attended)
    {
        registrationNo = regNo;
        courseCode = code;
        totalClasses = total;
        attendedClasses = attended;
    }
    // Setters
    void setRegistrationNo(string regNo);
    void setCourseCode(string code);
    void setTotalClasses(int total);
    void setAttendedClasses(int attended);
    // Getters
    string getRegistrationNo();
    string getCourseCode();
    int getTotalClasses();
    int getAttendedClasses();
    // calculation
    float calculateAttendancePercentage();
    // Display
    void displayAttendanceDetails();
};

class Assessment
{
private:
    string assessmentType;
    int totalMarks;
    int obtainedMarks;

public:
    Assessment()
    {
        assessmentType = "";
        totalMarks = 0;
        obtainedMarks = 0;
    }
    Assessment(string type, int total, int obtained)
    {
        assessmentType = type;
        totalMarks = total;
        obtainedMarks = obtained;
    }
    // Setters
    void setAssessmentType(string type);
    void setTotalMarks(int total);
    void setObtainedMarks(int obtained);
    // Getters
    string getAssessmentType();
    int getTotalMarks();
    float getObtainedMarks();
    // calculation
    float calculateMarks();
    // Display
    void displayAssessmentDetails();
};

class ResultCard
{
private:
    string registrationNo;
    string studentName;
    int semester;
    float totalMarks;
    float obtainedMarks;
    float percentage;
    float GPA;

public:
    // Constructors
    ResultCard();
    ResultCard(string regNo, string name, int sem);

    // Setters
    void setRegistrationNo(string regNo);
    void setStudentName(string name);
    void setSemester(int sem);

    // Getters
    string getRegistrationNo();
    string getStudentName();
    int getSemester();

    // Calculations
    float calculateTotalMarks();
    float calculateObtainedMarks();
    float calculatePercentage();
    float calculateGPA();

    // Display
    void displayResultCard();
};

// ============================================================
// Assignment (needed for deadline alerts)
// ============================================================
class Assignment
{
private:
    string title;
    string courseCode;
    string deadline;      // format: "YYYY-MM-DD HH:MM"
    string uploadedBy;    // teacher's username
    bool deadlineAlertSent;

public:
    Assignment() { deadlineAlertSent = false; }
    Assignment(string t, string code, string dl, string teacher)
    {
        title = t;
        courseCode = code;
        deadline = dl;
        uploadedBy = teacher;
        deadlineAlertSent = false;
    }

    string getTitle() { return title; }
    string getCourseCode() { return courseCode; }
    string getDeadline() { return deadline; }
    bool alertAlreadySent() { return deadlineAlertSent; }
    void markAlertSent() { deadlineAlertSent = true; }

    // Converts the stored "YYYY-MM-DD HH:MM" string into a time_t
    // so it can be compared against the current time.
    time_t deadlineAsTime()
    {
        tm t = {};
        sscanf(deadline.c_str(), "%d-%d-%d %d:%d",
               &t.tm_year, &t.tm_mon, &t.tm_mday, &t.tm_hour, &t.tm_min);
        t.tm_year -= 1900; // tm_year is "years since 1900"
        t.tm_mon -= 1;     // tm_mon is 0-11
        return mktime(&t);
    }
};

// ============================================================
// ManagementSystem
// ============================================================
// This is the central hub that Teacher/Student/Admin all share.
// It owns:
//   - the NotificationManager (who gets told what)
//   - the list of assignments (so we can check deadlines)
//   - which students are enrolled in which course (so an uploaded
//     assignment/marks notification reaches the right people)
class ManagementSystem
{
private:
    NotificationManager notifier;
    vector<Assignment> assignments;
    map<string, vector<string>> courseEnrollments; // courseCode -> student usernames

public:
    void enrollStudent(string courseCode, string studentUsername)
    {
        courseEnrollments[courseCode].push_back(studentUsername);
    }

    // Called by a Teacher when they upload a new assignment.
    void uploadAssignment(string teacherUsername, string title,
                           string courseCode, string deadline)
    {
        Assignment a(title, courseCode, deadline, teacherUsername);
        assignments.push_back(a);

        string msg = "New assignment \"" + title + "\" posted for " +
                     courseCode + " (due " + deadline + ").";

        for (string &studentUsername : courseEnrollments[courseCode])
            notifier.notify(msg, studentUsername);
    }

    // Called by a Teacher when they post marks for one student.
    void uploadMarks(string teacherUsername, string studentUsername,
                      string courseCode, string assessmentType, int marks)
    {
        string msg = "Your marks for " + assessmentType + " in " +
                     courseCode + " have been posted: " + to_string(marks) + ".";
        notifier.notify(msg, studentUsername);
    }

    // Call this regularly (e.g. every time a dashboard loads, or on
    // a timer/loop in a real app) to raise an alert the moment a
    // deadline has passed. Each assignment only alerts once thanks
    // to deadlineAlertSent.
    void checkDeadlines()
    {
        time_t now = time(0);
        for (Assignment &a : assignments)
        {
            if (!a.alertAlreadySent() && difftime(a.deadlineAsTime(), now) <= 0)
            {
                string msg = "ALERT: Deadline reached for assignment \"" +
                             a.getTitle() + "\" in " + a.getCourseCode() + ".";

                for (string &studentUsername : courseEnrollments[a.getCourseCode()])
                    notifier.notify(msg, studentUsername);

                a.markAlertSent();
            }
        }
    }

    void showNotificationsFor(string username)
    {
        notifier.showNotificationsFor(username);
    }
};

// ---- Teacher/Student methods that depend on the full
//      ManagementSystem definition above ----
void Teacher::uploadAssignment(string title, string courseCode, string deadline)
{
    if (mgmtSystem != nullptr)
        mgmtSystem->uploadAssignment(username, title, courseCode, deadline);
}

void Teacher::uploadMarks(string studentUsername, string courseCode,
                           string assessmentType, int marks)
{
    if (mgmtSystem != nullptr)
        mgmtSystem->uploadMarks(username, studentUsername, courseCode,
                                 assessmentType, marks);
}

void Student::viewNotifications()
{
    if (mgmtSystem != nullptr)
        mgmtSystem->showNotificationsFor(username);
}

class Portal
{
private:
    string currentUserName;
    string currentUserRole;
    bool sessionActive;

    bool authenticateUser(string inputUsername, string inputPassword)
    {
    }

public:
    Portal()
    {
        currentUserName = "";
        currentUserRole = "";
        sessionActive = false;
    }
    void loginMenu();
    void identifyUserRole();
    void displayDashboard();
    void manageSession();
    void logout();
};

int main()
{
    cout << "Welcome to the University Management System!" << endl;

    // One shared hub that every Teacher/Student links to.
    ManagementSystem system;

    Teacher drAli("t_ali", "pass123", "Teacher", "Dr. Ali");
    drAli.linkSystem(&system);

    Student romeesa("fa25bce059", "pass123", "Student", "Romeesa Kamal");
    romeesa.linkSystem(&system);

    // Enroll the student in a course so she receives that course's
    // assignment/deadline notifications.
    system.enrollStudent("CS101", "fa25bce059");

    // --- Teacher uploads an assignment: students get notified now ---
    // Use a near-past deadline here just so checkDeadlines() below has
    // something to alert on immediately for demonstration purposes.
    drAli.uploadAssignment("Assignment 1 - Loops", "CS101", "2026-01-01 23:59");

    // --- Teacher posts marks for one student: that student is notified ---
    drAli.uploadMarks("fa25bce059", "CS101", "Quiz 1", 18);

    // --- Deadline check: call this whenever you want the system to
    // look for assignments whose deadline has passed and alert students ---
    system.checkDeadlines();

    // --- Student checks their notification inbox ---
    romeesa.viewNotifications();

    return 0;
}