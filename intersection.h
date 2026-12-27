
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
#include <functional>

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
    bool simulationDone = false;

    counting_semaphore<1> crossingPermit{1};

    // Process cars from one direction
    void processCars(queue<int>& carQueue, string direction, int phase) {

        while (true) {

            int carID = -1;

            {
                unique_lock<mutex> lock(signalLock);

                signalCondition.wait(lock, [this, phase, &carQueue]() {

                    lock_guard<mutex> queueGuard(queueLock);

                    return simulationDone ||
                           (greenPhase == phase && !carQueue.empty());
                });

                if (simulationDone) {
                    return;
                }
            }

            crossingPermit.acquire();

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

                this_thread::sleep_for(chrono::milliseconds(300));
            }

            crossingPermit.release();
        }
    }

public:

    // Constructor
    Intersection(int id) {
        intersectionID = id;
    }

    // Add cars to queues
    void addCars() {

        lock_guard<mutex> lock(queueLock);

        for (int i = 1; i <= 3; i++) {
            northQueue.push(i);
            southQueue.push(i + 3);
            eastQueue.push(i + 6);
            westQueue.push(i + 9);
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

        thread northWorker(&Intersection::processCars, this,
                           ref(northQueue), "North", 0);

        thread southWorker(&Intersection::processCars, this,
                           ref(southQueue), "South", 0);

        thread eastWorker(&Intersection::processCars, this,
                          ref(eastQueue), "East", 1);

        thread westWorker(&Intersection::processCars, this,
                          ref(westQueue), "West", 1);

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

            this_thread::sleep_for(chrono::seconds(2));

            // North-South YELLOW
            {
                lock_guard<mutex> lock(signalLock);
                greenPhase = -1;
            }

            signalCondition.notify_all();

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

            this_thread::sleep_for(chrono::seconds(2));

            // East-West YELLOW
            {
                lock_guard<mutex> lock(signalLock);
                greenPhase = -1;
            }

            signalCondition.notify_all();

            {
                lock_guard<mutex> output(outputLock);
                cout << "Intersection " << intersectionID
                     << ": East-West YELLOW\n";
            }

            this_thread::sleep_for(chrono::seconds(1));
        }

        // Stop worker threads
        {
            lock_guard<mutex> lock(signalLock);
            simulationDone = true;
        }

        signalCondition.notify_all();

        northWorker.join();
        southWorker.join();
        eastWorker.join();
        westWorker.join();
    }
};

#endif
