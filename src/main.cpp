#include "students.h"
#include "philosophers.h"
#include "sync.h"
#include <iostream>
#include <stdexcept>
#include <string>
namespace {
int number(const char* text) {
    std::size_t end=0;
    long long value=std::stoll(text,&end);
    if (text[end]!='\0' || value<0 || value>10000000) throw std::invalid_argument("invalid nonnegative integer");
    return static_cast<int>(value);
}
void usage() {
    std::cout << "Lab 4. Variant 2\n"
        "race MODE THREADS LENGTH\nsync THREADS ITERATIONS REPEATS\n"
        "students FILE THREADS Z K [--summary]\ngenerate COUNT FILE\n"
        "philosophers COUNT MEALS PAUSE_MS\n"
        "MODE: mutex semaphore barrier spinlock spinwait monitor\n";
}
}
int main(int argc,char* argv[]) {
    try {
        if(argc==1 || (argc==2 && std::string(argv[1])=="--help")) {usage();return 0;}
        const std::string command=argv[1];
        if(command=="race" && argc==5) runRace(modeNumber(argv[2]),number(argv[3]),number(argv[4]));
        else if(command=="sync" && argc==5) compareSync(number(argv[2]),number(argv[3]),number(argv[4]));
        else if(command=="students" && (argc==6 || argc==7)) {
            if(argc==7 && std::string(argv[6])!="--summary") throw std::invalid_argument("unknown students option");
            processStudents(argv[2],number(argv[3]),number(argv[4]),number(argv[5]),argc==7);
        } else if(command=="generate" && argc==4) generateStudents(number(argv[2]),argv[3]);
        else if(command=="philosophers" && argc==5) dine(number(argv[2]),number(argv[3]),number(argv[4]),true);
        else {usage();return 1;}
        return 0;
    } catch(const std::exception& e) {std::cerr << "ERROR: " << e.what() << '\n';return 1;}
}
