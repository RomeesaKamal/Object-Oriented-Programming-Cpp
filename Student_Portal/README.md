# Student Portal (C++ OOP Project — with File Handling)

Semester project implementing OOP concepts in C++. This version is **fully functional**:
every class method is implemented and all data (users, courses, enrollments,
assignments, submissions, marks, attendance, results) is **persisted to text files**
under a `data/` folder using `fstream`, so nothing is lost between runs.

## How to Build & Run

### Option 1 — using the Makefile (Linux/macOS, or Windows with MinGW + make)
```
make
./StudentPortal      # Linux/macOS
StudentPortal.exe    # Windows
```

### Option 2 — compile directly with g++
```
g++ -std=c++11 -Wall main.cpp User.cpp Admin.cpp Teacher.cpp Student.cpp Course.cpp ResultCard.cpp -o StudentPortal
./StudentPortal
```

On first run, the program automatically creates a `data/` folder with empty
`.txt` data files and seeds a default admin account:

```
Username: admin
Password: admin123
```

Log in as admin to create courses and student/teacher accounts, or use the
"Register" option on the main menu for students/teachers to self-sign-up.

## File Handling / Data Files

| File                     | Format                                              |
|--------------------------|------------------------------------------------------|
| data/users.txt           | username\|password\|role\|name\|email\|phone          |
| data/courses.txt         | courseID\|courseName\|creditHours\|teacherUsername\|hasLab |
| data/enrollments.txt     | studentUsername\|courseID                             |
| data/assignments.txt     | assignmentID\|courseID\|title\|description\|dueDate    |
| data/submissions.txt     | assignmentID\|studentUsername\|solution\|status        |
| data/marks.txt           | student\|courseID\|type\|number\|obtained\|maximum\|teacher\|timestamp (new); legacy formats remain readable |
| data/attendance.txt      | studentUsername\|courseID\|date\|status                |
| data/results.txt         | resultID\|studentUsername\|courseName\|marks\|grade\|semester |

## Roles & Features
- **Admin**: add student accounts, manage/reset logins, create courses, assign
  teachers to courses, enroll students in courses.
- **Teacher**: create assignments, review/approve submissions, upload marks,
  mark attendance, generate results (auto-computed letter grade).
- **Student**: view enrolled courses, view/submit assignments, check
  submission status, view marks/attendance/results.

## Notes
- The Qt Widgets application is the primary GUI entry point (`qt_main.cpp`).
  The original console entry point (`main.cpp`) is kept separately and is not
  included in the Qt executable.
- Grading scale: A+ ≥ 90, A ≥ 85, A- ≥ 80, B+ ≥ 75, B ≥ 70,
  B- ≥ 65, C ≥ 60, D ≥ 50, otherwise F.

## Qt Widgets GUI build

A Qt Widgets frontend is provided separately from the original console program.
It reuses the same OOP classes and `data/*.txt` persistence format. The Qt target
uses standard Qt widgets only (no custom widgets).

### Build with qmake (Qt 5 or Qt 6)

Open a Qt-enabled terminal in this folder and run:

```sh
qmake StudentPortalQt.pro
make
```

Run `StudentPortalQt.exe` on Windows or `./StudentPortalQt` on Linux/macOS.

### Build with CMake

```sh
cmake -S . -B build
cmake --build build --config Release
```

The Qt GUI entry point is `qt_main.cpp`. The original console entry point remains
`main.cpp`; it is intentionally excluded from the Qt target to avoid duplicate
`main()` definitions. On first launch, the GUI creates the same `data/` files
and default administrator account (`admin` / `admin123`) if the user file is
empty. Student and teacher self-registration is available from the login screen.

## Assessment marks and notifications

- Courses can be marked as having a lab in **Admin → Manage Courses → Add/Edit**.
- Non-lab courses use Quiz 15, Assignment 10, Midterm 25 and Final 50 (total 100).
- All four quizzes contribute equally to the 15 semester marks; all four assignments contribute equally to the 10. Each quiz/assignment may have its own maximum (for example, 5 or 10 marks), and each score is normalized against its own maximum. An assessment not yet uploaded contributes zero until entered. Teachers select Quiz No. 1–4 or Assignment No. 1–4. Re-entering the same numbered assessment updates that record instead of creating a duplicate.
- Lab courses scale theory components to 75 (Quiz 11.25, Assignment 7.50, Midterm 18.75, Final 37.50) and add Practical 10, Viva 5 and Lab Reports 10 (overall 100).
- Each assessment is stored separately in `data/marks.txt` with its type, number, obtained marks, maximum marks, teacher and timestamp. Older total-mark records remain readable.
- Students, teachers and administrators can edit their own email and phone number using **My Profile**. Username, role and name are not editable there.
- Persistent notifications are stored in `data/notifications.txt` (created automatically on first launch); notification history records read/unread status.
- Assignment creation notifies enrolled students; solution uploads notify the assigned teacher; assessment mark uploads/updates notify the relevant student. Teachers and enrolled students receive a one-time reminder when an assignment is due the following day, when they log in.

### Windows build (MSYS2 UCRT64 / MinGW)

Run these commands from the project folder in the VS Code PowerShell terminal:

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:/msys64/ucrt64"
cmake --build build --parallel
.\build\StudentPortalQt.exe
```

## Assignment submission workflow and notifications

- Teachers can create an assignment with a title, description, due date, and optional attachment. Attachments are copied into `data/assignment_files/` and their relative paths are stored with the assignment record.
- Students can open an assignment attachment from **Assignments** using **Open Selected Attachment**.
- A student solution is saved with status `Submitted` immediately. It appears in the teacher's **Submitted Solutions** list and is not counted as a missing submission.
- The teacher's **Pending Assignments** view lists enrolled students who have not submitted a solution for each assignment.
- Existing submission records that used the old `Pending` label are treated as submitted when displayed, because a submission record exists.
- A red unread-count badge appears beside **Notifications**. Opening notification history marks the displayed notifications as read and refreshes the badge.
- Assignment records with the original five fields remain supported; the optional sixth field stores an attachment path.
