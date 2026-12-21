#include <iostream>
using namespace std;

// Base class
class GrandParent
{
public:
    GrandParent()
    {
        cout << "Grand Parent class constructor" << endl;
    }
    ~GrandParent()
    {
        cout << "Grand Parent class destructor" << endl;
    }
    void display()
    {
        cout << "I am user define function" << endl;
    }
};

// Derived from base class GrandParent

class Parent : protected GrandParent
{
public:
    int x;
    Parent()
    {
        cout << "Parent class constructor" << endl;
    }
    ~Parent()
    {
        cout << "Parent class destructor" << endl;
    }
    Parent(int x)
    {
        cout << "Parent class parameterized constructor" << endl;
    }
    void show1()
    {
        display();
    }
};

// Derived from base class Parent

class Child : public Parent
{
public:
    Child()
    {
        cout << "Child class constructor" << endl;
    }
    ~Child()
    {
        cout << "Child class destructor" << endl;
    }
    void show()
    {
        Parent p(3);
        show1();
    }
};

int main()
{
    Child c; // Object of child class
    // whenever object of child class is created, constructor of grandparent and parent class will be called automatically.
    // the order of execution of code is:
    // first GrandParent class constructor will be called, then Parent class constructor will be called and finally Child class constructor will be called.
    // and destructor is opposite of constructor, first Child class destructor will be called, then Parent class destructor will be called and finally GrandParent class destructor will be called.
    // and when you create a function and create an object of parent class in that function, then the constructor of GrandParent class will be called and the constructor of Parent class will be called.
    // after the execution of that function, destructor of grandparent class will be called automatically and then parent class destructor will be called.
    c.show();
    return 0;
}
