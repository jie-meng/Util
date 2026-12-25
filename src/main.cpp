#include "util/luaextend.hpp"

using namespace std;
using namespace util;

const string kVersion = "1.6.0";

int main(int argc, char* argv[])
{
    if (argc == 1)
    {
        printLine("---------------------------------\nluaexec (version: " + kVersion + ")\n---------------------------------");
    }

    return luaExecutor(argc, argv);
}
