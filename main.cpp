
#include <iostream>
#include <thread>
#include "intersection.h"

using namespace std;

void runSimulation(bool synchronizedMode) {

    if (synchronizedMode) {
        cout << "\n====================================\n";
        cout << "     SYNCHRONIZED SIMULATION\n";
        cout << "====================================\n";
    } else {
        cout << "\n====================================\n";
        cout << "   UNSYNCHRONIZED SIMULATION\n";
        cout << "====================================\n";
    }

    Intersection i1(1, synchronizedMode);
    Intersection i2(2, synchronizedMode);
    Intersection i3(3, synchronizedMode);
    Intersection i4(4, synchronizedMode);

    i1.addCars();
    i2.addCars();
    i3.addCars();
    i4.addCars();

    thread t1(&Intersection::run, &i1, 0);
    thread t2(&Intersection::run, &i2, 1);
    thread t3(&Intersection::run, &i3, 2);
    thread t4(&Intersection::run, &i4, 3);

    t1.join();
    t2.join();
    t3.join();
    t4.join();

    cout << "\n========== SIMULATION STATISTICS ==========\n";

    i1.showStatistics();
    i2.showStatistics();
    i3.showStatistics();
    i4.showStatistics();
}

int main() {

    cout << "====================================\n";
    cout << " FOUR INTERSECTION TRAFFIC SIMULATION\n";
    cout << "====================================\n";

    runSimulation(true);

    runSimulation(false);

    cout << "\n====================================\n";
    cout << "       BOTH TESTS COMPLETED\n";
    cout << "====================================\n";

    return 0;
}
