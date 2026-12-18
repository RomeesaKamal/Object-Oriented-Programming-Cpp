#ifndef RESULTCARD_H
#define RESULTCARD_H

#include <string>
using namespace std;

class ResultCard
{
private:
    int resultID;
    string studentUsername;
    string courseName;
    float marks;
    string grade;
    string semester;

public:
    ResultCard();
    ResultCard(int id, string studentU, string course, float marks, string grade, string sem);

    void generateResult();
    void viewResult();
    void getResultDetails();

    // ---------- File Handling (Persistence Layer) ----------
    static const string RESULTS_FILE;

    static string calculateGrade(float marks);
    static int nextResultID();
    static bool generateResultForStudent(const string &studentUsername, const string &courseName,
                                          float marks, const string &semester);
    static void viewResultsForStudent(const string &studentUsername);
};

#endif
