#include<iostream>
using namespace std;

class A
{
    public:
    A()
    {
        cout<<"A Constructor"<<endl;
    }
    ~A()
    {
        cout<<"\nDestructor"<<endl;
    }
};

int main ()
{
    A a;
    A *a1 = new A;
    delete a1;
    return 0;
}