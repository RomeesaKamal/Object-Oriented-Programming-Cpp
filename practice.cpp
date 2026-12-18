#include <iostream>
#include <memory> // Required for smart pointers
using namespace std;
class Demo
{
public:
    Demo()
    {
        cout << "Constructor: Object created\n";
    }
    void display()
    {
        cout << "Member function called\n";
    }
    ~Demo()
    {
        cout << "Destructor: Object destroyed\n";
    }
};
int main()
{
    cout << "Start of main()\n";

    unique_ptr<Demo> obj = make_unique<Demo>();
    obj->display();
    cout << "Inside the block\n";
    //   obj goes out of scope here
    // Destructor is automatically called
    // Dynamically allocated memory is released

    cout << "End of main()\n";
    return 0;
}