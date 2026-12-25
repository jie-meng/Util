#include "unittest_hoster.hpp"

//Run from the project root, tests read files from the source tree.
int main()
{
    return UnitTestHoster::getInstance().run() ? 0 : -1;
}
