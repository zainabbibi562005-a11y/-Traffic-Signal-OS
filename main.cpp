
#include <iostream>
#include <thread>
#include "intersection.h"

using namespace std;

int main() {

    cout << "====================================\n";
    cout << " FOUR INTERSECTION TRAFFIC SIMULATION\n";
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

    cout << "\nSTARTING GREEN WAVE COORDINATION\n";

    thread t1(&Intersection::run, &i1, 0);
    thread t2(&Intersection::run, &i2, 1);
    thread t3(&Intersection::run, &i3, 2);
    thread t4(&Intersection::run, &i4, 3);

    t1.join();
    t2.join();
    t3.join();
    t4.join();

    cout << "\n========== FINAL STATISTICS ==========\n";

    i1.showStatistics();
    i2.showStatistics();
    i3.showStatistics();
    i4.showStatistics();

    cout << "\nSIMULATION COMPLETED\n";

    return 0;
}
