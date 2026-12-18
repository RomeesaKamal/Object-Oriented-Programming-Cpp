#include "PortalData.h"
#include "User.h"
#include "Course.h"
#include "ResultCard.h"
#include "ui_mainWindow.h"
#include "ui_AdminDashboard.h"
#include "ui_TeacherDashboard.h"
#include "ui_StudentPortal.h"
#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QTableWidget>
#include <QAbstractItemView>
#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>
#include <QDateEdit>
#include <QTextEdit>
#include <QFileDialog>
#include <QFile>
#include <QDir>
#include <QDate>
#include <QDateTime>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QTableWidgetItem>
#include <QStandardItemModel>
#include <QStandardItem>
#include <QStatusBar>
#include <QMenuBar>
#include <QToolButton>
#include <QCheckBox>
#include <QFileInfo>
#include <QDesktopServices>
#include <QUrl>
#include <QSet>
#include <QMap>
#include <QTextStream>
#include <algorithm>

namespace Data
{
    static const QString USERS = "data/users.txt";
    static const QString COURSES = "data/courses.txt";
    static const QString ENROLLMENTS = "data/enrollments.txt";
    static const QString ASSIGNMENTS = "data/assignments.txt";
    static const QString SUBMISSIONS = "data/submissions.txt";
    static const QString MARKS = "data/marks.txt";
    static const QString ATTENDANCE = "data/attendance.txt";
    static const QString RESULTS = "data/results.txt";
    static const QString NOTIFICATIONS = "data/notifications.txt";

    QStringList read(const QString &path)
    {
        QStringList lines;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
            return lines;
        QTextStream in(&file);
        while (!in.atEnd())
        {
            QString line = in.readLine().trimmed();
            if (!line.isEmpty())
                lines << line;
        }
        return lines;
    }
    bool write(const QString &path, const QStringList &lines, bool append = false)
    {
        QDir().mkpath("data");
        QFile file(path);
        QIODevice::OpenMode mode = QIODevice::WriteOnly | QIODevice::Text | (append ? QIODevice::Append : QIODevice::Truncate);
        if (!file.open(mode))
            return false;
        QTextStream out(&file);
        for (const QString &line : lines)
            out << line << '\n';
        return true;
    }
    QStringList fields(const QString &line) { return line.split('|'); }
    QString safe(QString value) { return value.trimmed().replace('|', '/').replace('\n', ' '); }
    int nextId(const QString &path, int minimum = 100)
    {
        int maxId = minimum;
        for (const QString &line : read(path))
            maxId = qMax(maxId, fields(line).value(0).toInt());
        return maxId + 1;
    }
    QList<QStringList> records(const QString &path, const QString &filterField = QString(), const QString &filterValue = QString())
    {
        QList<QStringList> out;
        for (const QString &line : read(path))
        {
            QStringList f = fields(line);
            if (!filterField.isNull())
            {
                int index = filterField.toInt();
                if (f.value(index) != filterValue)
                    continue;
            }
            out << f;
        }
        return out;
    }
    QStringList users(const QString &role = QString())
    {
        QStringList out;
        for (const QString &line : read(USERS))
        {
            QStringList f = fields(line);
            if (f.size() >= 6 && (role.isEmpty() || f[2].compare(role, Qt::CaseInsensitive) == 0))
                out << line;
        }
        return out;
    }
    QStringList coursesForTeacher(const QString &username)
    {
        QStringList out;
        for (const QString &line : read(COURSES))
            if (fields(line).value(3) == username)
                out << line;
        return out;
    }
    QSet<int> enrolledCourseIds(const QString &student)
    {
        QSet<int> ids;
        for (const QString &line : read(ENROLLMENTS))
        {
            QStringList f = fields(line);
            if (f.value(0) == student)
                ids.insert(f.value(1).toInt());
        }
        return ids;
    }
    QString courseName(int id)
    {
        for (const QString &line : read(COURSES))
        {
            QStringList f = fields(line);
            if (f.value(0).toInt() == id)
                return f.value(1);
        }
        return QString("Course %1").arg(id);
    }
    QString grade(double marks)
    {
        if (marks >= 90)
            return "A+";
        if (marks >= 85)
            return "A";
        if (marks >= 80)
            return "A-";
        if (marks >= 75)
            return "B+";
        if (marks >= 70)
            return "B";
        if (marks >= 65)
            return "B-";
        if (marks >= 60)
            return "C";
        if (marks >= 50)
            return "D";
        return "F";
    }
    // New assessment records use: student|courseId|type|number|obtained|max|teacher|timestamp
    // Legacy semester-summary records (9 fields) remain supported below.
    double calculateCourseTotal(const QString &student, const QString &courseId, bool *found = nullptr)
    {
        double quizPercentSum = 0;
        int quizCount = 0;
        double assignmentPercentSum = 0;
        int assignmentCount = 0;
        double midObtained = 0, midMaximum = 0, finalObtained = 0, finalMaximum = 0;
        double practicalObtained = 0, practicalMaximum = 0;
        double vivaObtained = 0, vivaMaximum = 0;
        double reportObtained = 0, reportMaximum = 0;
        double legacyTotal = -1;
        bool hasNewAssessments = false;
        bool hasLab = false;
        for (const QString &c : read(COURSES)) {
            QStringList cf = fields(c);
            if (cf.value(0) == courseId) hasLab = (cf.value(4) == "1");
        }

        for (const QString &line : read(MARKS))
        {
            QStringList f = fields(line);
            if (f.value(0) != student || f.value(1) != courseId) continue;

            // Older project versions stored one total as student|courseId|marks.
            if (f.size() == 3) {
                bool ok = false;
                double value = f.value(2).toDouble(&ok);
                if (ok) legacyTotal = value;
                continue;
            }

            // Older assessment-summary format: student|courseId|quiz|assignment|mid|final|practical|viva|reports.
            if (f.size() >= 9) {
                double theory = f.value(2).toDouble() / 15.0 * (hasLab ? 11.25 : 15.0)
                              + f.value(3).toDouble() / 10.0 * (hasLab ? 7.5 : 10.0)
                              + f.value(4).toDouble() / 25.0 * (hasLab ? 18.75 : 25.0)
                              + f.value(5).toDouble() / 50.0 * (hasLab ? 37.5 : 50.0);
                double oldTotal = hasLab ? theory + f.value(6).toDouble() + f.value(7).toDouble() + f.value(8).toDouble()
                                         : theory;
                if (!hasNewAssessments) legacyTotal = oldTotal;
                continue;
            }

            // Current format: student|courseId|type|number|obtained|max|teacher|timestamp.
            if (f.size() != 8) continue;
            QString type = f.value(2).toLower();
            bool obtainedOk = false, maximumOk = false;
            double obtained = f.value(4).toDouble(&obtainedOk);
            double maximum = f.value(5).toDouble(&maximumOk);
            if (!obtainedOk || !maximumOk || maximum <= 0 || obtained < 0 || obtained > maximum) continue;
            if (type == "quiz") { quizPercentSum += obtained / maximum; ++quizCount; }
            else if (type == "assignment") { assignmentPercentSum += obtained / maximum; ++assignmentCount; }
            else if (type == "midterm") { midObtained += obtained; midMaximum += maximum; }
            else if (type == "final") { finalObtained += obtained; finalMaximum += maximum; }
            else if (type == "practical") { practicalObtained += obtained; practicalMaximum += maximum; }
            else if (type == "viva") { vivaObtained += obtained; vivaMaximum += maximum; }
            else if (type == "lab report") { reportObtained += obtained; reportMaximum += maximum; }
            else continue;
            hasNewAssessments = true;
        }

        if (!hasNewAssessments) {
            if (found) *found = (legacyTotal >= 0);
            return legacyTotal;
        }
        if (found) *found = true;

        // Each numbered quiz/assignment is normalized by its own maximum (e.g. /5 or /10).
        // Four equally weighted assessments make up each fixed semester category weight;
        // a not-yet-entered assessment contributes zero until the teacher uploads it.
        double theoryScale = hasLab ? 0.75 : 1.0;
        double total = (quizCount > 0 ? quizPercentSum / 4.0 * 15.0 : 0)
                     + (assignmentCount > 0 ? assignmentPercentSum / 4.0 * 10.0 : 0)
                     + (midMaximum > 0 ? midObtained / midMaximum * 25.0 : 0)
                     + (finalMaximum > 0 ? finalObtained / finalMaximum * 50.0 : 0);
        total *= theoryScale;
        if (hasLab)
            total += (practicalMaximum > 0 ? practicalObtained / practicalMaximum * 10.0 : 0)
                   + (vivaMaximum > 0 ? vivaObtained / vivaMaximum * 5.0 : 0)
                   + (reportMaximum > 0 ? reportObtained / reportMaximum * 10.0 : 0);
        return total;
    }
    QStringList courseLinesForStudent(const QString &username)
    {
        QStringList out;
        QSet<int> ids = enrolledCourseIds(username);
        for (const QString &line : read(COURSES))
            if (ids.contains(fields(line).value(0).toInt()))
                out << line;
        return out;
    }
    QStringList courseLinesForTeacher(const QString &username) { return coursesForTeacher(username); }
    QStringList assignmentsForCourses(const QSet<int> &ids)
    {
        QStringList out;
        for (const QString &line : read(ASSIGNMENTS))
            if (ids.contains(fields(line).value(1).toInt()))
                out << line;
        return out;
    }
    void notify(const QString &recipient, const QString &role, const QString &message, const QString &key)
    {
        for (const QString &line : read(NOTIFICATIONS))
            if (fields(line).value(0) == recipient && fields(line).value(5) == key)
                return;
        QString record = QString("%1|%2|%3|%4|0|%5")
            .arg(safe(recipient)).arg(safe(role)).arg(QDateTime::currentDateTime().toString(Qt::ISODate)).arg(safe(message)).arg(safe(key));
        write(NOTIFICATIONS, {record}, true);
    }
    void notifyCourseStudents(int courseId, const QString &message, const QString &key)
    {
        for (const QString &line : read(ENROLLMENTS))
        {
            QStringList f = fields(line);
            if (f.value(1).toInt() == courseId)
                notify(f.value(0), "student", message, key + "|" + f.value(0));
        }
    }
    void checkDeadlineReminders(const QString &username, const QString &role)
    {
        QSet<int> courseIds;
        if (role == "teacher")
            for (const QString &line : coursesForTeacher(username)) courseIds.insert(fields(line).value(0).toInt());
        else if (role == "student")
            courseIds = enrolledCourseIds(username);
        QDate tomorrow = QDate::currentDate().addDays(1);
        for (const QString &line : read(ASSIGNMENTS))
        {
            QStringList f = fields(line);
            int cid = f.value(1).toInt();
            if (!courseIds.contains(cid) || QDate::fromString(f.value(4), "yyyy-MM-dd") != tomorrow) continue;
            QString message = QString("Deadline tomorrow: %1 — %2 (Course: %3, due %4).")
                .arg(f.value(2)).arg(f.value(0)).arg(courseName(cid)).arg(f.value(4));
            if (role == "teacher") notify(username, role, message, "deadline|" + f.value(0) + "|" + username);
            else notify(username, role, message, "deadline|" + f.value(0) + "|" + username);
        }
    }

}

