#include "ReportBridge.h"
#include <cassert>
#include <iostream>
#include <stdexcept>
int main()
{
    const std::string data = "FirstName LastName HW1 HW2 HW3 Exam\n"
                             "Mira West 2 10 10 3\n"
                             "Noa Aster 5 5 5 5\n";
    assert(toGradeRows(data) ==
           "Noa\tAster\t5.00\t5.00\tPass\tPass\n"
           "Mira\tWest\t4.73\t5.80\tFail\tPass\n");
    try { toGradeRows("Kai Hill 12 4\n"); return 1; }
    catch (const std::runtime_error&) {}
    try { toGradeRows(""); return 1; }
    catch (const std::runtime_error&) {}
    std::cout << "Native report library checks passed.\n";
}
