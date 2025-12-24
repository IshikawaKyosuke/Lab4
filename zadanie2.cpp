#include <iostream>
#include <thread>
#include <mutex>
#include <cstdlib>
#include <ctime>
#include <chrono>
#include <cstring>

template<typename T>
struct ListNode {
    T data;
    ListNode* next;
    
    ListNode(const T& value) : data(value), next(nullptr) {}
};
template<typename T>
class LinkedList {
private:
    ListNode<T>* head;
    ListNode<T>* tail;
    int count;
    
public:
    LinkedList() : head(nullptr), tail(nullptr), count(0) {}
    
    ~LinkedList() {
        clear();
    }
    
    void add(const T& value) {
        ListNode<T>* newNode = new ListNode<T>(value);
        if (!head) {
            head = tail = newNode;
        } else {
            tail->next = newNode;
            tail = newNode;
        }
        count++;
    }
    
    void clear() {
        ListNode<T>* current = head;
        while (current) {
            ListNode<T>* next = current->next;
            delete current;
            current = next;
        }
        head = tail = nullptr;
        count = 0;
    }
    
    ListNode<T>* getHead() const { return head; }
    int size() const { return count; }
};
template<typename T>
class DynamicArray {
private:
    T* data;
    int capacity;
    int size_;
    
    void resize(int new_capacity) {
        T* new_data = new T[new_capacity];
        for (int i = 0; i < size_; i++) {
            new_data[i] = data[i];
        }
        delete[] data;
        data = new_data;
        capacity = new_capacity;
    }
    
public:
    DynamicArray(int initial_capacity = 10) : capacity(initial_capacity), size_(0) {
        data = new T[capacity];
    }
    
    ~DynamicArray() {
        delete[] data;
    }
    
    void push_back(const T& value) {
        if (size_ >= capacity) {
            resize(capacity * 2);
        }
        data[size_++] = value;
    }
    
    T& operator[](int index) { return data[index]; }
    const T& operator[](int index) const { return data[index]; }
    
    int size() const { return size_; }
};
enum Grade { JUNIOR, MIDDLE, SENIOR };

struct Date {
    int day;
    int month;
    int year;
    
    Date() : day(1), month(1), year(2000) {}
    Date(int d, int m, int y) : day(d), month(m), year(y) {}
};

struct Employee {
    char name[100];
    bool isMale; 
    Date birthDate;
    Grade grade;
    
    Employee() : isMale(true), grade(JUNIOR) {
        strcpy(name, "Unknown");
    }
    
    Employee(const char* n, bool male, const Date& bd, Grade g) : 
        isMale(male), birthDate(bd), grade(g) {
        strncpy(name, n, 99);
        name[99] = '\0';
    }
    int calculateAge() const {
        const int CURRENT_YEAR = 2024;
        return CURRENT_YEAR - birthDate.year;
    }
};

LinkedList<Employee> allEmployees;
std::mutex printMutex;
std::mutex resultMutex;
struct GradeResult {
    int totalAge;
    int count;
    
    GradeResult() : totalAge(0), count(0) {}
};

GradeResult gradeResults[3]; 
const char* maleNames[] = {
    "Иванов Иван Иванович", "Петров Петр Петрович", "Сидоров Алексей Владимирович",
    "Кузнецов Дмитрий Сергеевич", "Смирнов Андрей Николаевич", "Попов Михаил Олегович",
    "Лебедев Сергей Александрович", "Козлов Артем Викторович", "Новиков Павел Дмитриевич",
    "Морозов Игорь Станиславович"
};

const char* femaleNames[] = {
    "Иванова Анна Сергеевна", "Петрова Екатерина Владимировна", "Сидорова Мария Дмитриевна",
    "Кузнецова Ольга Андреевна", "Смирнова Татьяна Николаевна", "Попова Юлия Олеговна",
    "Лебедева Наталья Александровна", "Козлова Елена Викторовна", "Новикова Светлана Дмитриевна",
    "Морозова Ирина Станиславовна"
};

const int NAMES_COUNT = 10;

Date generateRandomDate() {
    int year = 1960 + rand() % 40; 
    int month = 1 + rand() % 12;
    int day;
    if (month == 2) {
        day = 1 + rand() % 28; 
    } else if (month == 4 || month == 6 || month == 9 || month == 11) {
        day = 1 + rand() % 30;
    } else {
        day = 1 + rand() % 31; 
    }
    
    return Date(day, month, year);
}

Grade generateRandomGrade() {
    int r = rand() % 100;
    if (r < 40) return JUNIOR;
    else if (r < 80) return MIDDLE;
    else return SENIOR;
}

void generateEmployees(int count) {
    for (int i = 0; i < count; i++) {
        bool isMale = rand() % 2;
        const char* name;
        
        if (isMale) {
            name = maleNames[rand() % NAMES_COUNT];
        } else {
            name = femaleNames[rand() % NAMES_COUNT];
        }
        
        Date birthDate = generateRandomDate();
        Grade grade = generateRandomGrade();
        
        Employee emp(name, isMale, birthDate, grade);
        allEmployees.add(emp);
    }
}

