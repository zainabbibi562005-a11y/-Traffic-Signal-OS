
#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
using namespace std;

mutex roadLock;
condition_variable trafficCondition;

int greenPhase = -1;
int activeCars = 0;
int totalPassed = 0;
bool stopSimulation = false;

void car(string direction, int phase) {

    for (int i = 1; i <= 3; i++) {

        unique_lock<mutex> lock(roadLock);

        trafficCondition.wait(lock, [&] {
            return greenPhase == phase || stopSimulation;
        });

        if (stopSimulation) {
            break;
        }

        activeCars++;

        cout << direction << " car " << i
             << " is crossing.\n";

        lock.unlock();

        this_thread::sleep_for(chrono::milliseconds(500));

        lock.lock();

        activeCars--;
        totalPassed++;

        cout << direction << " car " << i
             << " has passed.\n";

        trafficCondition.notify_all();
    }
}

void trafficController() {

    for (int round = 1; round <= 2; round++) {

        // Phase 1: North and South GREEN
        {
            lock_guard<mutex> lock(roadLock);
            greenPhase = 1;

            cout << "\nNORTH-SOUTH: GREEN\n";
            cout << "EAST-WEST: RED\n";
        }

        trafficCondition.notify_all();

        this_thread::sleep_for(chrono::seconds(3));

        // Change to yellow
        {
            lock_guard<mutex> lock(roadLock);
            greenPhase = -1;

            cout << "\nNORTH-SOUTH: YELLOW\n";
        }

        trafficCondition.notify_all();

        {
            unique_lock<mutex> lock(roadLock);
            trafficCondition.wait(lock, [] {
                return activeCars == 0;
            });
        }

        // Phase 2: East and West GREEN
        {
            lock_guard<mutex> lock(roadLock);
            greenPhase = 2;

            cout << "\nEAST-WEST: GREEN\n";
            cout << "NORTH-SOUTH: RED\n";
        }

        trafficCondition.notify_all();

        this_thread::sleep_for(chrono::seconds(3));

        // Change to yellow
        {
            lock_guard<mutex> lock(roadLock);
            greenPhase = -1;

            cout << "\nEAST-WEST: YELLOW\n";
        }

        trafficCondition.notify_all();

        {
            unique_lock<mutex> lock(roadLock);
            trafficCondition.wait(lock, [] {
                return activeCars == 0;
            });
        }
    }

    {
        lock_guard<mutex> lock(roadLock);
        stopSimulation = true;
    }

    trafficCondition.notify_all();
}

int main() {

    cout << "================================\n";
    cout << "  TRAFFIC SIGNAL SIMULATION\n";
    cout << "================================\n";

    thread north(car, "North", 1);S
    thread south(car, "South", 1);
    thread east(car, "East", 2);
    thread west(car, "West", 2);

    thread controller(trafficController);

    north.join();
    south.join();
    east.join();
    west.join();

    controller.join();

    cout << "\n================================\n";
    cout << "SIMULATION RESULTS\n";
    cout << "Total Cars Passed: " << totalPassed << endl;
    cout << "================================\n";

    return 0;
}
