
# Traffic Signal Synchronization Using Operating System Concepts

## Project Description

This project is a multithreaded traffic signal simulation developed in C++.

It simulates four road intersections with North, South, East, and West directions. The system controls traffic signals, manages vehicle queues, and collects traffic statistics.

The project demonstrates Operating System concepts such as multithreading, mutexes, semaphores, condition variables, and process synchronization.

## Main Features

- Four traffic intersections.
- Individual threads for traffic controllers.
- Individual threads for cars.
- North-South and East-West traffic signal phases.
- Dynamic green signal duration based on queue length.
- Green-wave coordination using staggered controller start times.
- FIFO scheduling for vehicles.
- Synchronized and unsynchronized simulation modes.
- Average waiting time calculation.
- Average queue length calculation.
- Total cars passed and remaining cars.
- Conflicting green and deadlock counters.

## Operating System Concepts Used

### 1. Multithreading
Each intersection controller and each vehicle operates using separate threads.

### 2. Mutex
Mutex locks protect shared data and prevent multiple threads from modifying it simultaneously.

### 3. Semaphore
A semaphore controls access to the crossing area.

### 4. Condition Variable
Condition variables allow car threads to wait until their traffic signal permits crossing.

### 5. Deadlock
The project displays a deadlock counter. The current implementation does not include a full deadlock detection mechanism.

### 6. Starvation Prevention
FIFO scheduling allows vehicles to be processed in their arrival order within each direction.

### 7. Process Synchronization
Traffic signal phases coordinate vehicle movement and prevent simultaneous North-South and East-West green signals in synchronized mode.

## Technologies Used

- C++
- C++20
- Operating System Concepts
- POSIX Threads
- GitHub Codespaces

## How to Compile

Run the following command in the terminal:

```bash
g++ -std=c++20 -pthread main.cpp -o traffic
```

## How to Run

```bash
./traffic
```

## Simulation Modes

### Synchronized Mode
Traffic signals operate in controlled North-South and East-West phases.

### Unsynchronized Mode
Both directions receive green signals together to demonstrate an uncontrolled signal configuration.

## Statistics

The simulation displays:

- Total cars passed.
- Cars remaining.
- Average waiting time.
- Average queue length.
- Conflicting green count.
- Deadlock count.
- FIFO scheduling status.

## Project Objective

The main objective is to demonstrate how Operating System synchronization techniques can manage multiple threads and shared resources in a traffic signal simulation.

## Developed By

Zainab Bibi

BS Artificial Intelligence