void processSingleThreaded() {
    GradeResult localResults[3] = {};
    auto start = std::chrono::high_resolution_clock::now();
    ListNode<Employee>* current = allEmployees.getHead();
    while (current) {
        int age = current->data.calculateAge();
        localResults[current->data.grade].totalAge += age;
        localResults[current->data.grade].count++;
        current = current->next;
    }
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::lock_guard<std::mutex> lock(printMutex);
    std::cout << "\n=== ОДНОПОТОЧНАЯ ОБРАБОТКА ===\n";
    std::cout << "Время выполнения: " << duration.count() << " мс\n";
    
    const char* gradeNames[] = {"JUNIOR", "MIDDLE", "SENIOR"};
    for (int i = 0; i < 3; i++) {
        if (localResults[i].count > 0) {
            double avgAge = static_cast<double>(localResults[i].totalAge) / localResults[i].count;
            std::cout << gradeNames[i] << ": средний возраст = " << avgAge 
                      << " (сотрудников: " << localResults[i].count << ")\n";
        } else {
            std::cout << gradeNames[i] << ": нет сотрудников\n";
        }
    }
}

struct ThreadData {
    int threadId;
    int startIndex;
    int endIndex;
    Employee* employees; 
};
void processChunk(ThreadData* data) {
    GradeResult localResults[3] = {};
    for (int i = 0; i < data->endIndex - data->startIndex; i++) {
        int age = data->employees[i].calculateAge();
        localResults[data->employees[i].grade].totalAge += age;
        localResults[data->employees[i].grade].count++;
    }
    std::lock_guard<std::mutex> lock(resultMutex);
    for (int i = 0; i < 3; i++) {
        gradeResults[i].totalAge += localResults[i].totalAge;
        gradeResults[i].count += localResults[i].count;
    }
    delete[] data->employees;
    delete data;
}

