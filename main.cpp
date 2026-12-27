
#include <iostream>
#include <thread>
#include "intersection.h"

using namespace std;

int main() {

    cout << "====================================\n";
    cout << "   FOUR INTERSECTION SIMULATION\n";
    cout << "====================================\n";

    Intersection i1(1);
    Intersection i2(2);
    Intersection i3(3);
    Intersection i4(4);

    i1.addCars();
    i2.addCars();
    i3.addCars();
    i4.addCars();

    cout << "\nINITIAL VEHICLE QUEUES\n";

    i1.showQueues();
    i2.showQueues();
    i3.showQueues();
    i4.showQueues();

    thread t1(&Intersection::run, &i1);
    thread t2(&Intersection::run, &i2);
    thread t3(&Intersection::run, &i3);
    thread t4(&Intersection::run, &i4);

    t1.join();
    t2.join();
    t3.join();
    t4.join();

    cout << "\n========== FINAL STATISTICS ==========\n";

    i1.showStatistics();
    i2.showStatistics();
    i3.showStatistics();
    i4.showStatistics();

    cout << "\n====================================\n";
    cout << "       SIMULATION COMPLETED\n";
    cout << "====================================\n";

    return 0;
}