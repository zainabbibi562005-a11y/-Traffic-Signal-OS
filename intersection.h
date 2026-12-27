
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
#include <atomic>
#include <algorithm>

using namespace std;

inline mutex outputLock;

class Intersection {

private:

    struct CarData {
        int id;
        chrono::steady_clock::time_point arrivalTime;
    };

    int intersectionID;

    queue<CarData> northQueue;
    queue<CarData> southQueue;
    queue<CarData> eastQueue;
    queue<CarData> westQueue;

    mutex queueLock;
    mutex signalLock;
    condition_variable signalCondition;

    int greenPhase = -1;
    bool simulationDone = false;

    atomic<int> carsPassed{0};
    atomic<long long> totalWaitingMilliseconds{0};

    counting_semaphore<1> crossingPermit{1};

    int getNorthSouthQueueSize() {
        lock_guard<mutex> lock(queueLock);
        return northQueue.size() + southQueue.size();
    }

    int getEastWestQueueSize() {
        lock_guard<mutex> lock(queueLock);
        return eastQueue.size() + westQueue.size();
    }

    int calculateGreenTime(int queueSize) {
        return 2 + min(queueSize, 6) / 2;
    }

    void processCars(queue<CarData>& carQueue,
                     string direction, int phase) {

        while (true) {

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

            CarData car;
            bool carFound = false;

            {
                lock_guard<mutex> lock(queueLock);

                if (!carQueue.empty()) {
                    car = carQueue.front();
                    carQueue.pop();
                    carFound = true;
                }
            }

            if (carFound) {

                auto currentTime = chrono::steady_clock::now();

                auto waitingTime =
                    chrono::duration_cast<chrono::milliseconds>(
                        currentTime - car.arrivalTime
                    ).count();

                totalWaitingMilliseconds += waitingTime;
                carsPassed++;

                {
                    lock_guard<mutex> output(outputLock);

                    cout << "Car " << car.id
                         << " passed from " << direction
                         << " at Intersection " << intersectionID
                         << " | Waiting: " << waitingTime << " ms\n";
                }

                this_thread::sleep_for(chrono::milliseconds(300));
            }

            crossingPermit.release();
        }
    }

public:

    Intersection(int id) {
        intersectionID = id;
    }

    void addCars() {

        lock_guard<mutex> lock(queueLock);

        for (int i = 1; i <= 3; i++) {

            auto arrival = chrono::steady_clock::now();

            northQueue.push({i, arrival});
            southQueue.push({i + 3, arrival});
            eastQueue.push({i + 6, arrival});
            westQueue.push({i + 9, arrival});
        }
    }

    void showQueues() {

        lock_guard<mutex> lock(queueLock);
        lock_guard<mutex> output(outputLock);

        cout << "\nIntersection " << intersectionID << endl;
        cout << "North queue: " << northQueue.size() << endl;
        cout << "South queue: " << southQueue.size() << endl;
        cout << "East queue: " << eastQueue.size() << endl;
        cout << "West queue: " << westQueue.size() << endl;
    }

    void showStatistics() {

        lock_guard<mutex> output(outputLock);

        int passed = carsPassed.load();

        cout << "\nIntersection " << intersectionID
             << " Statistics\n";

        cout << "Total cars passed: " << passed << endl;

        lock_guard<mutex> lock(queueLock);

        int remaining =
            northQueue.size() + southQueue.size() +
            eastQueue.size() + westQueue.size();

        cout << "Cars remaining: " << remaining << endl;

        double averageWaiting = 0;

        if (passed > 0) {
            averageWaiting =
                static_cast<double>(totalWaitingMilliseconds.load()) / passed;
        }

        cout << "Average waiting time: "
             << averageWaiting << " ms\n";
    }

    void run(int startDelay) {

        {
            lock_guard<mutex> output(outputLock);

            cout << "\nIntersection " << intersectionID
                 << " | Green Wave offset: "
                 << startDelay << " seconds\n";
        }

        // Stagger the starting time of each intersection
        this_thread::sleep_for(chrono::seconds(startDelay));

        thread northWorker(&Intersection::processCars, this,
                           ref(northQueue), "North", 0);

        thread southWorker(&Intersection::processCars, this,
                           ref(southQueue), "South", 0);

        thread eastWorker(&Intersection::processCars, this,
                          ref(eastQueue), "East", 1);

        thread westWorker(&Intersection::processCars, this,
                          ref(westQueue), "West", 1);

        for (int i = 0; i < 2; i++) {

            int nsTime = calculateGreenTime(getNorthSouthQueueSize());

            {
                lock_guard<mutex> lock(signalLock);
                greenPhase = 0;
            }

            signalCondition.notify_all();

            {
                lock_guard<mutex> output(outputLock);
                cout << "\nIntersection " << intersectionID
                     << ": North-South GREEN, East-West RED"
                     << " | Duration: " << nsTime << " seconds\n";
            }

            this_thread::sleep_for(chrono::seconds(nsTime));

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

            int ewTime = calculateGreenTime(getEastWestQueueSize());

            {
                lock_guard<mutex> lock(signalLock);
                greenPhase = 1;
            }

            signalCondition.notify_all();

            {
                lock_guard<mutex> output(outputLock);
                cout << "Intersection " << intersectionID
                     << ": East-West GREEN, North-South RED"
                     << " | Duration: " << ewTime << " seconds\n";
            }

            this_thread::sleep_for(chrono::seconds(ewTime));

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
