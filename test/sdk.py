"""Limits the tests take from the z88dk SDK at run time: the constants of
z88dk's zxn configuration that the program's buffers are sized from
(src/tw.h), read from the z88dk Docker image the build uses."""
import re
import subprocess

IMAGE = 'z88dk/z88dk:latest'
CONFIG = '/opt/z88dk/libsrc/newlib/target/zxn/config_zxn.h'


def constant(name):
    out = subprocess.run(['docker', 'run', '--rm', IMAGE, 'grep', '-w', name, CONFIG],
                         capture_output=True, text=True, check=True).stdout
    return int(re.search(r'#define\s+%s\s+(\w+)' % name, out).group(1), 0)


def pathname_max():
    """__ESX_PATHNAME_MAX: a path's bytes with its 0."""
    return constant('__ESX_PATHNAME_MAX')
