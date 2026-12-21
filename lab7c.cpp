#include <iostream>
using namespace std;

class Distance {
private:
    int meters;

public:
    // Marked explicit to prevent implicit conversions
    explicit Distance(int m) {
        meters = m;
    }

    int getMeters() const {
        return meters;
    }
};

void displayDistance(Distance d) {
    cout << "Distance: " << d.getMeters() << " meters" << endl;
}

int main() {
    //  COMPILATION ERROR: Cannot implicitly convert 'int' to 'Distance'
    // GCC/Clang error: could not convert '100' from 'int' to 'Distance'
    // MSVC error: 'displayDistance': cannot convert argument 1 from 'int' to 'Distance'
    displayDistance(100); 

    return 0;
}
