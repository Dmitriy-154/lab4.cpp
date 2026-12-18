#include "students.h"
#include "philosophers.h"
#include "sync.h"
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
int checks=0;
void check(bool result) {if(!result) throw std::runtime_error("test failed");++checks;}
template<class F> void rejects(F action) {bool failed=false;try {action();}catch(const std::exception&) {failed=true;}check(failed);}
int main() {
    try {
        for(int mode=0;mode<6;++mode) for(int threads:{1,2,4,8}) {
            unsigned long long sum=0;
            for(int id=0;id<threads;++id)for(int j=0;j<257;++j)sum+=33+(id*17+j)%94;
            check(syncWorkload(mode,threads,257)==sum);
        }
        rejects([]{syncWorkload(0,0,1);});rejects([]{syncWorkload(6,2,10);});
        rejects([]{modeNumber("bad");});rejects([]{runRace(0,1,81);});
        std::vector<Student> data={{"A",3,3},{"B",2,4},{"C",4,2},{"D",4,5},{"D",4,5}};
        check(findStudents(data,2,2)==std::vector<std::size_t>({0,3,4}));
        check(findStudents(data,5,0).empty());
        for(int t:{1,2,3,5,8,64})check(findStudentsParallel(data,2,2,t)==findStudents(data,2,2));
        check(findStudentsParallel({},0,0,4).empty());
        rejects([&]{findStudentsParallel(data,2,2,0);});
        rejects([&]{findStudents(data,-1,2);});
        rejects([&]{findStudents(data,0,7);});
        std::mt19937 random(12);
        for(int size:{0,1,2,7,100,10003}) {
            std::vector<Student> generated;
            for(int i=0;i<size;++i)generated.push_back({"Student",1+int(random()%6),int(random()%11)});
            for(int t:{1,2,7,64})for(int z:{0,3,10})for(int k:{0,2,6})
                check(findStudentsParallel(generated,z,k,t)==findStudents(generated,z,k));
        }
        for(const char* text:{"-1","1 \"A\" 0 2","1 \"A\" 3 -1","1 \"A\" 3","0 extra","1 \"\" 2 3"})
            rejects([&]{std::istringstream input(text);readStudents(input);});
        std::istringstream input("2 \"A B C\" 3 4 \"D E F\" 6 0");
        auto read=readStudents(input);check(read.size()==2 && read[0].name=="A B C" && read[1].course==6);
        for(int n:{2,3,5,10,64})for(int round:{1,10}) {
            auto result=dine(n,round,0,false);
            check(result.size()==static_cast<std::size_t>(n));
            for(int value:result)check(value==round);
        }
        rejects([]{dine(1,1,0,false);});rejects([]{dine(5,0,0,false);});rejects([]{dine(5,1,-1,false);});
        std::cout << "C++ checks passed: " << checks << '\n';return 0;
    } catch(const std::exception& e) {std::cerr << "FAIL: " << e.what() << '\n';return 1;}
}