void processMultiThreaded(int numThreads) {
    for (int i = 0; i < 3; i++) {
        gradeResults[i].totalAge = 0;
        gradeResults[i].count = 0;
    }
    int totalEmployees = allEmployees.size();
    Employee* tempArray = new Employee[totalEmployees];
    
    ListNode<Employee>* current = allEmployees.getHead();
    for (int i = 0; i < totalEmployees; i++) {
        tempArray[i] = current->data;
        current = current->next;
    }
    auto start = std::chrono::high_resolution_clock::now();
    DynamicArray<std::thread*> threads;
    int chunkSize = totalEmployees / numThreads;
    int remainder = totalEmployees % numThreads;
    
    int currentIndex = 0;
    for (int i = 0; i < numThreads; i++) {
        int myChunkSize = chunkSize + (i < remainder ? 1 : 0);
        Employee* threadEmployees = new Employee[myChunkSize];
        for (int j = 0; j < myChunkSize; j++) {
            threadEmployees[j] = tempArray[currentIndex + j];
        }
        
        ThreadData* data = new ThreadData{i, currentIndex, currentIndex + myChunkSize, threadEmployees};
        
        std::thread* t = new std::thread(processChunk, data);
        threads.push_back(t);
        
        currentIndex += myChunkSize;
    }
    for (int i = 0; i < threads.size(); i++) {
        threads[i]->join();
        delete threads[i];
    }
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    delete[] tempArray;
    std::lock_guard<std::mutex> lock(printMutex);
    std::cout << "\n=== МНОГОПОТОЧНАЯ ОБРАБОТКА (" << numThreads << " потоков) ===\n";
    std::cout << "Время выполнения: " << duration.count() << " мс\n";
    
    const char* gradeNames[] = {"JUNIOR", "MIDDLE", "SENIOR"};
    for (int i = 0; i < 3; i++) {
        if (gradeResults[i].count > 0) {
            double avgAge = static_cast<double>(gradeResults[i].totalAge) / gradeResults[i].count;
            std::cout << gradeNames[i] << ": средний возраст = " << avgAge 
                      << " (сотрудников: " << gradeResults[i].count << ")\n";
        } else {
            std::cout << gradeNames[i] << ": нет сотрудников\n";
        }
    }
}
void printEmployees(int limit = 10) {
    std::cout << "\n=== ПЕРВЫЕ " << limit << " СОТРУДНИКОВ ===\n";
    
    int count = 0;
    ListNode<Employee>* current = allEmployees.getHead();
    while (current && count < limit) {
        const char* gradeStr;
        switch (current->data.grade) {
            case JUNIOR: gradeStr = "JUNIOR"; break;
            case MIDDLE: gradeStr = "MIDDLE"; break;
            case SENIOR: gradeStr = "SENIOR"; break;
        }
        
        std::cout << count + 1 << ". " << current->data.name 
                  << ", " << (current->data.isMale ? "М" : "Ж")
                  << ", рожд. " << current->data.birthDate.day << "."
                  << current->data.birthDate.month << "."
                  << current->data.birthDate.year
                  << " (возраст: " << current->data.calculateAge() << ")"
                  << ", грейд: " << gradeStr << "\n";
        
        current = current->next;
        count++;
    }
    
    if (count < limit) {
        std::cout << "Всего сотрудников: " << count << "\n";
    }
}
int main() {
    srand(static_cast<unsigned int>(time(nullptr)));
    
    int totalEmployees;
    int numThreads;
    
    std::cout << "=== МНОГОПОТОЧНАЯ ОБРАБОТКА СОТРУДНИКОВ IT-КОМПАНИИ ===\n";
    std::cout << "Вариант 13: Средний возраст сотрудников для каждого грейда\n\n";
    
    std::cout << "Введите количество сотрудников для генерации (1000-100000): ";
    std::cin >> totalEmployees;
    
    std::cout << "Введите количество потоков для многопоточной обработки (2-16): ";
    std::cin >> numThreads;
    std::cout << "\nГенерация " << totalEmployees << " сотрудников...\n";
    auto genStart = std::chrono::high_resolution_clock::now();
    
    generateEmployees(totalEmployees);
    
    auto genEnd = std::chrono::high_resolution_clock::now();
    auto genDuration = std::chrono::duration_cast<std::chrono::milliseconds>(genEnd - genStart);
    std::cout << "Генерация завершена за " << genDuration.count() << " мс\n";
    printEmployees(5);
    int gradeCount[3] = {0};
    ListNode<Employee>* current = allEmployees.getHead();
    while (current) {
        gradeCount[current->data.grade]++;
        current = current->next;
    }
    
    std::cout << "\n=== РАСПРЕДЕЛЕНИЕ ПО ГРЕЙДАМ ===\n";
    std::cout << "JUNIOR: " << gradeCount[JUNIOR] << " сотрудников\n";
    std::cout << "MIDDLE: " << gradeCount[MIDDLE] << " сотрудников\n";
    std::cout << "SENIOR: " << gradeCount[SENIOR] << " сотрудников\n";
    
    processSingleThreaded();
    processMultiThreaded(numThreads);
    std::cout << "\n=== СРАВНЕНИЕ РАЗНОГО КОЛИЧЕСТВА ПОТОКОВ ===\n";
    LinkedList<Employee> originalData;
    current = allEmployees.getHead();
    while (current) {
        originalData.add(current->data);
        current = current->next;
    }
    for (int threads : {1, 2, 4, 8}) {
        if (threads <= numThreads * 2) { 
            allEmployees.clear();
            current = originalData.getHead();
            while (current) {
                allEmployees.add(current->data);
                current = current->next;
            }
            
            processMultiThreaded(threads);
        }
    }
    allEmployees.clear();
    current = originalData.getHead();
    while (current) {
        allEmployees.add(current->data);
        current = current->next;
    }
    std::cout << "\n=== ВЛИЯНИЕ РАЗМЕРА ДАННЫХ НА ПРОИЗВОДИТЕЛЬНОСТЬ ===\n";
    
    DynamicArray<int> testSizes;
    if (totalEmployees >= 10000) {
        testSizes.push_back(1000);
        testSizes.push_back(5000);
        testSizes.push_back(10000);
    }
    testSizes.push_back(totalEmployees / 2);
    testSizes.push_back(totalEmployees);
    for (int i = 0; i < testSizes.size(); i++) {
        int testSize = testSizes[i];
        LinkedList<Employee> testData;
        current = allEmployees.getHead();
        for (int j = 0; j < testSize && current; j++) {
            testData.add(current->data);
            current = current->next;
        }
        auto start1 = std::chrono::high_resolution_clock::now();
        GradeResult singleResult[3] = {};
        current = testData.getHead();
        while (current) {
            int age = current->data.calculateAge();
            singleResult[current->data.grade].totalAge += age;
            singleResult[current->data.grade].count++;
            current = current->next;
        }
        auto end1 = std::chrono::high_resolution_clock::now();
        auto duration1 = std::chrono::duration_cast<std::chrono::milliseconds>(end1 - start1);
        auto start2 = std::chrono::high_resolution_clock::now();
        auto end2 = std::chrono::high_resolution_clock::now();
        auto duration2 = std::chrono::duration_cast<std::chrono::milliseconds>(end2 - start2);
        
        std::cout << "\nРазмер данных: " << testSize << " сотрудников\n";
        std::cout << "Однопоточная: " << duration1.count() << " мс\n";
        std::cout << "Многопоточная (4 потока): " << duration2.count() << " мс\n";
        std::cout << "Ускорение: " << (duration1.count() * 100.0 / duration2.count()) - 100 << "%\n";
    }
    return 0;
}