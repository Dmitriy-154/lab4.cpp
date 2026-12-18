#include "students.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <thread>
namespace {
void checkLimits(int debts, int course) {
    if (debts < 0 || course < 0 || course > 6)
        throw std::invalid_argument("Z must be nonnegative; K must be 0..6");
}
}
std::vector<Student> readStudents(std::istream& input) {
    long long count;
    if (!(input >> count) || count < 0 || count > 2000000)
        throw std::invalid_argument("student count must be 0..2000000");
    std::vector<Student> data(static_cast<std::size_t>(count));
    for (auto& student : data) {
        if (!(input >> std::quoted(student.name) >> student.course >> student.debts) ||
            student.name.empty() || student.course < 1 || student.course > 6 || student.debts < 0)
            throw std::invalid_argument("expected: quoted name, course 1..6, nonnegative debts");
    }
    std::string extra;
    if (input >> extra) throw std::invalid_argument("extra records in input file");
    return data;
}
std::vector<std::size_t> findStudents(const std::vector<Student>& data, int debts, int course) {
    checkLimits(debts, course);
    std::vector<std::size_t> found;
    found.reserve(data.size());
    for (std::size_t i = 0; i < data.size(); ++i)
        if (data[i].debts > debts && data[i].course > course) found.push_back(i);
    return found;
}
std::vector<std::size_t> findStudentsParallel(const std::vector<Student>& data, int debts, int course, int threads) {
    checkLimits(debts, course);
    if (threads < 1 || threads > 64) throw std::invalid_argument("threads must be 1..64");
    if (data.empty()) return {};
    threads = static_cast<int>(std::min<std::size_t>(threads, data.size()));
    std::vector<std::vector<std::size_t>> parts(threads);
    std::vector<std::size_t> sizes(threads);
    for (int id = 0; id < threads; ++id)
        parts[id].resize(data.size() * (id + 1) / threads - data.size() * id / threads);
    std::vector<std::jthread> workers;
    workers.reserve(threads);
    for (int id = 0; id < threads; ++id) workers.emplace_back([&, id] {
        const auto first = data.size() * id / threads;
        const auto last = data.size() * (id + 1) / threads;
        for (auto i = first; i < last; ++i)
            if (data[i].debts > debts && data[i].course > course) parts[id][sizes[id]++] = i;
    });
    for (auto& worker : workers) worker.join();
    std::vector<std::size_t> found;
    found.reserve(data.size());
    for (int id = 0; id < threads; ++id)
        found.insert(found.end(), parts[id].begin(), parts[id].begin() + sizes[id]);
    return found;
}
void processStudents(const std::string& path, int threads, int debts, int course, bool summary) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("cannot open students file");
    const auto data = readStudents(input);
    const auto first = std::chrono::steady_clock::now();
    const auto serial = findStudents(data, debts, course);
    const auto second = std::chrono::steady_clock::now();
    const auto parallel = findStudentsParallel(data, debts, course, threads);
    const auto third = std::chrono::steady_clock::now();
    if (serial != parallel) throw std::runtime_error("search results differ");
    const double serialMs = std::chrono::duration<double, std::milli>(second-first).count();
    const double parallelMs = std::chrono::duration<double, std::milli>(third-second).count();
    std::cout << std::fixed << std::setprecision(6)
        << "Records: " << data.size() << "\nThreads requested: " << threads
        << "\nThreads used: " << std::min<std::size_t>(threads, data.size())
        << "\nConditions: debts > " << debts << ", course > " << course
        << "\nSequential: " << serialMs << " ms\nParallel: " << parallelMs
        << " ms\nResults equal: YES\nFound: " << parallel.size() << '\n';
    if (parallelMs > 0) std::cout << "Speedup: " << serialMs / parallelMs << '\n';
    if (!summary) for (auto i : parallel)
        std::cout << i+1 << ": " << data[i].name << " | course=" << data[i].course
                  << " | debts=" << data[i].debts << '\n';
}
void generateStudents(std::size_t count, const std::string& path) {
    if (count > 2000000) throw std::invalid_argument("at most 2000000 students allowed");
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot create students file");
    std::mt19937 random(42);
    std::uniform_int_distribution<int> course(1,6), debts(0,10);
    out << count << '\n';
    for (std::size_t i = 0; i < count; ++i)
        out << std::quoted("Student " + std::to_string(i+1)) << ' ' << course(random) << ' ' << debts(random) << '\n';
    if (!out) throw std::runtime_error("cannot write students file");
    std::cout << "Generated: " << count << " students\n";
}
