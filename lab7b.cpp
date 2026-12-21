#include <iostream>
using namespace std;

class Distance {
private:
    int meters;

public:
    // Single-argument constructor (NOT marked explicit)
    Distance(int m) {
        meters = m;
    }

    int getMeters() const {
        return meters;
    }
};

// Function expecting a Distance object
void displayDistance(Distance d) {
    cout << "Distance: " << d.getMeters() << " meters" << endl;
}

int main() {
    // 1. Standard object creation
    Distance d1(50);
    displayDistance(d1);

    // 2. Implicit conversion: passing an int directly where a Distance object is expected
    // The compiler automatically calls Distance(100) behind the scenes
    displayDistance(100);

    return 0;
}
