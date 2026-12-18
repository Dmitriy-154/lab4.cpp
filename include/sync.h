#pragma once
#include <cstdint>
#include <string>

int modeNumber(const std::string& name);
const char* modeName(int mode);
std::uint64_t syncWorkload(int mode, int threads, int iterations);
void runRace(int mode, int threads, int length);
void compareSync(int threads, int iterations, int repeats);
extern "C" long long lab4_sync_workload(int mode, int threads, int iterations);
