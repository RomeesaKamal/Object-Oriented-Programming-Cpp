#include <iostream>
using namespace std;

// class Test
// {
// public:
//     Test()
//     {
//         cout << "A";
//     }

//     ~Test()
//     {
//         cout << "B";
//     }
// };

// int main()
// {
//     Test t;
//     cout << "C";
// }

// class Demo {
// public:
//     static int count;

//     Demo() {
//         count++;
//     }
// };

// int Demo::count = 0;

// int main() {
//     Demo a, b, c;
//     cout << Demo::count;
// }



// int main()
// {
//     int x = 5;

//     for (int i = 1; i <= 3; i++)
//     {
//         x = x + i;
//         cout << x << " ";
//     }

//     return 0;
// }



// int main() {
//     int n= 123;
//     int sum=0;
//     for(int i=n; i>0; i=i/10) {
//         int digit = i%10;
//         sum += digit*digit*digit;
//     }
//     cout << sum;

//     return 0;
// }



int main() {
    int n;
    cout << "Enter a number: ";
    cin >> n;

    // Outer loop: check every number from 2 up to n
    for (int num = 2; num <= n; num++) {
        bool isPrime = true;

        // Inner loop: check if 'num' has any divisors
        for (int i = 2; i * i <= num; i++) {
            if (num % i == 0) {
                isPrime = false;
                break; // Not prime, stop checking
            }
        }

        // If no divisors were found, print the prime number
        if (isPrime) {
            cout << num << " ";
        }
    }

    cout << endl;
    return 0;
}
