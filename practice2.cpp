#include <iostream>
using namespace std;
class Engine
{
private:
    int horsePower;

public:
    Engine(int hp) : horsePower(hp) {}
    // Declare Car as a friend class
    friend class Car;
};

class Car
{
private:
    Engine engine;
    // Car *has* an Engine

public:
    // Car constructor initializes Engine
    Car(int hp) : engine(hp) {}

    void showEnginePower() const
    {
        cout << "Engine Horse Power: " << engine.horsePower << endl;
    }
};

int main()
{
    Car c(200);          // Car with a 200 HP Engine
    c.showEnginePower(); // Directly accesses Engine’s private data
    return 0;
}