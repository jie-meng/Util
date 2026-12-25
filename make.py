import os
import subprocess
import sys

BUILD_DIR = 'build'

def make():
    configure = ['cmake', '-S', '.', '-B', BUILD_DIR]
    if os.name == 'nt':
        configure += ['-G', 'MinGW Makefiles']

    ret = subprocess.call(configure)
    if ret != 0:
        return ret

    return subprocess.call(['cmake', '--build', BUILD_DIR, '--parallel', str(os.cpu_count() or 1)])

if __name__ == "__main__":
    sys.exit(1 if make() != 0 else 0)
