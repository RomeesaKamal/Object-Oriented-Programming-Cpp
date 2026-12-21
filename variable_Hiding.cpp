#include <iostream>
using namespace std;

// class Base {
// public:
//     int x = 10;
// };

// class Derived : public Base {
// public:
//     int x = 20;
// };

// int main() {
//     Derived obj;
//     cout << obj.x << endl;          // Accessing Derived's x

//     // cout << obj.x << endl;
//     // cout << obj.Base::x << endl;

//     return 0;
// }

class Base {
public:
    virtual void display() {
        cout << "Base class";
    }
};

class Derived : public Base {
public:
    void display() override {
        cout << "Derived class";
    }
};

int main() {
    Derived d;

    Base obj = d;  // Object slicing
    obj.display();

    Base* ptr = &d;
    ptr->display();

    return 0;
}