
#ifndef INTERSECTION_H
#define INTERSECTION_H

#include <iostream>
#include <string>
#include <thread>
#include <mutex>
#include <chrono>
#include <queue>
#include <semaphore>
#include <condition_variable>

using namespace std;

inline mutex outputLock;

class Intersection {

private:

    int intersectionID;

    queue<int> northQueue;
    queue<int> southQueue;
    queue<int> eastQueue;
    queue<int> westQueue;

    mutex queueLock;
    mutex signalLock;

    condition_variable signalCondition;

    int greenPhase = -1;

    counting_semaphore<1> crossingPermit{1};

    // Wait until the required signal becomes GREEN
    void waitForGreen(int phase) {

        unique_lock<mutex> lock(signalLock);

        signalCondition.wait(lock, [this, phase]() {
            return greenPhase == phase;
        });
    }

    // Move one car from a queue
    void passCars(queue<int>& carQueue, string direction, int phase) {

        waitForGreen(phase);

        crossingPermit.acquire();

        int carID = -1;

        {
            lock_guard<mutex> lock(queueLock);

            if (!carQueue.empty()) {
                carID = carQueue.front();
                carQueue.pop();
            }
        }

        if (carID != -1) {

            {
                lock_guard<mutex> output(outputLock);

                cout << "Car " << carID
                     << " passed from " << direction
                     << " at Intersection " << intersectionID
                     << endl;
            }

            this_thread::sleep_for(chrono::milliseconds(500));
        }

        crossingPermit.release();
    }

public:

    // Constructor
    Intersection(int id) {
        intersectionID = id;
    }
    // Allow a car to pass only when its signal is GREEN
void allowCarToPass(int carID, string direction, int phase) {

    unique_lock<mutex> lock(signalLock);

    signalCondition.wait(lock, [this, phase]() {
        return greenPhase == phase;
    });

    crossingPermit.acquire();

    {
        lock_guard<mutex> output(outputLock);

        cout << "Car " << carID
             << " passed from " << direction
             << " at Intersection " << intersectionID
             << endl;
    }

    this_thread::sleep_for(chrono::milliseconds(500));

    crossingPermit.release();
}

    // Add cars to all four queues
    void addCars() {

        lock_guard<mutex> lock(queueLock);

        for (int i = 1; i <= 3; i++) {
            northQueue.push(i);
            southQueue.push(i);
            eastQueue.push(i);
            westQueue.push(i);
        }
    }

    // Display queue sizes
    void showQueues() {

        lock_guard<mutex> lock(queueLock);
        lock_guard<mutex> output(outputLock);

        cout << "\nIntersection " << intersectionID << endl;

        cout << "North queue: " << northQueue.size() << endl;
        cout << "South queue: " << southQueue.size() << endl;
        cout << "East queue: " << eastQueue.size() << endl;
        cout << "West queue: " << westQueue.size() << endl;
    }

    // Run traffic signal
    void run() {

        for (int i = 0; i < 2; i++) {

            // North-South GREEN
            {
                lock_guard<mutex> lock(signalLock);
                greenPhase = 0;
            }

            signalCondition.notify_all();

            {
                lock_guard<mutex> output(outputLock);

                cout << "\nIntersection " << intersectionID
                     << ": North-South GREEN, East-West RED\n";
            }

            passCars(northQueue, "North", 0);
            passCars(southQueue, "South", 0);

            this_thread::sleep_for(chrono::seconds(2));

            // North-South YELLOW
            {
                lock_guard<mutex> lock(signalLock);
                greenPhase = -1;
            }

            {
                lock_guard<mutex> output(outputLock);

                cout << "Intersection " << intersectionID
                     << ": North-South YELLOW\n";
            }

            this_thread::sleep_for(chrono::seconds(1));

            // East-West GREEN
            {
                lock_guard<mutex> lock(signalLock);
                greenPhase = 1;
            }

            signalCondition.notify_all();

            {
                lock_guard<mutex> output(outputLock);

                cout << "Intersection " << intersectionID
                     << ": East-West GREEN, North-South RED\n";
            }

            passCars(eastQueue, "East", 1);
            passCars(westQueue, "West", 1);

            this_thread::sleep_for(chrono::seconds(2));

            // East-West YELLOW
            {
                lock_guard<mutex> lock(signalLock);
                greenPhase = -1;
            }

            {
                lock_guard<mutex> output(outputLock);

                cout << "Intersection " << intersectionID
                     << ": East-West YELLOW\n";
            }

            this_thread::sleep_for(chrono::seconds(1));
        }
    }
};

#endif
