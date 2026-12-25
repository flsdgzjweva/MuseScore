#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run the prototype regression suite using the Qt-free engraving build on Linux."""
import argparse
import json
import os
from pathlib import Path
import shlex
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--engine-build', type=Path, required=True)
parser.add_argument('--qt', type=Path, help='Optional Qt SDK gcc_64 directory, to also run QML startup checks')
parser.add_argument('--gtest-source', type=Path, required=True)
parser.add_argument('--gtest-build', type=Path, required=True)
parser.add_argument('--output', type=Path)
options = parser.parse_args()
root = Path(__file__).resolve().parents[2]
engine = options.engine_build.resolve()
gtest = options.gtest_source.resolve()
output = (options.output or engine / 'meter-paste-tests').resolve()
output.mkdir(parents=True, exist_ok=True)
commands = json.loads((engine / 'compile_commands.json').read_text())
entry = next((item for item in commands if item['file'].endswith('/editing/paste.cpp')), None)
if entry is None:
    entry = next(item for item in commands if '/engraving/' in item['file'] and '/Unity/' in item['file'])
args = entry.get('arguments') or shlex.split(entry['command'])
# Use the compiler, definitions and dependencies of the native engraving build.
args = args[:args.index('-o')]
args = [item for item in args if item != '-g']
args.extend(['-O0', '-g0'])
include_paths = [root, root / 'src', root / 'src/notation', root / 'tools/check_build_without_qt',
                 gtest / 'googletest/include', gtest / 'googlemock/include']
args.extend('-I' + str(path) for path in include_paths)
sources = [root / 'tools/check_build_without_qt/fontproviderstub.cpp',
           root / 'src/notation/internal/copiedpassage.cpp',
           Path(__file__).with_name('main.cpp'), Path(__file__).with_name('specialpaste_tests.cpp')]
objects = []
for source in sources:
    obj = output / (source.stem + '.o')
    objects.append(str(obj))
    print('Compiling', source.name, flush=True)
    subprocess.run(args + ['-c', str(source), '-o', str(obj)], cwd=entry['directory'], check=True)
gtest_libs = [options.gtest_build.resolve() / 'lib/libgmock.a', options.gtest_build.resolve() / 'lib/libgtest.a']
libs = [engine / 'engraving/libengraving.a', engine / 'draw/libmuse_draw.a',
        engine / 'global/libmuse_global.a', engine / 'libpugixml.a', *gtest_libs]
binary = output / 'specialpaste_tests'
subprocess.run([args[0], '-o', str(binary), *objects, '-Wl,--start-group',
                *map(str, libs), '-Wl,--end-group', '-lz', '-ldl', '-lpthread'], check=True)
subprocess.run([str(binary)], check=True)

if options.qt:
    qt = options.qt.resolve()
    qml_binary = output / 'qml_startup_tests'
    qml_args = [args[0], '-std=c++20', '-fPIC', '-O0', '-g0', '-I' + str(gtest / 'googletest/include'), '-I' + str(qt / 'include')]
    qml_args.extend('-I' + str(qt / 'include' / module) for module in ['QtCore', 'QtGui', 'QtQml', 'QtQmlIntegration', 'QtQuick'])
    subprocess.run(qml_args + [str(Path(__file__).with_name('qml_main.cpp')),
                              str(Path(__file__).with_name('qml_startup_tests.cpp')), '-o', str(qml_binary),
                              str(gtest_libs[-1]), '-L' + str(qt / 'lib'), '-Wl,-rpath,' + str(qt / 'lib'),
                              '-lQt6Quick', '-lQt6Qml', '-lQt6Gui', '-lQt6Core', '-lpthread'], check=True)
    environment = dict(os.environ, QT_QPA_PLATFORM='offscreen', QML_IMPORT_PATH=str(qt / 'qml'))
    environment.setdefault('XDG_CACHE_HOME', str(output / 'qt-cache'))
    subprocess.run([str(qml_binary)], env=environment, check=True)
