
#ifndef CAR_H
#define CAR_H

#include <iostream>
#include <string>
#include "intersection.h"

using namespace std;

class Car {

private:
    int carID;
    string direction;
    int phase;
    Intersection& intersection;

public:

    Car(int id, Intersection& inter, string dir, int p)
        : carID(id), direction(dir), phase(p), intersection(inter) {
    }

    void run() {

        {
            lock_guard<mutex> output(outputLock);

            cout << "Car " << carID
                 << " is waiting from " << direction
                 << " at the intersection." << endl;
        }

        intersection.allowCarToPass(carID, direction, phase);
    }
};

#endif
