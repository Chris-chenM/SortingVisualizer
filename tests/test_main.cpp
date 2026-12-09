#include "Console.h"
#include "TestSuite.h"

int main() {
    Console console;
    TestSuite suite;
    return suite.runAll();
}
