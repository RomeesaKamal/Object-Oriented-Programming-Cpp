#ifndef PORTALDATA_H
#define PORTALDATA_H

#include "User.h"
#include <string>
#include <vector>

struct PortalRecord {
    std::vector<std::string> fields;
};

class PortalData {
public:
    static bool initialize(std::string *error = 0);
    static bool authenticate(const std::string &username, const std::string &password, User &user);
    static bool registerAccount(User user, std::string *error = 0);
    static std::vector<PortalRecord> readFile(const std::string &path);
    static int countByRole(const std::string &role);
    static int countRecords(const std::string &path);
};

#endif