class PortalWindow : public QMainWindow
{
public:
    PortalWindow() : loginUi(new Ui::LoginWindow), adminUi(0), teacherUi(0), studentUi(0), dashboard(0)
    {
        loginUi->setupUi(this);
        setWindowTitle("COMSATS | Student Portal Management System");
        connect(loginUi->btnLogin, &QPushButton::clicked, this, [this]()
                { login(); });
        connect(loginUi->txtPassword, &QLineEdit::returnPressed, this, [this]()
                { login(); });
        connect(loginUi->btnTogglePassword, &QPushButton::clicked, this, [this]()
                {
            bool show = loginUi->txtPassword->echoMode() == QLineEdit::Password;
            loginUi->txtPassword->setEchoMode(show ? QLineEdit::Normal : QLineEdit::Password);
            loginUi->btnTogglePassword->setText(show ? "Hide" : "Show"); });
        statusBar()->showMessage("Student Portal Management System");
    }
    ~PortalWindow()
    {
        if (dashboard)
            delete dashboard;
        delete loginUi;
        delete adminUi;
        delete teacherUi;
        delete studentUi;
    }

private:
    Ui::LoginWindow *loginUi;
    Ui::AdminDashboard *adminUi;
    Ui::TeacherDashboard *teacherUi;
    Ui::StudentDashboard *studentUi;
    User current;
    QMainWindow *dashboard;
    QLabel *notificationBadge = nullptr;

    void refreshNotificationBadge()
    {
        if (!notificationBadge) return;
        const QString username = q(current.getUsername());
        int unread = 0;
        for (const QString &line : Data::read(Data::NOTIFICATIONS))
        {
            const QStringList f = Data::fields(line);
            if (f.value(0) == username && f.value(4) != "1") ++unread;
        }
        notificationBadge->setText(unread > 99 ? "99+" : QString::number(unread));
        notificationBadge->setVisible(unread > 0);
    }

    void setupNotificationIndicator()
    {
        QWidget *corner = new QWidget(dashboard);
        QHBoxLayout *layout = new QHBoxLayout(corner);
        layout->setContentsMargins(4, 0, 8, 0);
        layout->setSpacing(3);
        QToolButton *button = new QToolButton(corner);
        button->setText("Notifications");
        button->setToolButtonStyle(Qt::ToolButtonTextOnly);
        button->setCursor(Qt::PointingHandCursor);
        notificationBadge = new QLabel(corner);
        notificationBadge->setAlignment(Qt::AlignCenter);
        notificationBadge->setFixedSize(18, 18);
        notificationBadge->setStyleSheet("QLabel { background-color: #e53935; color: white; border-radius: 9px; font-weight: bold; font-size: 10px; padding: 0px; }");
        layout->addWidget(button);
        layout->addWidget(notificationBadge);
        dashboard->menuBar()->setCornerWidget(corner, Qt::TopRightCorner);
        connect(button, &QToolButton::clicked, dashboard, [this]() { showNotifications(); });
        refreshNotificationBadge();
    }

    QString q(const std::string &s) const { return QString::fromStdString(s); }
    void login()
    {
        QString username = loginUi->txtUsername->text().trimmed();
        QString password = loginUi->txtPassword->text();
        if (username.isEmpty() || password.isEmpty())
        {
            QMessageBox::warning(this, "Login", "Enter username and password.");
            return;
        }
        User found;
        if (!PortalData::authenticate(username.toStdString(), password.toStdString(), found))
        {
            QMessageBox::warning(this, "Login failed", "Incorrect username or password.");
            return;
        }
        current = found;
        if (current.getRole() == "admin")
            openAdmin();
        else if (current.getRole() == "teacher")
            openTeacher();
        else if (current.getRole() == "student")
            openStudent();
        else
            QMessageBox::warning(this, "Login", "Unsupported account role.");
    }
    void logout()
    {
        if (dashboard)
        {
            dashboard->deleteLater();
            dashboard = 0;
        }
        delete adminUi;
        adminUi = 0;
        delete teacherUi;
        teacherUi = 0;
        delete studentUi;
        studentUi = 0;
        current = User();
        loginUi->txtPassword->clear();
        loginUi->txtUsername->clear();
        show();
        raise();
        activateWindow();
    }
    void openAdmin()
    {
        if (!adminUi)
            adminUi = new Ui::AdminDashboard;
        dashboard = new QMainWindow;
        adminUi->setupUi(dashboard);
        dashboard->menuBar()->addAction("My Profile", [this]() { showProfile(); });
        setupNotificationIndicator();
        adminUi->lblWelcome->setText("Welcome back, " + q(current.getName()));
        refreshAdminStats();
        connect(adminUi->btnLogout, &QPushButton::clicked, dashboard, [this]()
                { logout(); });
        connect(adminUi->btnDashboard, &QPushButton::clicked, dashboard, [this]()
                { refreshAdminStats(); });
        connect(adminUi->btnStudents, &QPushButton::clicked, dashboard, [this]()
                { manageUsers("student"); });
        connect(adminUi->btnTeachers, &QPushButton::clicked, dashboard, [this]()
                { manageUsers("teacher"); });
        connect(adminUi->btnManageTeacher, &QPushButton::clicked, dashboard, [this]()
                { manageUsers("teacher"); });
        connect(adminUi->btnAddStudent, &QPushButton::clicked, dashboard, [this]()
                { addUser("student"); });
        connect(adminUi->btnCourses, &QPushButton::clicked, dashboard, [this]()
                { manageCourses(); });
        connect(adminUi->btnManageCourse, &QPushButton::clicked, dashboard, [this]()
                { manageCourses(); });
        connect(adminUi->btnAssignCourses, &QPushButton::clicked, dashboard, [this]()
                { assignCourse(); });
        connect(adminUi->btnAccounts, &QPushButton::clicked, dashboard, [this]()
                { manageUsers(QString()); });
        dashboard->show();
        hide();
    }
    void openTeacher()
    {
        if (!teacherUi)
            teacherUi = new Ui::TeacherDashboard;
        dashboard = new QMainWindow;
        teacherUi->setupUi(dashboard);
        teacherUi->lblWelcome->setText("Welcome, " + q(current.getName()));
        teacherUi->lblUserBadge->setText("TEACHER");
        refreshTeacherStats();
        dashboard->menuBar()->addAction("My Profile", [this]() { showProfile(); });
        Data::checkDeadlineReminders(q(current.getUsername()), "teacher");
        setupNotificationIndicator();
        connect(teacherUi->btnLogout, &QPushButton::clicked, dashboard, [this]()
                { logout(); });
        connect(teacherUi->btnDashboard, &QPushButton::clicked, dashboard, [this]()
                { refreshTeacherStats(); });
        connect(teacherUi->btnCourses, &QPushButton::clicked, dashboard, [this]()
                { showCoursesForTeacher(); });
        connect(teacherUi->btnCreateAssignment, &QPushButton::clicked, dashboard, [this]()
                { createAssignment(); });
        connect(teacherUi->btnNewAssignment, &QPushButton::clicked, dashboard, [this]()
                { createAssignment(); });
        connect(teacherUi->btnPendingAssignments, &QPushButton::clicked, dashboard, [this]()
                { showSubmissions(false); });
        connect(teacherUi->btnReviewPending, &QPushButton::clicked, dashboard, [this]()
                { showSubmissions(false); });
        connect(teacherUi->btnUploadedAssignments, &QPushButton::clicked, dashboard, [this]()
                { showSubmissions(true); });
        connect(teacherUi->btnViewUploads, &QPushButton::clicked, dashboard, [this]()
                { showSubmissions(true); });
        connect(teacherUi->btnUpdateStatus, &QPushButton::clicked, dashboard, [this]()
                { updateSubmissionStatus(); });
        connect(teacherUi->btnUploadMarks, &QPushButton::clicked, dashboard, [this]()
                { enterMarks(); });
        connect(teacherUi->btnEnterMarks, &QPushButton::clicked, dashboard, [this]()
                { enterMarks(); });
        connect(teacherUi->btnAttendance, &QPushButton::clicked, dashboard, [this]()
                { markAttendance(); });
        connect(teacherUi->btnMarkAttendance, &QPushButton::clicked, dashboard, [this]()
                { markAttendance(); });
        connect(teacherUi->btnGenerateResult, &QPushButton::clicked, dashboard, [this]()
                { generateResult(); });
        connect(teacherUi->btnResults, &QPushButton::clicked, dashboard, [this]()
                { showResultsForTeacher(); });
        connect(teacherUi->btnProfile, &QPushButton::clicked, dashboard, [this]()
                { showProfile(); });
        dashboard->show();
        hide();
    }
    void openStudent()
    {
        if (!studentUi)
            studentUi = new Ui::StudentDashboard;
        dashboard = new QMainWindow;
        studentUi->setupUi(dashboard);
        studentUi->lblWelcome->setText("Welcome, " + q(current.getName()));
        studentUi->lblUserBadge->setText("STUDENT");
        refreshStudentStats();
        dashboard->menuBar()->addAction("My Profile", [this]() { showProfile(); });
        Data::checkDeadlineReminders(q(current.getUsername()), "student");
        setupNotificationIndicator();
        connect(studentUi->btnLogout, &QPushButton::clicked, dashboard, [this]()
                { logout(); });
        connect(studentUi->btnDashboard, &QPushButton::clicked, dashboard, [this]()
                { refreshStudentStats(); });
        connect(studentUi->btnCourses, &QPushButton::clicked, dashboard, [this]()
                { showCoursesForStudent(); });
        connect(studentUi->btnViewCourses, &QPushButton::clicked, dashboard, [this]()
                { showCoursesForStudent(); });
        connect(studentUi->btnAssignments, &QPushButton::clicked, dashboard, [this]()
                { showStudentAssignments(); });
        connect(studentUi->btnViewAssignments, &QPushButton::clicked, dashboard, [this]()
                { showStudentAssignments(); });
        connect(studentUi->btnUploadSolution, &QPushButton::clicked, dashboard, [this]()
                { uploadSolution(); });
        connect(studentUi->btnUploadAssignment, &QPushButton::clicked, dashboard, [this]()
                { uploadSolution(); });
        connect(studentUi->btnAssignmentStatus, &QPushButton::clicked, dashboard, [this]()
                { showStudentSubmissions(); });
        connect(studentUi->btnMarks, &QPushButton::clicked, dashboard, [this]()
                { showStudentMarks(); });
        connect(studentUi->btnCheckMarks, &QPushButton::clicked, dashboard, [this]()
                { showStudentMarks(); });
        connect(studentUi->btnAttendance, &QPushButton::clicked, dashboard, [this]()
                { showStudentAttendance(); });
        connect(studentUi->btnCheckAttendance, &QPushButton::clicked, dashboard, [this]()
                { showStudentAttendance(); });
        connect(studentUi->btnResults, &QPushButton::clicked, dashboard, [this]()
                { showStudentResults(); });
        connect(studentUi->btnViewResults, &QPushButton::clicked, dashboard, [this]()
                { showStudentResults(); });
        connect(studentUi->btnProfile, &QPushButton::clicked, dashboard, [this]()
                { showProfile(); });
        dashboard->show();
        hide();
    }
    void refreshAdminStats()
    {
        adminUi->lblStudentsCount->setText(QString::number(PortalData::countByRole("student")));
        adminUi->lblTeachersCount->setText(QString::number(PortalData::countByRole("teacher")));
        adminUi->lblCoursesCount->setText(QString::number(Data::read(Data::COURSES).size()));
    }
    void refreshTeacherStats()
    {
        QString user = q(current.getUsername());
        int courseCount = Data::coursesForTeacher(user).size();
        QSet<int> ids;
        for (const QString &c : Data::coursesForTeacher(user))
            ids.insert(Data::fields(c).value(0).toInt());
        int assignmentCount = Data::assignmentsForCourses(ids).size(), submissionCount = 0;
        for (const QString &s : Data::read(Data::SUBMISSIONS))
        {
            int aid = Data::fields(s).value(0).toInt();
            for (const QString &a : Data::assignmentsForCourses(ids))
                if (Data::fields(a).value(0).toInt() == aid)
                    ++submissionCount;
        }
        teacherUi->lblCard1Value->setText(QString::number(courseCount));
        teacherUi->lblCard2Value->setText(QString::number(assignmentCount));
        teacherUi->lblCard3Value->setText(QString::number(submissionCount));
        teacherUi->lblCard1Title->setText("My Courses");
        teacherUi->lblCard2Title->setText("Assignments");
        teacherUi->lblCard3Title->setText("Submissions");
    }
    void refreshStudentStats()
    {
        QSet<int> ids = Data::enrolledCourseIds(q(current.getUsername()));
        int assignmentCount = Data::assignmentsForCourses(ids).size(), submissionCount = 0;
        for (const QString &s : Data::read(Data::SUBMISSIONS))
            if (Data::fields(s).value(1) == q(current.getUsername()))
                ++submissionCount;
        studentUi->lblCard1Title->setText("Enrolled Courses");
        studentUi->lblCard1Value->setText(QString::number(ids.size()));
        studentUi->lblCard2Title->setText("Assignments");
        studentUi->lblCard2Value->setText(QString::number(assignmentCount));
        studentUi->lblCard3Title->setText("My Submissions");
        studentUi->lblCard3Value->setText(QString::number(submissionCount));
    }

