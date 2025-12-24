#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <cstdlib>
#include <ctime>
#include <chrono>
#include <algorithm>

class ISyncPrimitive {
public:
    virtual void lock() = 0;
    virtual void unlock() = 0;
    virtual ~ISyncPrimitive() = default;
};

std::mutex g_cout_mutex;
const int ASCII_MIN = 33;
const int ASCII_MAX = 126;

void safe_print(const std::string& message) {
    std::lock_guard<std::mutex> lock(g_cout_mutex);
    std::cout << message;
}

void thread_work(int thread_id, int iterations, ISyncPrimitive& sync_primitive) {
    for (int i = 0; i < iterations; ++i) {
        char random_char = ASCII_MIN + rand() % (ASCII_MAX - ASCII_MIN + 1);
        
        sync_primitive.lock();
        safe_print("Поток " + std::to_string(thread_id) + 
                   ": " + random_char + 
                   " (итерация " + std::to_string(i + 1) + ")\n");
        
        sync_primitive.unlock();
        
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

class MutexWrapper : public ISyncPrimitive {
private:
    std::mutex mtx;
public:
    void lock() override { mtx.lock(); }
    void unlock() override { mtx.unlock(); }
};

class Semaphore : public ISyncPrimitive {
private:
    int count = 1;
    std::mutex mtx;
    std::condition_variable cv;
public:
    Semaphore(int initial = 1) : count(initial) {}
    void lock() override {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [this]{ return count > 0; });
        count--;
    }
    void unlock() override {
        std::lock_guard<std::mutex> lock(mtx);
        count++;
        cv.notify_one();
    }
};

class Barrier : public ISyncPrimitive {
private:
    std::mutex mtx;
    std::condition_variable cv;
    int waiting_count = 0;
    int total_threads;
    int generation = 0;
public:
    Barrier(int threads) : total_threads(threads) {}
    void lock() override {
        std::unique_lock<std::mutex> lock(mtx);
        int gen = generation;
        if (++waiting_count == total_threads) {
            waiting_count = 0;
            generation++;
            cv.notify_all();
        } else {
            cv.wait(lock, [this, gen]{ return gen != generation; });
        }
    }
    void unlock() override {}
};

class SpinLock : public ISyncPrimitive {
private:
    std::atomic_flag flag = ATOMIC_FLAG_INIT;
public:
    void lock() override {
        while (flag.test_and_set(std::memory_order_acquire)) {}
    }
    void unlock() override {
        flag.clear(std::memory_order_release);
    }
};

class Monitor : public ISyncPrimitive {
private:
    std::mutex mtx;
    std::condition_variable cv;
    bool busy = false;
public:
    void lock() override {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [this]{ return !busy; });
        busy = true;
    }
    void unlock() override {
        std::lock_guard<std::mutex> lock(mtx);
        busy = false;
        cv.notify_one();
    }
};

class SpinWait : public ISyncPrimitive {
private:
    std::atomic<bool> locked{false};
public:
    void lock() override {
        bool expected = false;
        while (!locked.compare_exchange_weak(expected, true, 
                                            std::memory_order_acquire,
                                            std::memory_order_relaxed)) {
            expected = false;
            static thread_local int spin_count = 0;
            if (++spin_count > 100) {
                spin_count = 0;
                std::this_thread::yield();
            }
        }
    }
    void unlock() override {
        locked.store(false, std::memory_order_release);
    }
};

void test_sync_primitive(const std::string& name, ISyncPrimitive& primitive, 
                         int num_threads, int iterations) {
    safe_print("\n=== Тестирование " + name + " ===\n");
    auto start_time = std::chrono::high_resolution_clock::now();
    
    std::vector<std::thread> threads;
    threads.reserve(num_threads);
    
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(thread_work, i + 1, iterations, std::ref(primitive));
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
        end_time - start_time);
    
    safe_print("Время выполнения с " + name + ": " + 
               std::to_string(duration.count()) + " мс\n");
}

int main() {
    srand(static_cast<unsigned int>(time(nullptr)));
    
    int num_threads, iterations;
    std::cout << "Количество потоков (1-6): ";
    std::cin >> num_threads;
    num_threads = std::clamp(num_threads, 1, 6);
    
    std::cout << "Количество символов на поток: ";
    std::cin >> iterations;
    
    std::cout << "Выберите синхронизацию (1-Mutex, 2-Semaphore, 3-Barrier, 4-SpinLock, 5-Monitor, 6-SpinWait): ";
    int choice;
    std::cin >> choice;
    
    switch(choice) {
        case 1: {
            MutexWrapper mutex;
            test_sync_primitive("Mutex", mutex, num_threads, iterations);
            break;
        }
        case 2: {
            Semaphore semaphore(1);
            test_sync_primitive("Semaphore", semaphore, num_threads, iterations);
            break;
        }
        case 3: {
            safe_print("\n=== Тестирование Barrier ===\n");
            Barrier barrier(num_threads);
            auto start_time = std::chrono::high_resolution_clock::now();
            std::vector<std::thread> threads;
            for (int i = 0; i < num_threads; ++i) {
                threads.emplace_back([i, iterations, &barrier]() {
                    for (int j = 0; j < iterations; ++j) {
                        char random_char = ASCII_MIN + rand() % (ASCII_MAX - ASCII_MIN + 1);
                        barrier.lock();
                        safe_print("После барьера - Поток " + std::to_string(i + 1) + 
                                   ": " + random_char + "\n");
                        std::this_thread::sleep_for(std::chrono::milliseconds(1));
                    }
                });
            }
            for (auto& thread : threads) thread.join();
            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
            safe_print("Время выполнения с Barrier: " + std::to_string(duration.count()) + " мс\n");
            break;
        }
        case 4: {
            SpinLock spinlock;
            test_sync_primitive("SpinLock", spinlock, num_threads, iterations);
            break;
        }
        case 5: {
            Monitor monitor;
            test_sync_primitive("Monitor", monitor, num_threads, iterations);
            break;
        }
        case 6: {
            SpinWait spinwait;
            test_sync_primitive("SpinWait", spinwait, num_threads, iterations);
            break;
        }
        default:
            safe_print("Неверный выбор\n");
    }
    
    safe_print("\n=== Тест завершен ===\n");
    return 0;
}
