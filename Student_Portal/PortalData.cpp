#include "PortalData.h"
#include <QDir>
#include <QFileInfo>
#include <fstream>
#include <sstream>

static const char *DATA_FILES[] = {
    "data/users.txt", "data/courses.txt", "data/enrollments.txt",
    "data/assignments.txt", "data/submissions.txt", "data/marks.txt",
    "data/attendance.txt", "data/results.txt", "data/notifications.txt"
};

bool PortalData::initialize(std::string *error)
{
    if (!QDir().mkpath("data")) {
        if (error) *error = "Could not create the data directory.";
        return false;
    }
    for (unsigned int i = 0; i < sizeof(DATA_FILES) / sizeof(DATA_FILES[0]); ++i) {
        if (!QFileInfo::exists(DATA_FILES[i])) {
            std::ofstream file(DATA_FILES[i]);
            if (!file.is_open()) {
                if (error) *error = std::string("Could not create ") + DATA_FILES[i];
                return false;
            }
        }
    }

    std::ifstream users("data/users.txt");
    bool empty = !users.good() || users.peek() == std::ifstream::traits_type::eof();
    users.close();
    if (empty) {
        User admin("admin", "admin123", "admin", "Default Admin",
                   "admin@portal.edu", "0000000000");
        if (!User::registerUser(admin)) {
            if (error) *error = "Could not create the default administrator account.";
            return false;
        }
    }
    return true;
}

bool PortalData::authenticate(const std::string &username, const std::string &password, User &user)
{
    return User::authenticate(username, password, user);
}

bool PortalData::registerAccount(User user, std::string *error)
{
    if (user.getUsername().empty() || user.getName().empty() || user.getRole().empty()) {
        if (error) *error = "Name, username and role are required.";
        return false;
    }
    if (User::usernameExists(user.getUsername())) {
        if (error) *error = "That username is already in use.";
        return false;
    }
    if (!User::registerUser(user)) {
        if (error) *error = "Could not save the account.";
        return false;
    }
    return true;
}

std::vector<PortalRecord> PortalData::readFile(const std::string &path)
{
    std::vector<PortalRecord> records;
    std::ifstream file(path.c_str());
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        PortalRecord record;
        std::stringstream stream(line);
        std::string field;
        while (std::getline(stream, field, '|')) record.fields.push_back(field);
        records.push_back(record);
    }
    return records;
}

int PortalData::countByRole(const std::string &role)
{
    const std::vector<PortalRecord> users = readFile("data/users.txt");
    int count = 0;
    for (std::size_t i = 0; i < users.size(); ++i)
        if (users[i].fields.size() > 2 && users[i].fields[2] == role) ++count;
    return count;
}

int PortalData::countRecords(const std::string &path)
{
    return static_cast<int>(readFile(path).size());
}
