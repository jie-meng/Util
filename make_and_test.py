import subprocess
import sys

import make

# Tests load luaexeclib from the source tree, nothing is installed to the system.
if __name__ == "__main__":
    if make.make() != 0:
        sys.exit(1)

    ret = subprocess.call(['ctest', '--output-on-failure'], cwd=make.BUILD_DIR)
    sys.exit(1 if ret != 0 else 0)
