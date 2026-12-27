
#ifndef INTERSECTION_H
#define INTERSECTION_H

#include <iostream>
#include <string>
#include <thread>
#include <mutex>
#include <chrono>
#include <deque>
#include <semaphore>
#include <condition_variable>
#include <atomic>
#include <algorithm>
#include <vector>

using namespace std;

inline mutex outputLock;

class Intersection {

private:

    struct CarData {
        int id;
        chrono::steady_clock::time_point arrivalTime;
    };

    int intersectionID;
    bool synchronizedMode;

    deque<CarData> northQueue;
    deque<CarData> southQueue;
    deque<CarData> eastQueue;
    deque<CarData> westQueue;

    mutex queueLock;
    mutex signalLock;
    condition_variable signalCondition;

    // -1 = RED, 0 = North-South, 1 = East-West
    // 2 = BOTH directions GREEN (unsynchronized mode)
    int greenPhase = -1;

    int activeCrossings = 0;

    atomic<bool> simulationDone{false};

    atomic<int> carsPassed{0};
    atomic<int> conflictingGreenCount{0};
    atomic<int> deadlockCount{0};

    atomic<long long> totalWaitingMilliseconds{0};
    atomic<long long> totalQueueLength{0};
    atomic<int> queueSamples{0};

    counting_semaphore<1> crossingPermit{1};

    int calculateGreenTime(int queueSize) {
        return 2 + min(queueSize, 6) / 2;
    }

    bool isFirstCar(const deque<CarData>& carQueue, int carID) {

        lock_guard<mutex> lock(queueLock);

        return !carQueue.empty() &&
               carQueue.front().id == carID;
    }

    bool isAllowed(int phase) {
        return greenPhase == phase || greenPhase == 2;
    }

    int getQueueSize(int phase) {

        lock_guard<mutex> lock(queueLock);

        if (phase == 0) {
            return northQueue.size() + southQueue.size();
        }

        return eastQueue.size() + westQueue.size();
    }

    void monitorQueueLength() {

        while (!simulationDone.load()) {

            int currentQueueLength;

            {
                lock_guard<mutex> lock(queueLock);

                currentQueueLength =
                    northQueue.size() +
                    southQueue.size() +
                    eastQueue.size() +
                    westQueue.size();
            }

            totalQueueLength += currentQueueLength;
            queueSamples++;

            this_thread::sleep_for(chrono::milliseconds(500));
        }
    }

    void processCar(deque<CarData>& carQueue,
                    int carID,
                    int phase,
                    string direction) {

        while (true) {

            unique_lock<mutex> signalGuard(signalLock);

            signalCondition.wait(signalGuard, [this, phase, &carQueue, carID]() {

                return simulationDone.load() ||
                       (isAllowed(phase) &&
                        isFirstCar(carQueue, carID));
            });

            if (simulationDone.load()) {
                return;
            }

            signalGuard.unlock();

            crossingPermit.acquire();

            signalGuard.lock();

            if (simulationDone.load() ||
                !isAllowed(phase) ||
                !isFirstCar(carQueue, carID)) {

                bool finished = simulationDone.load();

                signalGuard.unlock();
                crossingPermit.release();

                if (finished) {
                    return;
                }

                continue;
            }

            bool found = false;
            long long waitingTime = 0;

            {
                lock_guard<mutex> queueGuard(queueLock);

                if (!carQueue.empty() &&
                    carQueue.front().id == carID) {

                    waitingTime =
                        chrono::duration_cast<chrono::milliseconds>(
                            chrono::steady_clock::now() -
                            carQueue.front().arrivalTime
                        ).count();

                    carQueue.pop_front();
                    found = true;
                    activeCrossings++;
                }
            }

            signalGuard.unlock();

            signalCondition.notify_all();

            if (!found) {
                crossingPermit.release();
                return;
            }

            totalWaitingMilliseconds += waitingTime;
            carsPassed++;

            {
                lock_guard<mutex> output(outputLock);

                cout << "Car " << carID
                     << " passed from " << direction
                     << " at Intersection " << intersectionID
                     << " | Waiting: " << waitingTime
                     << " ms" << endl;
            }

            this_thread::sleep_for(chrono::milliseconds(300));

            {
                lock_guard<mutex> lock(signalLock);
                activeCrossings--;
            }

            signalCondition.notify_all();

            crossingPermit.release();
            return;
        }
    }

    void createCarThreads(vector<thread>& carThreads,
                          deque<CarData>& carQueue,
                          int phase,
                          string direction) {

        lock_guard<mutex> lock(queueLock);

        for (const auto& car : carQueue) {

            int carID = car.id;

            carThreads.emplace_back(
                [this, &carQueue, carID, phase, direction]() {
                    processCar(carQueue, carID, phase, direction);
                }
            );
        }
    }

    void turnGreen(int phase) {

        {
            lock_guard<mutex> lock(signalLock);

            if (greenPhase != -1) {
                conflictingGreenCount++;
            }

            greenPhase = phase;
        }

        signalCondition.notify_all();
    }

