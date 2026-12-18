#include "User.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
using namespace std;

// users.txt line format: username|password|role|name|email|phone
const string User::USERS_FILE = "data/users.txt";

// Default Constructor
User::User()
{
    username = "";
    password = "";
    role = "";
    name = "";
    email = "";
    phone = "";
}

// Parameterized Constructor
User::User(string u, string p, string r, string n,
           string e, string ph)
{
    username = u;
    password = p;
    role = r;
    name = n;
    email = e;
    phone = ph;
}

// Login Authentication (in-memory check, kept for backward compatibility)
bool User::login(string u, string p)
{
    return (username == u && password == p);
}

string User::getRole() { return role; }
string User::getName() { return name; }
string User::getUsername() { return username; }
string User::getEmail() { return email; }
string User::getPhone() { return phone; }
void User::setPassword(string p) { password = p; }

// Display Profile
void User::openProfile()
{
    cout << "\n===== USER PROFILE =====" << endl;
    cout << "Name: " << name << endl;
    cout << "Username: " << username << endl;
    cout << "Email: " << email << endl;
    cout << "Phone: " << phone << endl;
    cout << "Role: " << role << endl;
}

// Update Profile (updates object + persists to file)
void User::updateProfile()
{
    cout << "\n===== UPDATE PROFILE =====" << endl;

    cout << "Enter new name: ";
    getline(cin >> ws, name);

    cout << "Enter new email: ";
    getline(cin, email);

    cout << "Enter new phone: ";
    getline(cin, phone);

    if (saveProfileUpdate(*this))
        cout << "\nProfile updated successfully and saved to file!" << endl;
    else
        cout << "\nProfile updated in session, but saving to file failed." << endl;
}

// =======================================================
//                  FILE HANDLING SECTION
// =======================================================

// Check whether a username already exists in data/users.txt
bool User::usernameExists(const string &uname)
{
    ifstream file(USERS_FILE);
    if (!file.is_open()) return false;

    string line;
    while (getline(file, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string u;
        getline(ss, u, '|');
        if (u == uname)
        {
            file.close();
            return true;
        }
    }
    file.close();
    return false;
}

// Read every line of users.txt and try to match username+password
bool User::authenticate(const string &uname, const string &pass, User &outUser)
{
    ifstream file(USERS_FILE);
    if (!file.is_open())
    {
        cout << "Error: could not open " << USERS_FILE << " (no users registered yet)." << endl;
        return false;
    }

    string line;
    while (getline(file, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string u, p, r, n, e, ph;
        getline(ss, u, '|');
        getline(ss, p, '|');
        getline(ss, r, '|');
        getline(ss, n, '|');
        getline(ss, e, '|');
        getline(ss, ph, '|');

        if (u == uname && p == pass)
        {
            outUser = User(u, p, r, n, e, ph);
            file.close();
            return true;
        }
    }
    file.close();
    return false;
}

// Append a brand-new user record to users.txt
bool User::registerUser(const User &u)
{
    ofstream file(USERS_FILE, ios::app);
    if (!file.is_open())
    {
        cout << "Error: could not open " << USERS_FILE << " for writing." << endl;
        return false;
    }

    file << u.username << "|" << u.password << "|" << u.role << "|"
         << u.name << "|" << u.email << "|" << u.phone << "\n";
    file.close();
    return true;
}

// Rewrite users.txt with one record updated (used by updateProfile / password reset)
bool User::saveProfileUpdate(const User &updated)
{
    ifstream inFile(USERS_FILE);
    if (!inFile.is_open()) return false;

    vector<string> lines;
    string line;
    bool found = false;

    while (getline(inFile, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string u;
        getline(ss, u, '|');

        if (u == updated.username)
        {
            stringstream newLine;
            newLine << updated.username << "|" << updated.password << "|" << updated.role << "|"
                    << updated.name << "|" << updated.email << "|" << updated.phone;
            lines.push_back(newLine.str());
            found = true;
        }
        else
        {
            lines.push_back(line);
        }
    }
    inFile.close();

    if (!found) return false;

    ofstream outFile(USERS_FILE, ios::trunc);
    if (!outFile.is_open()) return false;

    for (size_t i = 0; i < lines.size(); i++)
        outFile << lines[i] << "\n";

    outFile.close();
    return true;
}

// Print every user, optionally filtered by role ("student", "teacher", "admin")
void User::listAllUsers(const string &filterRole)
{
    ifstream file(USERS_FILE);
    if (!file.is_open())
    {
        cout << "No users found." << endl;
        return;
    }

    cout << "\n--------------------------------------------------------------\n";
    cout << "Username        Role        Name                 Email\n";
    cout << "--------------------------------------------------------------\n";

    string line;
    bool any = false;
    while (getline(file, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string u, p, r, n, e, ph;
        getline(ss, u, '|');
        getline(ss, p, '|');
        getline(ss, r, '|');
        getline(ss, n, '|');
        getline(ss, e, '|');
        getline(ss, ph, '|');

        if (!filterRole.empty() && r != filterRole) continue;

        any = true;
        cout.width(16); cout << left << u;
        cout.width(12); cout << left << r;
        cout.width(21); cout << left << n;
        cout << e << endl;
    }
    file.close();

    if (!any) cout << "(no matching records)" << endl;
    cout << "--------------------------------------------------------------\n";
}
