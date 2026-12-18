#pragma once
#include <cstddef>
#include <iosfwd>
#include <string>
#include <vector>
struct Student { std::string name; int course; int debts; };
std::vector<Student> readStudents(std::istream& input);
std::vector<std::size_t> findStudents(const std::vector<Student>& data, int debts, int course);
std::vector<std::size_t> findStudentsParallel(const std::vector<Student>& data, int debts, int course, int threads);
void processStudents(const std::string& path, int threads, int debts, int course, bool summary);
void generateStudents(std::size_t count, const std::string& path);