    void tableDialog(const QString &title, const QStringList &headers, const QList<QStringList> &rows)
    {
        QDialog dlg(dashboard);
        dlg.setWindowTitle(title);
        dlg.resize(900, 520);
        QVBoxLayout *layout = new QVBoxLayout(&dlg);
        QTableWidget *table = new QTableWidget(rows.size(), headers.size(), &dlg);
        table->setHorizontalHeaderLabels(headers);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        for (int r = 0; r < rows.size(); ++r)
            for (int c = 0; c < headers.size(); ++c)
                table->setItem(r, c, new QTableWidgetItem(rows[r].value(c)));
        layout->addWidget(table);
        QPushButton *close = new QPushButton("Close");
        layout->addWidget(close);
        connect(close, &QPushButton::clicked, &dlg, &QDialog::accept);
        dlg.exec();
    }
    void manageUsers(const QString &role)
    {
        QDialog dlg(dashboard);
        dlg.setWindowTitle(role == "teacher" ? "Manage Teachers" : role == "student" ? "Manage Students"
                                                                                     : "Login Accounts");
        dlg.resize(850, 500);
        QVBoxLayout *root = new QVBoxLayout(&dlg);
        QTableWidget *t = new QTableWidget(0, 5);
        t->setHorizontalHeaderLabels({"Username", "Role", "Name", "Email", "Phone"});
        t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        t->setSelectionBehavior(QAbstractItemView::SelectRows);
        t->setSelectionMode(QAbstractItemView::SingleSelection);
        t->setEditTriggers(QAbstractItemView::NoEditTriggers);
        auto refresh = [&, role]()
        { t->setRowCount(0); for (const QString &line : Data::users(role)) { QStringList f=Data::fields(line); int r=t->rowCount(); t->insertRow(r); QStringList show={f.value(0),f.value(2),f.value(3),f.value(4),f.value(5)}; for(int c=0;c<show.size();++c)t->setItem(r,c,new QTableWidgetItem(show[c])); } };
        refresh();
        root->addWidget(t);
        QHBoxLayout *buttons = new QHBoxLayout;
        QPushButton *add = new QPushButton("Add"), *edit = new QPushButton("Edit"), *del = new QPushButton("Delete"), *close = new QPushButton("Close");
        buttons->addWidget(add);
        buttons->addWidget(edit);
        buttons->addWidget(del);
        buttons->addStretch();
        buttons->addWidget(close);
        root->addLayout(buttons);
        connect(add, &QPushButton::clicked, &dlg, [&, role]()
                { addUser(role.isEmpty()?"student":role); refresh(); });
        connect(edit, &QPushButton::clicked, &dlg, [&, role]()
                { int r=t->currentRow(); if(r<0)return; QString username=t->item(r,0)->text(); editUser(username); refresh(); });
        connect(del, &QPushButton::clicked, &dlg, [&, role]()
                { int r=t->currentRow(); if(r<0)return; QString username=t->item(r,0)->text(); if(QMessageBox::question(&dlg,"Delete account","Delete account '"+username+"'? This cannot be undone.")!=QMessageBox::Yes)return; QStringList lines; for(const QString &line:Data::read(Data::USERS)) if(Data::fields(line).value(0)!=username) lines<<line; if(Data::write(Data::USERS,lines)) { QMessageBox::information(&dlg,"Accounts","Account deleted."); refresh(); } });
        connect(close, &QPushButton::clicked, &dlg, &QDialog::accept);
        dlg.exec();
    }
    void addUser(const QString &forcedRole)
    {
        QDialog dlg(dashboard);
        dlg.setWindowTitle(forcedRole == "teacher" ? "Add Teacher" : "Add Student");
        QFormLayout form(&dlg);
        QLineEdit name, username, password, email, phone;
        password.setEchoMode(QLineEdit::Password);
        form.addRow("Full name", &name);
        form.addRow("Username", &username);
        form.addRow("Password", &password);
        form.addRow("Email", &email);
        form.addRow("Phone", &phone);
        QHBoxLayout *buttons = new QHBoxLayout;
        QPushButton *save = new QPushButton("Save Record"), *cancel = new QPushButton("Cancel");
        buttons->addWidget(save);
        buttons->addWidget(cancel);
        form.addRow(buttons);
        connect(cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
        connect(save, &QPushButton::clicked, &dlg, &QDialog::accept);
        if (dlg.exec() != QDialog::Accepted)
            return;
        QString n = Data::safe(name.text()), u = Data::safe(username.text()), p = Data::safe(password.text());
        if (n.isEmpty() || u.isEmpty() || p.isEmpty())
        {
            QMessageBox::warning(dashboard, "Validation", "Name, username and password are required.");
            return;
        }
        User user(u.toStdString(), p.toStdString(), forcedRole.toStdString(), n.toStdString(), Data::safe(email.text()).toStdString(), Data::safe(phone.text()).toStdString());
        std::string error;
        if (!PortalData::registerAccount(user, &error))
            QMessageBox::warning(dashboard, "Save failed", QString::fromStdString(error));
        else
        {
            QMessageBox::information(dashboard, "Saved", forcedRole == "teacher" ? "Teacher record created successfully." : "Student record created successfully.");
            if (adminUi)
                refreshAdminStats();
        }
    }
    void editUser(const QString &username)
    {
        QStringList old;
        for (const QString &line : Data::read(Data::USERS))
        {
            QStringList fields = Data::fields(line);
            if (fields.value(0) == username)
            {
                old = fields;
                break;
            }
        }

        if (old.size() < 6)
            return;

        QDialog dlg(dashboard);
        dlg.setWindowTitle("Edit Account");
        dlg.resize(420, 300);

        QFormLayout form(&dlg);
        QLineEdit usernameEdit(old[0]);
        QLineEdit name(old[3]);
        QLineEdit email(old[4]);
        QLineEdit phone(old[5]);
        QLineEdit password;

        usernameEdit.setPlaceholderText("Enter a unique username");
        password.setPlaceholderText("Leave blank to keep current password");
        password.setEchoMode(QLineEdit::Password);

        form.addRow("Username", &usernameEdit);
        form.addRow("Full name", &name);
        form.addRow("Email", &email);
        form.addRow("Phone", &phone);
        form.addRow("New password", &password);

        QHBoxLayout *buttons = new QHBoxLayout;
        QPushButton *save = new QPushButton("Save Changes");
        QPushButton *cancel = new QPushButton("Cancel");
        buttons->addWidget(save);
        buttons->addWidget(cancel);
        form.addRow(buttons);

        connect(cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
        connect(save, &QPushButton::clicked, &dlg, &QDialog::accept);

        if (dlg.exec() != QDialog::Accepted)
            return;

        const QString newUsername = Data::safe(usernameEdit.text());
        if (newUsername.isEmpty())
        {
            QMessageBox::warning(dashboard, "Invalid username", "Username cannot be empty.");
            return;
        }

        // A username must be unique across all account types.
        for (const QString &line : Data::read(Data::USERS))
        {
            const QStringList fields = Data::fields(line);
            if (fields.value(0).compare(newUsername, Qt::CaseInsensitive) == 0 &&
                fields.value(0) != username)
            {
                QMessageBox::warning(dashboard, "Username already exists",
                                     "Another account is already using this username. Please choose a different one.");
                return;
            }
        }

        // Update the account record.
        QStringList userLines;
        for (const QString &line : Data::read(Data::USERS))
        {
            QStringList fields = Data::fields(line);
            if (fields.value(0) == username)
            {
                fields[0] = newUsername;
                fields[3] = Data::safe(name.text());
                fields[4] = Data::safe(email.text());
                fields[5] = Data::safe(phone.text());
                if (!password.text().isEmpty())
                    fields[1] = Data::safe(password.text());
                userLines << fields.join('|');
            }
            else
                userLines << line;
        }

        if (!Data::write(Data::USERS, userLines))
        {
            QMessageBox::warning(dashboard, "Save failed", "Could not update the account.");
            return;
        }

        // Keep records linked to this account connected after a username change.
        auto updateUsernameColumn = [&](const QString &path, int column) -> bool
        {
            QStringList updatedLines;
            for (const QString &line : Data::read(path))
            {
                QStringList fields = Data::fields(line);
                if (fields.size() > column && fields[column] == username)
                    fields[column] = newUsername;
                updatedLines << fields.join('|');
            }
            return Data::write(path, updatedLines);
        };

        bool linkedRecordsUpdated = true;
        if (newUsername != username)
        {
            const QString role = old.value(2).toLower();

            if (role == "student")
            {
                linkedRecordsUpdated = updateUsernameColumn(Data::ENROLLMENTS, 0) && linkedRecordsUpdated;
                linkedRecordsUpdated = updateUsernameColumn(Data::SUBMISSIONS, 1) && linkedRecordsUpdated;
                linkedRecordsUpdated = updateUsernameColumn(Data::MARKS, 0) && linkedRecordsUpdated;
                linkedRecordsUpdated = updateUsernameColumn(Data::ATTENDANCE, 0) && linkedRecordsUpdated;
                linkedRecordsUpdated = updateUsernameColumn(Data::RESULTS, 1) && linkedRecordsUpdated;
            }
            else if (role == "teacher")
            {
                linkedRecordsUpdated = updateUsernameColumn(Data::COURSES, 3);
            }
        }

        if (!linkedRecordsUpdated)
        {
            QMessageBox::warning(
                dashboard, "Partially saved",
                "The account username was changed, but one or more linked records could not be updated. "
                "Please check the data files before continuing.");
            return;
        }

        QMessageBox::information(dashboard, "Account updated",
                                 newUsername == username
                                     ? "Account details updated successfully."
                                     : "Account details and linked records updated successfully.");
    }

    void manageCourses()
    {
        QDialog dlg(dashboard);
        dlg.setWindowTitle("Manage Courses");
        dlg.resize(850, 500);
        QVBoxLayout *root = new QVBoxLayout(&dlg);
        QTableWidget *t = new QTableWidget(0, 4);
        t->setHorizontalHeaderLabels({"Course ID", "Course Name", "Credit Hours", "Assigned Teacher"});
        t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        t->setSelectionBehavior(QAbstractItemView::SelectRows);
        t->setSelectionMode(QAbstractItemView::SingleSelection);
        t->setEditTriggers(QAbstractItemView::NoEditTriggers);
        auto refresh = [&]()
        {t->setRowCount(0);for(const QString &line:Data::read(Data::COURSES)){QStringList f=Data::fields(line);int r=t->rowCount();t->insertRow(r);for(int c=0;c<4;++c)t->setItem(r,c,new QTableWidgetItem(f.value(c)));} };
        refresh();
        root->addWidget(t);
        QHBoxLayout *b = new QHBoxLayout;
        QPushButton *add = new QPushButton("Add Course"), *edit = new QPushButton("Edit"), *del = new QPushButton("Delete"), *assign = new QPushButton("Assign Teacher"), *close = new QPushButton("Close");
        b->addWidget(add);
        b->addWidget(edit);
        b->addWidget(del);
        b->addWidget(assign);
        b->addStretch();
        b->addWidget(close);
        root->addLayout(b);
        connect(add, &QPushButton::clicked, &dlg, [&]()
                {QDialog f(&dlg);f.setWindowTitle("Add Course");QFormLayout form(&f);QLineEdit name;QSpinBox credits;QCheckBox hasLab("This course includes a lab");credits.setRange(1,6);credits.setValue(3);form.addRow("Course name",&name);form.addRow("Credit hours",&credits);form.addRow("Lab component",&hasLab);QPushButton save("Save"),cancel("Cancel");QHBoxLayout row;row.addWidget(&save);row.addWidget(&cancel);form.addRow(&row);connect(&save,&QPushButton::clicked,&f,&QDialog::accept);connect(&cancel,&QPushButton::clicked,&f,&QDialog::reject);if(f.exec()!=QDialog::Accepted)return;if(Data::safe(name.text()).isEmpty()){QMessageBox::warning(&dlg,"Course","Enter a course name.");return;}int id=Data::nextId(Data::COURSES,100);if(Data::write(Data::COURSES,{QString("%1|%2|%3|unassigned|%4").arg(id).arg(Data::safe(name.text())).arg(credits.value()).arg(hasLab.isChecked()?1:0)},true)){QMessageBox::information(&dlg,"Course","Course added with ID "+QString::number(id));refresh();if(adminUi)refreshAdminStats();} });
        connect(edit, &QPushButton::clicked, &dlg, [&]()
                {int r=t->currentRow();if(r<0)return;QString id=t->item(r,0)->text();QDialog f(&dlg);f.setWindowTitle("Edit Course");QFormLayout form(&f);QLineEdit name(t->item(r,1)->text());QSpinBox credits;QCheckBox hasLab("This course includes a lab");credits.setRange(1,6);credits.setValue(t->item(r,2)->text().toInt());for(const QString &line:Data::read(Data::COURSES)){QStringList x=Data::fields(line);if(x.value(0)==id)hasLab.setChecked(x.value(4)=="1");}form.addRow("Course name",&name);form.addRow("Credit hours",&credits);form.addRow("Lab component",&hasLab);QPushButton save("Save"),cancel("Cancel");QHBoxLayout row;row.addWidget(&save);row.addWidget(&cancel);form.addRow(&row);connect(&save,&QPushButton::clicked,&f,&QDialog::accept);connect(&cancel,&QPushButton::clicked,&f,&QDialog::reject);if(f.exec()!=QDialog::Accepted)return;QStringList lines;for(const QString &line:Data::read(Data::COURSES)){QStringList x=Data::fields(line);if(x.value(0)==id){while(x.size()<5)x<<"0";x[1]=Data::safe(name.text());x[2]=QString::number(credits.value());x[4]=hasLab.isChecked()?"1":"0";}lines<<x.join('|');}Data::write(Data::COURSES,lines);refresh(); });
        connect(del, &QPushButton::clicked, &dlg, [&]()
                {int r=t->currentRow();if(r<0)return;QString id=t->item(r,0)->text();if(QMessageBox::question(&dlg,"Delete course","Delete course "+id+"? Existing enrollments and assignments may refer to it.")!=QMessageBox::Yes)return;QStringList lines;for(const QString &line:Data::read(Data::COURSES))if(Data::fields(line).value(0)!=id)lines<<line;Data::write(Data::COURSES,lines);refresh();if(adminUi)refreshAdminStats(); });
        connect(assign, &QPushButton::clicked, &dlg, [&]()
                {int r=t->currentRow();if(r<0){QMessageBox::information(&dlg,"Assign","Select a course first.");return;}assignTeacherForCourse(t->item(r,0)->text().toInt(),&dlg);refresh(); });
        connect(close, &QPushButton::clicked, &dlg, &QDialog::accept);
        dlg.exec();
    }
    void assignTeacherForCourse(int id, QWidget *parent)
    {
        QStringList teachers = Data::users("teacher");
        if (teachers.isEmpty())
        {
            QMessageBox::warning(parent, "Assign Teacher", "Create a teacher account first.");
            return;
        }
        QComboBox combo;
        for (const QString &line : teachers)
        {
            QStringList f = Data::fields(line);
            combo.addItem(f.value(3) + " (" + f.value(0) + ")", f.value(0));
        }
        QDialog dlg(parent);
        dlg.setWindowTitle("Assign Teacher to Course");
        QFormLayout form(&dlg);
        form.addRow("Course", new QLabel(QString::number(id) + " - " + Data::courseName(id)));
        form.addRow("Teacher", &combo);
        QPushButton save("Assign"), cancel("Cancel");
        QHBoxLayout row;
        row.addWidget(&save);
        row.addWidget(&cancel);
        form.addRow(&row);
        connect(&save, &QPushButton::clicked, &dlg, &QDialog::accept);
        connect(&cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
        if (dlg.exec() != QDialog::Accepted)
            return;
        QStringList lines;
        for (const QString &line : Data::read(Data::COURSES))
        {
            QStringList f = Data::fields(line);
            if (f.value(0).toInt() == id)
            {
                while (f.size() < 4)
                    f << "unassigned";
                f[3] = combo.currentData().toString();
            }
            lines << f.join('|');
        }
        if (Data::write(Data::COURSES, lines))
            QMessageBox::information(parent, "Assigned", "Teacher assigned to course successfully.");
    }
    void assignCourse()
    {
        QStringList courses = Data::read(Data::COURSES);
        QStringList teachers = Data::users("teacher");
        QStringList students = Data::users("student");
        if (courses.isEmpty())
        {
            QMessageBox::warning(dashboard, "Assign Courses", "Add at least one course first.");
            return;
        }
        if (teachers.isEmpty() && students.isEmpty())
        {
            QMessageBox::warning(dashboard, "Assign Courses", "Create teacher and student accounts first.");
            return;
        }
        QDialog dlg(dashboard);
        dlg.setWindowTitle("Assign Courses");
        dlg.setMinimumWidth(430);
        QFormLayout form(&dlg);
        QComboBox course, teacher, student;
        for (const QString &line : courses)
        {
            QStringList f = Data::fields(line);
            course.addItem(f.value(1) + " (ID " + f.value(0) + ")", f.value(0));
        }
        for (const QString &line : teachers)
        {
            QStringList f = Data::fields(line);
            teacher.addItem(f.value(3) + " (" + f.value(0) + ")", f.value(0));
        }
        for (const QString &line : students)
        {
            QStringList f = Data::fields(line);
            student.addItem(f.value(3) + " (" + f.value(0) + ")", f.value(0));
        }
        form.addRow("Course", &course);
        form.addRow("Teacher", &teacher);
        form.addRow("Student", &student);
        QPushButton assignTeacher("Assign Teacher"), enrollStudent("Enroll Student"), cancel("Close");
        QHBoxLayout row;
        row.addWidget(&assignTeacher);
        row.addWidget(&enrollStudent);
        row.addWidget(&cancel);
        form.addRow(&row);
        connect(&cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
        connect(&assignTeacher, &QPushButton::clicked, &dlg, [&]()
                {
            if (teacher.count() == 0) { QMessageBox::warning(&dlg, "Assign Teacher", "Create a teacher account first."); return; }
            int id=course.currentData().toInt(); QString teacherUser=teacher.currentData().toString(); QStringList lines;
            for (const QString &line : Data::read(Data::COURSES)) { QStringList f=Data::fields(line); if (f.value(0).toInt()==id) { while(f.size()<4) f<<"unassigned"; f[3]=teacherUser; } lines<<f.join('|'); }
            if (Data::write(Data::COURSES, lines)) QMessageBox::information(&dlg, "Assigned", "Teacher assigned to the selected course."); });
        connect(&enrollStudent, &QPushButton::clicked, &dlg, [&]()
                {
            if (student.count() == 0) { QMessageBox::warning(&dlg, "Enrollment", "Create a student account first."); return; }
            QString sid=student.currentData().toString(), cid=course.currentData().toString();
            for (const QString &line : Data::read(Data::ENROLLMENTS)) { QStringList f=Data::fields(line); if(f.value(0)==sid && f.value(1)==cid) { QMessageBox::information(&dlg,"Enrollment","This student is already enrolled in this course."); return; } }
            if (Data::write(Data::ENROLLMENTS, {sid+"|"+cid}, true)) QMessageBox::information(&dlg,"Enrollment","Student successfully enrolled in the course."); });
        dlg.exec();
    }
    void showCoursesForTeacher()
    {
        QList<QStringList> rows;
        for (const QString &line : Data::coursesForTeacher(q(current.getUsername())))
        {
            QStringList f = Data::fields(line);
            rows << QStringList{f.value(0), f.value(1), f.value(2), f.value(3)};
        }
        tableDialog("My Assigned Courses", {"ID", "Course", "Credits", "Teacher"}, rows);
    }
    void showCoursesForStudent()
    {
        QList<QStringList> rows;
        for (const QString &line : Data::courseLinesForStudent(q(current.getUsername())))
        {
            QStringList f = Data::fields(line);
            rows << QStringList{f.value(0), f.value(1), f.value(2), f.value(3)};
        }
        tableDialog("My Enrolled Courses", {"ID", "Course", "Credits", "Teacher"}, rows);
    }
    void createAssignment()
    {
        QStringList my = Data::coursesForTeacher(q(current.getUsername()));
        if (my.isEmpty())
        {
            QMessageBox::warning(dashboard, "Assignment", "No courses are assigned to your account. Ask the admin to assign a course first.");
            return;
        }
        QDialog dlg(dashboard);
        dlg.setWindowTitle("Create Assignment");
        QFormLayout form(&dlg);
        QComboBox course;
        for (const QString &line : my)
        {
            QStringList f = Data::fields(line);
            course.addItem(f.value(1) + " (ID " + f.value(0) + ")", f.value(0));
        }
        QLineEdit title;
        QTextEdit desc;
        desc.setFixedHeight(90);
        QWidget *attachmentWidget = new QWidget(&dlg);
        QLineEdit *attachmentPath = new QLineEdit(attachmentWidget);
        attachmentPath->setReadOnly(true);
        QPushButton *browseAttachment = new QPushButton("Choose File...", attachmentWidget);
        QHBoxLayout *attachmentRow = new QHBoxLayout(attachmentWidget);
        attachmentRow->setContentsMargins(0, 0, 0, 0);
        attachmentRow->addWidget(attachmentPath);
        attachmentRow->addWidget(browseAttachment);
        connect(browseAttachment, &QPushButton::clicked, &dlg, [&]() {
            QString selected = QFileDialog::getOpenFileName(&dlg, "Choose assignment instructions or file");
            if (!selected.isEmpty()) attachmentPath->setText(selected);
        });
        QDateEdit due(QDate::currentDate().addDays(7));
        due.setCalendarPopup(true);
        form.addRow("Course", &course);
        form.addRow("Title", &title);
        form.addRow("Description", &desc);
        form.addRow("Attachment (optional)", attachmentWidget);
        form.addRow("Due date", &due);
        QPushButton save("Create"), cancel("Cancel");
        QHBoxLayout row;
        row.addWidget(&save);
        row.addWidget(&cancel);
        form.addRow(&row);
        connect(&save, &QPushButton::clicked, &dlg, &QDialog::accept);
        connect(&cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
        if (dlg.exec() != QDialog::Accepted)
            return;
        if (Data::safe(title.text()).isEmpty())
        {
            QMessageBox::warning(dashboard, "Assignment", "Enter an assignment title.");
            return;
        }
        int id = Data::nextId(Data::ASSIGNMENTS, 0);
        QString storedAttachment;
        if (!attachmentPath->text().isEmpty())
        {
            QDir().mkpath("data/assignment_files");
            const QString original = attachmentPath->text();
            storedAttachment = QString("data/assignment_files/%1_%2")
                .arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss_zzz"), QFileInfo(original).fileName());
            if (!QFile::copy(original, storedAttachment))
            {
                QMessageBox::warning(dashboard, "Assignment", "The selected attachment could not be copied into the project data folder.");
                return;
            }
        }
        QString line = QString("%1|%2|%3|%4|%5|%6")
            .arg(id).arg(course.currentData().toString())
            .arg(Data::safe(title.text()), Data::safe(desc.toPlainText()), due.date().toString("yyyy-MM-dd"), storedAttachment);
        if (Data::write(Data::ASSIGNMENTS, {line}, true))
        {
            QString message = QString("New assignment: %1 in %2. Due: %3.")
                .arg(Data::safe(title.text()), Data::courseName(course.currentData().toInt()), due.date().toString("yyyy-MM-dd"));
            if (!storedAttachment.isEmpty()) message += " Assignment file attached: " + QFileInfo(storedAttachment).fileName() + ".";
            Data::notifyCourseStudents(course.currentData().toInt(), message, "assignment|" + QString::number(id));
            refreshNotificationBadge();
            QMessageBox::information(dashboard, "Assignment", "Assignment created successfully. Enrolled students have been notified.");
        }
    }
    void showStudentAssignments()
    {
        QSet<int> ids = Data::enrolledCourseIds(q(current.getUsername()));
        QList<QStringList> assignments;
        for (const QString &line : Data::assignmentsForCourses(ids))
        {
            const QStringList f = Data::fields(line);
            assignments << QStringList{f.value(0), Data::courseName(f.value(1).toInt()), f.value(2), f.value(3), f.value(4), f.value(5)};
        }
        QDialog dlg(dashboard);
        dlg.setWindowTitle("Assignments For My Courses");
        dlg.resize(1050, 520);
        QVBoxLayout *layout = new QVBoxLayout(&dlg);
        QTableWidget *table = new QTableWidget(assignments.size(), 6, &dlg);
        table->setHorizontalHeaderLabels({"ID", "Course", "Title", "Description", "Due Date", "Attachment"});
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        for (int r = 0; r < assignments.size(); ++r)
            for (int c = 0; c < 6; ++c)
                table->setItem(r, c, new QTableWidgetItem(c == 5 && !assignments[r].value(c).isEmpty() ? QFileInfo(assignments[r].value(c)).fileName() : (c == 5 ? "No file" : assignments[r].value(c))));
        layout->addWidget(table);
        QHBoxLayout *buttons = new QHBoxLayout;
        QPushButton *open = new QPushButton("Open Selected Attachment", &dlg);
        QPushButton *close = new QPushButton("Close", &dlg);
        buttons->addWidget(open); buttons->addStretch(); buttons->addWidget(close);
        layout->addLayout(buttons);
        connect(open, &QPushButton::clicked, &dlg, [&]() {
            int r = table->currentRow();
            if (r < 0) { QMessageBox::information(&dlg, "Attachment", "Select an assignment first."); return; }
            QString path = assignments[r].value(5);
            if (path.isEmpty() || !QFileInfo::exists(path)) { QMessageBox::information(&dlg, "Attachment", "No attachment is available for this assignment."); return; }
            if (!QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath())))
                QMessageBox::warning(&dlg, "Attachment", "Windows could not open this file.");
        });
        connect(close, &QPushButton::clicked, &dlg, &QDialog::accept);
        dlg.exec();
    }
    void uploadSolution()
    {
        QSet<int> ids = Data::enrolledCourseIds(q(current.getUsername()));
        QStringList assignments = Data::assignmentsForCourses(ids);
        if (assignments.isEmpty())
        {
            QMessageBox::information(dashboard, "Upload Solution", "There are no assignments for your enrolled courses yet.");
            return;
        }
        QDialog dlg(dashboard);
        dlg.setWindowTitle("Upload Solution");
        QFormLayout form(&dlg);
        QComboBox assignment;
        for (const QString &line : assignments)
        {
            QStringList f = Data::fields(line);
            assignment.addItem(f.value(2) + " (ID " + f.value(0) + ", " + Data::courseName(f.value(1).toInt()) + ")", f.value(0));
        }
        QTextEdit solution;
        solution.setPlaceholderText("Paste your solution text or enter the path/reference to your solution file.");
        solution.setMinimumHeight(120);
        QWidget *fileWidget = new QWidget(&dlg);
        QPushButton *browse = new QPushButton("Choose File...", fileWidget);
        QLineEdit *filePath = new QLineEdit(fileWidget);
        filePath->setReadOnly(true);
        QHBoxLayout *fileRow = new QHBoxLayout(fileWidget);
        fileRow->setContentsMargins(0, 0, 0, 0);
        fileRow->addWidget(filePath);
        fileRow->addWidget(browse);

        connect(browse, &QPushButton::clicked, &dlg, [&]()
                {
    QString p = QFileDialog::getOpenFileName(&dlg, "Select solution file");
    if (!p.isEmpty())
        filePath->setText(p); });

        form.addRow("Assignment", &assignment);
        form.addRow("Solution text", &solution);

        form.addRow("Optional file", fileWidget);

        QPushButton submit("Submit Solution"), cancel("Cancel");
        QHBoxLayout row;
        row.addWidget(&submit);
        row.addWidget(&cancel);
        form.addRow(&row);
        connect(&submit, &QPushButton::clicked, &dlg, &QDialog::accept);
        connect(&cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
        if (dlg.exec() != QDialog::Accepted)
            return;
        QString value = Data::safe(solution.toPlainText());
        if (!filePath->text().isEmpty())
        {
            QDir().mkpath("data/submission_files");
            QString original = filePath->text();
            QString stored = QString("data/submission_files/%1_%2").arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss_zzz"), QFileInfo(original).fileName());
            if (!QFile::copy(original, stored))
            {
                QMessageBox::warning(dashboard, "Upload Solution", "Could not copy the selected file into the project data folder.");
                return;
            }
            value += (value.isEmpty() ? "" : " ") + QString("[File: %1]").arg(stored);
        }
        if (value.isEmpty())
        {
            QMessageBox::warning(dashboard, "Submission", "Enter solution text or choose a file.");
            return;
        }
        int aid = assignment.currentData().toInt();
        QStringList lines;
        bool replaced = false;
        for (const QString &line : Data::read(Data::SUBMISSIONS))
        {
            QStringList f = Data::fields(line);
            if (f.value(0).toInt() == aid && f.value(1) == q(current.getUsername()))
            {
                lines << QString("%1|%2|%3|Submitted").arg(aid).arg(q(current.getUsername()), value);
                replaced = true;
            }
            else
                lines << line;
        }
        if (!replaced)
            lines << QString("%1|%2|%3|Submitted").arg(aid).arg(q(current.getUsername()), value);
        if (Data::write(Data::SUBMISSIONS, lines))
        {
            QString courseName = Data::courseName(0);
            QString teacherName;
            for (const QString &a : Data::read(Data::ASSIGNMENTS)) if (Data::fields(a).value(0).toInt() == aid) {
                int cid = Data::fields(a).value(1).toInt(); courseName = Data::courseName(cid);
                for (const QString &c : Data::read(Data::COURSES)) if (Data::fields(c).value(0).toInt() == cid) teacherName = Data::fields(c).value(3);
            }
            if (!teacherName.isEmpty() && teacherName != "unassigned")
                Data::notify(teacherName, "teacher", QString("New solution uploaded by %1 for assignment %2 in %3.").arg(q(current.getUsername())).arg(aid).arg(courseName),
                             "submission|" + QString::number(aid) + "|" + q(current.getUsername()) + "|" + QDateTime::currentDateTime().toString("yyyyMMddhhmmss"));
            refreshNotificationBadge();
            QMessageBox::information(dashboard, "Submitted", "Your solution has been saved successfully. Status: Submitted (awaiting teacher review). Your teacher has been notified.");
        }
        else
            QMessageBox::warning(dashboard, "Submission", "Could not save submission.");
    }
    void showStudentSubmissions()
    {
        QList<QStringList> rows;
        QString u = q(current.getUsername());
        for (const QString &line : Data::read(Data::SUBMISSIONS))
        {
            QStringList f = Data::fields(line);
            if (f.value(1) == u)
            {
                QString status = f.value(3, "Submitted");
                if (status.compare("Pending", Qt::CaseInsensitive) == 0 || status.isEmpty()) status = "Submitted";
                rows << QStringList{f.value(0), f.value(2), status};
            }
        }
        tableDialog("My Submission Status", {"Assignment ID", "Solution", "Status"}, rows);
    }
    void showSubmissions(bool uploaded)
    {
        QSet<int> courseIds;
        for (const QString &line : Data::coursesForTeacher(q(current.getUsername())))
            courseIds.insert(Data::fields(line).value(0).toInt());
        const QStringList assignmentLines = Data::assignmentsForCourses(courseIds);
        QList<QStringList> rows;
        if (!uploaded)
        {
            // Pending means a student has NOT uploaded anything for this assignment.
            for (const QString &assignmentLine : assignmentLines)
            {
                const QStringList a = Data::fields(assignmentLine);
                const int aid = a.value(0).toInt();
                const int cid = a.value(1).toInt();
                for (const QString &enrollment : Data::read(Data::ENROLLMENTS))
                {
                    const QStringList e = Data::fields(enrollment);
                    if (e.value(1).toInt() != cid) continue;
                    const QString student = e.value(0);
                    bool hasSubmitted = false;
                    for (const QString &submission : Data::read(Data::SUBMISSIONS))
                    {
                        const QStringList sub = Data::fields(submission);
                        if (sub.value(0).toInt() == aid && sub.value(1) == student) { hasSubmitted = true; break; }
                    }
                    if (!hasSubmitted)
                        rows << QStringList{QString::number(aid), a.value(2), student, "Not Submitted", a.value(4)};
                }
            }
            tableDialog("Students Who Have Not Submitted", {"Assignment ID", "Assignment", "Student", "Status", "Due Date"}, rows);
            return;
        }

        // Uploaded view includes every real submission, even legacy records whose status was Pending.
        QSet<int> assignmentIds;
        for (const QString &aLine : assignmentLines)
            assignmentIds.insert(Data::fields(aLine).value(0).toInt());
        for (const QString &line : Data::read(Data::SUBMISSIONS))
        {
            const QStringList f = Data::fields(line);
            const int aid = f.value(0).toInt();
            if (!assignmentIds.contains(aid))
                continue;
            QString status = f.value(3, "Submitted");
            if (status.compare("Pending", Qt::CaseInsensitive) == 0 || status.isEmpty()) status = "Submitted";
            QString assignmentTitle;
            for (const QString &aLine : assignmentLines) if (Data::fields(aLine).value(0).toInt() == aid) { assignmentTitle = Data::fields(aLine).value(2); break; }
            rows << QStringList{QString::number(aid), assignmentTitle, f.value(1), status, f.value(2)};
        }
        QDialog dlg(dashboard);
        dlg.setWindowTitle("Submitted Solutions");
        dlg.resize(1050, 520);
        QVBoxLayout *layout = new QVBoxLayout(&dlg);
        QTableWidget *table = new QTableWidget(rows.size(), 5, &dlg);
        table->setHorizontalHeaderLabels({"Assignment ID", "Assignment", "Student", "Review Status", "Solution / File"});
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        for (int r = 0; r < rows.size(); ++r)
            for (int c = 0; c < 5; ++c)
                table->setItem(r, c, new QTableWidgetItem(rows[r].value(c)));
        layout->addWidget(table);
        QHBoxLayout *buttons = new QHBoxLayout;
        QPushButton *openFile = new QPushButton("Open Submitted File", &dlg);
        QPushButton *close = new QPushButton("Close", &dlg);
        buttons->addWidget(openFile); buttons->addStretch(); buttons->addWidget(close);
        layout->addLayout(buttons);
        connect(openFile, &QPushButton::clicked, &dlg, [&]() {
            const int r = table->currentRow();
            if (r < 0) { QMessageBox::information(&dlg, "Submission File", "Select a submission first."); return; }
            const QString payload = rows[r].value(4);
            const int marker = payload.indexOf("[File: ");
            const int end = marker >= 0 ? payload.indexOf(']', marker) : -1;
            if (marker < 0 || end < 0) { QMessageBox::information(&dlg, "Submission File", "This submission contains text only and has no attached file."); return; }
            const QString path = payload.mid(marker + 7, end - marker - 7);
            if (!QFileInfo::exists(path)) { QMessageBox::warning(&dlg, "Submission File", "The submitted file could not be found."); return; }
            if (!QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath())))
                QMessageBox::warning(&dlg, "Submission File", "Windows could not open this file.");
        });
        connect(close, &QPushButton::clicked, &dlg, &QDialog::accept);
        dlg.exec();
    }
    void updateSubmissionStatus()
    {
        QSet<int> ids;
        for (const QString &line : Data::coursesForTeacher(q(current.getUsername())))
            ids.insert(Data::fields(line).value(0).toInt());
        QSet<int> aids;
        for (const QString &line : Data::assignmentsForCourses(ids))
            aids.insert(Data::fields(line).value(0).toInt());
        QStringList choices;
        for (const QString &line : Data::read(Data::SUBMISSIONS))
        {
            QStringList f = Data::fields(line);
            if (aids.contains(f.value(0).toInt()))
                choices << QString("Assignment %1 - %2 (%3) [current: %4]").arg(f.value(0), f.value(1), f.value(2), f.value(3));
        }
        if (choices.isEmpty())
        {
            QMessageBox::information(dashboard, "Update Status", "No submissions to update.");
            return;
        }
        bool ok = false;
        QString selected = QInputDialog::getItem(dashboard, "Select Submission", "Submission", choices, 0, false, &ok);
        if (!ok)
            return;
        int index = choices.indexOf(selected);
        QStringList subs;
        for (const QString &line : Data::read(Data::SUBMISSIONS))
        {
            QStringList f = Data::fields(line);
            if (aids.contains(f.value(0).toInt()))
                subs << line;
        }
        if (index < 0 || index >= subs.size())
            return;
        QStringList target = Data::fields(subs[index]);
        QStringList statuses = {"Submitted", "Accepted", "Rejected", "Needs Revision"};
        QString status = QInputDialog::getItem(dashboard, "Set Status", "New status", statuses, 0, false, &ok);
        if (!ok)
            return;
        QStringList all;
        bool changed = false;
        for (const QString &line : Data::read(Data::SUBMISSIONS))
        {
            QStringList f = Data::fields(line);
            if (!changed && f.value(0) == target.value(0) && f.value(1) == target.value(1))
            {
                while (f.size() < 4)
                    f << "Pending";
                f[3] = status;
                changed = true;
                all << f.join('|');
            }
            else
                all << line;
        }
        if (Data::write(Data::SUBMISSIONS, all))
        {
            QMessageBox::information(dashboard, "Status", "Submission review status updated.");
            refreshNotificationBadge();
        }
    }
    void enterMarks()
    {
        QStringList courses = Data::coursesForTeacher(q(current.getUsername()));
        if (courses.isEmpty()) { QMessageBox::warning(dashboard, "Marks", "No courses are assigned to you."); return; }
        QDialog dlg(dashboard); dlg.setWindowTitle("Upload Assessment Marks"); dlg.resize(470, 500);
        QFormLayout form(&dlg); QComboBox course, student, assessment, number;
        for (const QString &line : courses) { QStringList f=Data::fields(line); course.addItem(f.value(1)+" ("+f.value(0)+")",f.value(0)); }
        auto loadStudents = [&]() { student.clear(); int id=course.currentData().toInt(); QSet<QString> names;
            for (const QString &line : Data::read(Data::ENROLLMENTS)) { QStringList f=Data::fields(line); if(f.value(1).toInt()==id) names.insert(f.value(0)); }
            for (const QString &line : Data::users("student")) { QStringList f=Data::fields(line); if(names.contains(f.value(0))) student.addItem(f.value(3)+" ("+f.value(0)+")",f.value(0)); } };
        loadStudents(); connect(&course,QOverload<int>::of(&QComboBox::currentIndexChanged),&dlg,[&](int){loadStudents();});
        assessment.addItem("Quiz", "Quiz"); assessment.addItem("Assignment", "Assignment");
        assessment.addItem("Midterm", "Midterm"); assessment.addItem("Final Exam", "Final");
        assessment.addItem("Lab Practical", "Practical"); assessment.addItem("Lab Viva", "Viva"); assessment.addItem("Lab Report", "Lab Report");
        auto updateNumber = [&]() { number.clear(); QString type=assessment.currentData().toString();
            if(type=="Quiz") for(int i=1;i<=4;++i) number.addItem(QString("Quiz No. %1").arg(i),i);
            else if(type=="Assignment") for(int i=1;i<=4;++i) number.addItem(QString("Assignment No. %1").arg(i),i);
            else number.addItem(type+" (1)",1);
        };
        updateNumber(); connect(&assessment,QOverload<int>::of(&QComboBox::currentIndexChanged),&dlg,[&](int){updateNumber();});
        QDoubleSpinBox obtained, maximum;
        auto setup=[&](QDoubleSpinBox &w){w.setRange(0,1000);w.setDecimals(2);w.setSingleStep(0.5);}; setup(obtained); setup(maximum); maximum.setValue(10);
        QLabel note("Quiz category weight: 15 marks for all four quizzes. Assignment category weight: 10 marks for all four assignments. Enter the raw score and maximum score for this numbered assessment."); note.setWordWrap(true);
        form.addRow("Course",&course); form.addRow("Student",&student); form.addRow("Assessment Type",&assessment); form.addRow("Assessment Number",&number);
        form.addRow("Obtained Marks",&obtained); form.addRow("Maximum Marks",&maximum); form.addRow(&note);
        auto toggleLab = [&]() { bool hasLab=false; QString cid=course.currentData().toString(); for(const QString &c:Data::read(Data::COURSES)){QStringList f=Data::fields(c);if(f.value(0)==cid)hasLab=(f.value(4)=="1");}
            bool labType=assessment.currentData().toString()=="Practical"||assessment.currentData().toString()=="Viva"||assessment.currentData().toString()=="Lab Report";
            QStandardItemModel *model=qobject_cast<QStandardItemModel *>(assessment.model());
            if(model) for(int i=4;i<=6;++i) { QStandardItem *item=model->item(i); if(item) item->setEnabled(hasLab); }
            if(!hasLab && labType) assessment.setCurrentIndex(0);
        };
        toggleLab(); // Apply the selected course's lab setting before the dialog is first shown.
        connect(&course,QOverload<int>::of(&QComboBox::currentIndexChanged),&dlg,[&](int){toggleLab();});
        connect(&assessment,QOverload<int>::of(&QComboBox::currentIndexChanged),&dlg,[&](int){toggleLab();});
        QPushButton save("Save Marks"),cancel("Cancel"); QHBoxLayout row; row.addWidget(&save); row.addWidget(&cancel); form.addRow(&row);
        connect(&save,&QPushButton::clicked,&dlg,&QDialog::accept); connect(&cancel,&QPushButton::clicked,&dlg,&QDialog::reject);
        if(dlg.exec()!=QDialog::Accepted)return;
        if(student.count()==0){QMessageBox::warning(dashboard,"Marks","No students are enrolled in this course.");return;}
        QString stu=student.currentData().toString(),cid=course.currentData().toString(),type=assessment.currentData().toString(); int no=number.currentData().toInt();
        if(maximum.value()<=0 || obtained.value()>maximum.value()){QMessageBox::warning(dashboard,"Marks","Obtained marks cannot exceed maximum marks, and maximum must be greater than zero.");return;}
        if((type=="Quiz"||type=="Assignment") && no<1){QMessageBox::warning(dashboard,"Marks","Select a valid assessment number.");return;}
        QString record=QString("%1|%2|%3|%4|%5|%6|%7|%8").arg(stu,cid,type).arg(no).arg(obtained.value()).arg(maximum.value()).arg(q(current.getUsername()),QDateTime::currentDateTime().toString(Qt::ISODate));
        QStringList all; bool replaced=false;
        for(const QString &line:Data::read(Data::MARKS)){QStringList f=Data::fields(line); if(f.size()>=8 && f.value(0)==stu && f.value(1)==cid && f.value(2)==type && f.value(3).toInt()==no){all<<record;replaced=true;} else all<<line;}
        if(!replaced) all<<record;
        if(Data::write(Data::MARKS,all)){
            Data::notify(stu,"student",QString("%1 marks uploaded for %2 in %3 by %4.").arg(type=="Quiz"?QString("Quiz No. %1").arg(no):type=="Assignment"?QString("Assignment No. %1").arg(no):type).arg(Data::courseName(cid.toInt())).arg(q(current.getUsername())),"marks|"+cid+"|"+stu+"|"+type+"|"+QString::number(no)+"|"+QDateTime::currentDateTime().toString("yyyyMMddhhmmsszzz"));
            refreshNotificationBadge();
            QMessageBox::information(dashboard,"Marks","Assessment marks saved. The semester category weight will be calculated automatically.");
        }
    }
    void markAttendance()
    {
        QStringList courses = Data::coursesForTeacher(q(current.getUsername()));
        if (courses.isEmpty())
        {
            QMessageBox::warning(dashboard, "Attendance", "No courses are assigned to you.");
            return;
        }
        QDialog dlg(dashboard);
        dlg.setWindowTitle("Mark Attendance");
        QFormLayout form(&dlg);
        QComboBox course, student, status;
        for (const QString &line : courses)
        {
            QStringList f = Data::fields(line);
            course.addItem(f.value(1) + " (" + f.value(0) + ")", f.value(0));
        }
        auto load = [&]()
        {student.clear();int id=course.currentData().toInt();QSet<QString> names;for(const QString &line:Data::read(Data::ENROLLMENTS)){QStringList f=Data::fields(line);if(f.value(1).toInt()==id)names.insert(f.value(0));}for(const QString &line:Data::users("student")){QStringList f=Data::fields(line);if(names.contains(f.value(0)))student.addItem(f.value(3)+" ("+f.value(0)+")",f.value(0));} };
        load();
        connect(&course, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, [&](int)
                { load(); });
        QDateEdit date(QDate::currentDate());
        date.setCalendarPopup(true);
        status.addItems({"Present", "Absent", "Late"});
        form.addRow("Course", &course);
        form.addRow("Student", &student);
        form.addRow("Date", &date);
        form.addRow("Status", &status);
        QPushButton save("Save Attendance"), cancel("Cancel");
        QHBoxLayout row;
        row.addWidget(&save);
        row.addWidget(&cancel);
        form.addRow(&row);
        connect(&save, &QPushButton::clicked, &dlg, &QDialog::accept);
        connect(&cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
        if (dlg.exec() != QDialog::Accepted)
            return;
        if (student.count() == 0)
        {
            QMessageBox::warning(dashboard, "Attendance", "No students enrolled in this course.");
            return;
        }
        QString stu = student.currentData().toString(), cid = course.currentData().toString(), day = date.date().toString("yyyy-MM-dd");
        QStringList lines;
        bool replaced = false;
        for (const QString &line : Data::read(Data::ATTENDANCE))
        {
            QStringList f = Data::fields(line);
            if (f.value(0) == stu && f.value(1) == cid && f.value(2) == day)
            {
                lines << QString("%1|%2|%3|%4").arg(stu, cid, day, status.currentText());
                replaced = true;
            }
            else
                lines << line;
        }
        if (!replaced)
            lines << QString("%1|%2|%3|%4").arg(stu, cid, day, status.currentText());
        if (Data::write(Data::ATTENDANCE, lines))
            QMessageBox::information(dashboard, "Attendance", "Attendance saved.");
    }
    void generateResult()
    {
        QStringList courses = Data::coursesForTeacher(q(current.getUsername()));
        if (courses.isEmpty())
        {
            QMessageBox::warning(dashboard, "Results", "No courses are assigned to you.");
            return;
        }
        QDialog dlg(dashboard);
        dlg.setWindowTitle("Generate Result");
        QFormLayout form(&dlg);
        QComboBox course, student;
        for (const QString &line : courses)
        {
            QStringList f = Data::fields(line);
            course.addItem(f.value(1) + " (" + f.value(0) + ")", f.value(0));
        }
        auto load = [&]()
        {student.clear();QString cid=course.currentData().toString();QSet<QString> names;for(const QString &line:Data::read(Data::MARKS)){QStringList f=Data::fields(line);if(f.value(1)==cid)names.insert(f.value(0));}for(const QString &line:Data::users("student")){QStringList f=Data::fields(line);if(names.contains(f.value(0)))student.addItem(f.value(3)+" ("+f.value(0)+")",f.value(0));} };
        load();
        connect(&course, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, [&](int)
                { load(); });
        QLineEdit semester;
        semester.setText("Fall-2026");
        form.addRow("Course", &course);
        form.addRow("Student", &student);
        form.addRow("Semester", &semester);
        QPushButton save("Generate"), cancel("Cancel");
        QHBoxLayout row;
        row.addWidget(&save);
        row.addWidget(&cancel);
        form.addRow(&row);
        connect(&save, &QPushButton::clicked, &dlg, &QDialog::accept);
        connect(&cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
        if (dlg.exec() != QDialog::Accepted)
            return;
        if (student.count() == 0)
        {
            QMessageBox::warning(dashboard, "Result", "Upload marks for a student first.");
            return;
        }
        QString stu = student.currentData().toString(), cid = course.currentData().toString();
        bool foundMarks = false;
        double marks = Data::calculateCourseTotal(stu, cid, &foundMarks);
        if (!foundMarks || marks < 0)
            return;
        QString resultId = QString::number(Data::nextId(Data::RESULTS, 0));
        QString line = QString("%1|%2|%3|%4|%5|%6").arg(resultId, stu, Data::courseName(cid.toInt())).arg(marks).arg(Data::grade(marks), Data::safe(semester.text()));
        if (Data::write(Data::RESULTS, {line}, true))
            QMessageBox::information(dashboard, "Result", "Result generated. Grade: " + Data::grade(marks));
    }
    void showResultsForTeacher()
    {
        QSet<QString> courseNames;
        for (const QString &line : Data::coursesForTeacher(q(current.getUsername())))
            courseNames.insert(Data::fields(line).value(1));
        QList<QStringList> rows;
        for (const QString &line : Data::read(Data::RESULTS))
        {
            QStringList f = Data::fields(line);
            if (courseNames.contains(f.value(2)))
                rows << f;
        }
        tableDialog("Results For My Courses", {"Result ID", "Student", "Course", "Marks", "Grade", "Semester"}, rows);
    }
    void showStudentMarks()
    {
        QList<QStringList> rows;
        QString u=q(current.getUsername());
        QSet<QString> courseIds;
        for(const QString &line:Data::read(Data::MARKS)){QStringList f=Data::fields(line);if(f.value(0)==u)courseIds.insert(f.value(1));}
        for(const QString &cid:courseIds)
        {
            for(const QString &line:Data::read(Data::MARKS))
            {
                QStringList f=Data::fields(line); if(f.value(0)!=u||f.value(1)!=cid)continue;
                if(f.size()==8)
                    rows << QStringList{Data::courseName(cid.toInt()), f.value(2)=="Quiz"?QString("Quiz No. %1").arg(f.value(3)):f.value(2)=="Assignment"?QString("Assignment No. %1").arg(f.value(3)):f.value(2), f.value(4), f.value(5)};
                else if(f.size()>=9)
                    rows << QStringList{Data::courseName(cid.toInt()),"Legacy semester record",f.value(2),"—"};
                else if(f.size()>=3)
                    rows << QStringList{Data::courseName(cid.toInt()),"Legacy total",f.value(2),"—"};
            }
            bool found=false; double total=Data::calculateCourseTotal(u,cid,&found);
            if(found) rows << QStringList{Data::courseName(cid.toInt()),"Weighted semester total",QString::number(total,'f',2),"/ 100"};
        }
        tableDialog("My Assessment Marks", {"Course","Assessment","Obtained","Maximum"}, rows);
    }
    void showStudentAttendance()
    {
        QList<QStringList> rows;
        QString u = q(current.getUsername());
        for (const QString &line : Data::read(Data::ATTENDANCE))
        {
            QStringList f = Data::fields(line);
            if (f.value(0) == u)
                rows << QStringList{Data::courseName(f.value(1).toInt()), f.value(2), f.value(3)};
        }
        tableDialog("My Attendance", {"Course", "Date", "Status"}, rows);
    }
    void showStudentResults()
    {
        QList<QStringList> rows;
        QString u = q(current.getUsername());
        for (const QString &line : Data::read(Data::RESULTS))
        {
            QStringList f = Data::fields(line);
            if (f.value(1) == u)
                rows << f;
        }
        tableDialog("My Results", {"Result ID", "Student", "Course", "Marks", "Grade", "Semester"}, rows);
    }
    void showNotifications()
    {
        QString username=q(current.getUsername()); QList<QStringList> rows;
        for(const QString &line:Data::read(Data::NOTIFICATIONS)){QStringList f=Data::fields(line);if(f.value(0)==username){rows<<QStringList{f.value(2),f.value(3),f.value(4)=="1"?"Read":"Unread"};}}
        if(rows.isEmpty()){QMessageBox::information(dashboard,"Notifications","You have no notifications.");refreshNotificationBadge();return;}
        tableDialog("Notification History",{"Date","Message","Status"},rows);
        QStringList updated; for(const QString &line:Data::read(Data::NOTIFICATIONS)){QStringList f=Data::fields(line);if(f.value(0)==username&&f.value(4)!="1"){while(f.size()<6)f<<"";f[4]="1";updated<<f.join('|');}else updated<<line;} Data::write(Data::NOTIFICATIONS,updated); refreshNotificationBadge();
    }
    void showProfile()
    {
        QString username=q(current.getUsername());
        QStringList account;
        for(const QString &line:Data::users()) { QStringList f=Data::fields(line); if(f.value(0)==username){account=f;break;} }
        if(account.size()<6){QMessageBox::warning(dashboard,"Profile","Your account details could not be loaded.");return;}
        QDialog dlg(dashboard); dlg.setWindowTitle("Edit My Profile");
        QFormLayout form(&dlg);
        QLabel user(account.value(0)), role(account.value(2)), name(account.value(3));
        QLineEdit email(account.value(4)), phone(account.value(5));
        form.addRow("Username",&user); form.addRow("Role",&role); form.addRow("Name",&name);
        form.addRow("Email",&email); form.addRow("Phone",&phone);
        QPushButton save("Save Changes"),cancel("Cancel"); QHBoxLayout buttons; buttons.addWidget(&save); buttons.addWidget(&cancel); form.addRow(&buttons);
        connect(&save,&QPushButton::clicked,&dlg,&QDialog::accept); connect(&cancel,&QPushButton::clicked,&dlg,&QDialog::reject);
        if(dlg.exec()!=QDialog::Accepted)return;
        QString newEmail=Data::safe(email.text()),newPhone=Data::safe(phone.text());
        if(newEmail.isEmpty()||!newEmail.contains('@')||newEmail.endsWith('@')||newEmail.startsWith('@')){QMessageBox::warning(dashboard,"Invalid Email","Please enter a valid email address.");return;}
        if(newPhone.isEmpty()){QMessageBox::warning(dashboard,"Invalid Phone","Phone number cannot be empty.");return;}
        QStringList updated;
        for(const QString &line:Data::read(Data::USERS))
        {
            QStringList f=Data::fields(line);
            if(f.value(0)==username){while(f.size()<6)f<<"";f[4]=newEmail;f[5]=newPhone;updated<<f.join('|');}
            else updated<<line;
        }
        if(Data::write(Data::USERS,updated)) QMessageBox::information(dashboard,"Profile Updated","Your email and phone number have been updated successfully.");
        else QMessageBox::warning(dashboard,"Profile","Could not save your profile changes.");
    }

};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    std::string error;
    if (!PortalData::initialize(&error))
    {
        QMessageBox::critical(0, "Startup error", QString::fromStdString(error));
        return 1;
    }
    PortalWindow window;
    window.show();
    return app.exec();
}
