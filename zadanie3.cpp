#include <iostream>
#include <thread>
#include <mutex>
#include <vector>
#include <chrono>
#include <cstdlib>
#include <ctime>

class Banker {
private:
    int processes;
    int resources;
    int* available;
    int** max;
    int** allocation;
    int** need;
    std::mutex mtx;
    std::condition_variable cv;
    
    bool isSafe() {
        int* work = new int[resources];
        bool* finish = new bool[processes];
        
        for (int i = 0; i < resources; i++) work[i] = available[i];
        for (int i = 0; i < processes; i++) finish[i] = false;
        
        int count = 0;
        bool found;
        
        while (count < processes) {
            found = false;
            
            for (int p = 0; p < processes; p++) {
                if (!finish[p]) {
                    bool can = true;
                    
                    for (int r = 0; r < resources; r++) {
                        if (need[p][r] > work[r]) {
                            can = false;
                            break;
                        }
                    }
                    
                    if (can) {
                        for (int r = 0; r < resources; r++) {
                            work[r] += allocation[p][r];
                        }
                        
                        finish[p] = true;
                        found = true;
                        count++;
                    }
                }
            }
            
            if (!found) {
                delete[] work;
                delete[] finish;
                return false;
            }
        }
        
        delete[] work;
        delete[] finish;
        return true;
    }
    
public:
    Banker(int p, int r, int* avail) : processes(p), resources(r) {
        available = new int[resources];
        for (int i = 0; i < resources; i++) available[i] = avail[i];
        
        max = new int*[processes];
        allocation = new int*[processes];
        need = new int*[processes];
        
        for (int i = 0; i < processes; i++) {
            max[i] = new int[resources];
            allocation[i] = new int[resources];
            need[i] = new int[resources];
            
            for (int j = 0; j < resources; j++) {
                max[i][j] = rand() % (avail[j] / 3 + 1) + 1;
                allocation[i][j] = 0;
                need[i][j] = max[i][j];
            }
        }
        
        std::cout << "Initial state:\n";
        print();
        
        if (isSafe()) {
            std::cout << "System is in safe state\n";
        } else {
            std::cout << "WARNING: System is in unsafe state!\n";
        }
    }
    
    ~Banker() {
        delete[] available;
        for (int i = 0; i < processes; i++) {
            delete[] max[i];
            delete[] allocation[i];
            delete[] need[i];
        }
        delete[] max;
        delete[] allocation;
        delete[] need;
    }
    
    bool request(int pid, int* req) {
        std::unique_lock<std::mutex> lock(mtx);
        
        std::cout << "\nProcess " << pid << " requests: ";
        for (int i = 0; i < resources; i++) std::cout << req[i] << " ";
        
        for (int i = 0; i < resources; i++) {
            if (req[i] > need[pid][i]) {
                std::cout << " - Denied (exceeds need)\n";
                return false;
            }
            
            if (req[i] > available[i]) {
                std::cout << " - Denied (not enough resources)\n";
                return false;
            }
        }
        
        for (int i = 0; i < resources; i++) {
            available[i] -= req[i];
            allocation[pid][i] += req[i];
            need[pid][i] -= req[i];
        }
        
        if (isSafe()) {
            std::cout << " - Granted\n";
            
            bool finished = true;
            for (int i = 0; i < resources; i++) {
                if (need[pid][i] > 0) {
                    finished = false;
                    break;
                }
            }
            
            if (finished) {
                std::cout << "Process " << pid << " finished, releasing resources\n";
                release(pid);
            }
            
            cv.notify_all();
            return true;
        } else {
            for (int i = 0; i < resources; i++) {
                available[i] += req[i];
                allocation[pid][i] -= req[i];
                need[pid][i] += req[i];
            }
            
            std::cout << " - Denied (unsafe state)\n";
            cv.notify_all();
            return false;
        }
    }
    
    void release(int pid) {
        std::lock_guard<std::mutex> lock(mtx);
        
        for (int i = 0; i < resources; i++) {
            available[i] += allocation[pid][i];
            allocation[pid][i] = 0;
            need[pid][i] = max[pid][i];
        }
        
        std::cout << "Process " << pid << " released all resources\n";
        cv.notify_all();
    }
    
    void print() {
        std::cout << "\nAvailable resources: ";
        for (int i = 0; i < resources; i++) std::cout << available[i] << " ";
        
        std::cout << "\n\nMax matrix:\n";
        for (int i = 0; i < processes; i++) {
            std::cout << "P" << i << ": ";
            for (int j = 0; j < resources; j++) std::cout << max[i][j] << " ";
            std::cout << "\n";
        }
        
        std::cout << "\nAllocation matrix:\n";
        for (int i = 0; i < processes; i++) {
            std::cout << "P" << i << ": ";
            for (int j = 0; j < resources; j++) std::cout << allocation[i][j] << " ";
            std::cout << "\n";
        }
        
        std::cout << "\nNeed matrix:\n";
        for (int i = 0; i < processes; i++) {
            std::cout << "P" << i << ": ";
            for (int j = 0; j < resources; j++) std::cout << need[i][j] << " ";
            std::cout << "\n";
        }
        std::cout << std::endl;
    }
};

void process_worker(int pid, Banker& banker, int resources, int attempts) {
    int* request = new int[resources];
    
    for (int i = 0; i < attempts; i++) {
        for (int j = 0; j < resources; j++) {
            request[j] = rand() % 3;
        }
        
        if (banker.request(pid, request)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(rand() % 200 + 50));
            
            if (rand() % 100 < 30) {
                banker.release(pid);
            }
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(rand() % 100 + 20));
        }
    }
    
    banker.release(pid);
    delete[] request;
}

int main() {
    srand(time(nullptr));
    
    int processes, resources;
    std::cout << "=== BANKER'S ALGORITHM ===\n\n";
    
    std::cout << "Enter number of processes (3-10): ";
    std::cin >> processes;
    
    std::cout << "Enter number of resource types (2-5): ";
    std::cin >> resources;
    
    int* available = new int[resources];
    std::cout << "\nEnter available resources for each type:\n";
    for (int i = 0; i < resources; i++) {
        std::cout << "Resource " << i << ": ";
        std::cin >> available[i];
    }
    
    Banker banker(processes, resources, available);
    
    int attempts;
    std::cout << "\nEnter number of attempts per process (3-10): ";
    std::cin >> attempts;
    
    std::vector<std::thread> threads;
    for (int i = 0; i < processes; i++) {
        threads.emplace_back(process_worker, i, std::ref(banker), resources, attempts);
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    std::cout << "\n=== FINAL STATE ===\n";
    banker.print();
    
    delete[] available;
    return 0;
}