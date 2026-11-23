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
parser.add_argument('--qt', type=Path, required=True, help='Qt SDK gcc_64 directory')
parser.add_argument('--gtest-source', type=Path, required=True)
parser.add_argument('--gtest-build', type=Path, required=True)
parser.add_argument('--output', type=Path)
options = parser.parse_args()
root = Path(__file__).resolve().parents[2]
engine = options.engine_build.resolve()
qt = options.qt.resolve()
gtest = options.gtest_source.resolve()
output = (options.output or engine / 'meter-paste-tests').resolve()
output.mkdir(parents=True, exist_ok=True)
commands = json.loads((engine / 'compile_commands.json').read_text())
entry = next((item for item in commands if item['file'].endswith('/editing/paste.cpp')), None)
if entry is None:
    entry = next(item for item in commands if '/engraving/' in item['file'] and '/Unity/' in item['file'])
args = entry.get('arguments') or shlex.split(entry['command'])
# Keep the actual compiler, definitions and dependency include paths of engraving.
args = args[:args.index('-o')]
args = [item for item in args if item not in ('-DNO_QT_SUPPORT', '-DENGRAVING_NO_INTERACTIVE', '-g')]
string_entry = next(item for item in commands if item['file'].endswith('/types/string.cpp'))
string_args = string_entry.get('arguments') or shlex.split(string_entry['command'])
for index, item in enumerate(string_args):
    if item == '-isystem':
        args.extend(['-isystem', string_args[index + 1]])
    elif item.startswith('-I'):
        args.append(item)
args[1:1] = ['-I' + str(root / 'src')]
args.extend(['-DKORS_LOGGER_QT_SUPPORT', '-include', 'QGuiApplication', '-O0', '-g0'])
include_paths = [root, root / 'src/notation', root / 'tools/check_build_without_qt',
                 gtest / 'googletest/include', gtest / 'googlemock/include', qt / 'include']
include_paths.extend(qt / 'include' / module for module in ['QtCore', 'QtGui', 'QtQml', 'QtQmlIntegration', 'QtQuick'])
args.extend('-I' + str(path) for path in include_paths)
sources = [root / 'muse/framework/global/types/string.cpp',
           root / 'tools/check_build_without_qt/fontproviderstub.cpp',
           root / 'src/notation/internal/copiedpassage.cpp',
           Path(__file__).with_name('main.cpp'), Path(__file__).with_name('specialpaste_tests.cpp'),
           Path(__file__).with_name('qml_startup_tests.cpp')]
objects = []
for source in sources:
    obj = output / (source.stem + '.o')
    objects.append(str(obj))
    # Recompile each time: a header may have changed even when its .cpp did not.
    print('Compiling', source.name, flush=True)
    subprocess.run(args + ['-c', str(source), '-o', str(obj)], cwd=entry['directory'], check=True)
libs = [engine / 'engraving/libengraving.a', engine / 'draw/libmuse_draw.a',
        engine / 'global/libmuse_global.a', engine / 'libpugixml.a',
        options.gtest_build.resolve() / 'lib/libgmock.a', options.gtest_build.resolve() / 'lib/libgtest.a']
binary = output / 'specialpaste_tests'
subprocess.run([args[0], '-o', str(binary), *objects, '-Wl,--start-group',
                *map(str, libs), '-Wl,--end-group', '-L' + str(qt / 'lib'),
                '-Wl,-rpath,' + str(qt / 'lib'), '-lQt6Quick', '-lQt6Qml', '-lQt6Gui', '-lQt6Core', '-lz', '-ldl', '-lpthread'], check=True)
environment = dict(os.environ, QT_QPA_PLATFORM='offscreen', QML_IMPORT_PATH=str(qt / 'qml'))
subprocess.run([str(binary)], env=environment, check=True)