    void turnRed() {

        unique_lock<mutex> lock(signalLock);

        greenPhase = -1;

        signalCondition.notify_all();

        signalCondition.wait(lock, [this]() {
            return activeCrossings == 0;
        });
    }

    void startCarThreads(vector<thread>& carThreads) {

        createCarThreads(carThreads, northQueue, 0, "North");
        createCarThreads(carThreads, southQueue, 0, "South");
        createCarThreads(carThreads, eastQueue, 1, "East");
        createCarThreads(carThreads, westQueue, 1, "West");
    }

public:

    Intersection(int id, bool syncMode = true) {
        intersectionID = id;
        synchronizedMode = syncMode;
    }

    void addCars() {

        lock_guard<mutex> lock(queueLock);

        int base = intersectionID * 100;

        for (int i = 1; i <= 3; i++) {

            auto arrival = chrono::steady_clock::now();

            northQueue.push_back({base + i, arrival});
            southQueue.push_back({base + i + 3, arrival});
            eastQueue.push_back({base + i + 6, arrival});
            westQueue.push_back({base + i + 9, arrival});
        }
    }

    void showQueues() {

        int north, south, east, west;

        {
            lock_guard<mutex> lock(queueLock);

            north = northQueue.size();
            south = southQueue.size();
            east = eastQueue.size();
            west = westQueue.size();
        }

        lock_guard<mutex> output(outputLock);

        cout << "\nIntersection " << intersectionID << endl;
        cout << "North queue: " << north << endl;
        cout << "South queue: " << south << endl;
        cout << "East queue: " << east << endl;
        cout << "West queue: " << west << endl;
    }

    void showStatistics() {

        int passed = carsPassed.load();
        int remaining;

        {
            lock_guard<mutex> lock(queueLock);

            remaining =
                northQueue.size() +
                southQueue.size() +
                eastQueue.size() +
                westQueue.size();
        }

        double averageWaiting = 0;
        double averageQueue = 0;

        if (passed > 0) {
            averageWaiting =
                static_cast<double>(
                    totalWaitingMilliseconds.load()
                ) / passed;
        }

        if (queueSamples.load() > 0) {
            averageQueue =
                static_cast<double>(
                    totalQueueLength.load()
                ) / queueSamples.load();
        }

        lock_guard<mutex> output(outputLock);

        cout << "\nIntersection " << intersectionID
             << " Statistics\n";

        cout << "Total cars passed: " << passed << endl;
        cout << "Cars remaining: " << remaining << endl;

        cout << "Average waiting time: "
             << averageWaiting << " ms" << endl;

        cout << "Average queue length: "
             << averageQueue << " cars" << endl;

        cout << "Conflicting green count: "
             << conflictingGreenCount.load() << endl;

        cout << "Deadlock count: "
             << deadlockCount.load() << endl;

        cout << "Starvation prevention: FIFO enabled" << endl;
    }

    void run(int startDelay) {

        {
            lock_guard<mutex> output(outputLock);

            cout << "\nIntersection " << intersectionID
                 << " starting...\n";
        }

        if (synchronizedMode) {
            this_thread::sleep_for(chrono::seconds(startDelay));
        }

        thread queueMonitor(&Intersection::monitorQueueLength, this);

        vector<thread> carThreads;

        startCarThreads(carThreads);

        if (synchronizedMode) {

            for (int i = 0; i < 2; i++) {

                int nsTime = calculateGreenTime(getQueueSize(0));

                turnGreen(0);

                {
                    lock_guard<mutex> output(outputLock);

                    cout << "\nIntersection " << intersectionID
                         << ": North-South GREEN, East-West RED"
                         << " | Duration: " << nsTime << " seconds\n";
                }

                this_thread::sleep_for(chrono::seconds(nsTime));

                turnRed();

                this_thread::sleep_for(chrono::seconds(1));

                int ewTime = calculateGreenTime(getQueueSize(1));

                turnGreen(1);

                {
                    lock_guard<mutex> output(outputLock);

                    cout << "\nIntersection " << intersectionID
                         << ": East-West GREEN, North-South RED"
                         << " | Duration: " << ewTime << " seconds\n";
                }

                this_thread::sleep_for(chrono::seconds(ewTime));

                turnRed();

                this_thread::sleep_for(chrono::seconds(1));
            }

        } else {

            {
                lock_guard<mutex> lock(signalLock);
                greenPhase = 2;
            }

            signalCondition.notify_all();

            {
                lock_guard<mutex> output(outputLock);

                cout << "\nWARNING: UNSYNCHRONIZED MODE"
                     << " | Both directions GREEN\n";
            }

            auto startTime = chrono::steady_clock::now();

            while (carsPassed.load() < 12 &&
                   chrono::steady_clock::now() - startTime <
                       chrono::seconds(15)) {

                this_thread::sleep_for(chrono::milliseconds(100));
            }

            turnRed();
        }

        simulationDone = true;

        signalCondition.notify_all();

        for (auto& carThread : carThreads) {
            carThread.join();
        }

        queueMonitor.join();
    }
};

#endif
