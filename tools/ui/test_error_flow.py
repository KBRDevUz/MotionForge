#!/usr/bin/env python3
"""Compile actual Qt error UI and production fatal/restart flow with engine/OS boundaries controlled."""
import argparse
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--qt-include", type=Path, help="Qt 5 header root when pkg-config is unavailable")
parser.add_argument("--qt-lib", type=Path, help="Qt 5 shared-library directory when pkg-config is unavailable")
args = parser.parse_args()
root = Path(__file__).resolve().parents[2]
source = (root / "CppProject/AppHandler.cpp").read_text()


def body(text, declaration):
    start = text.index(declaration)
    opening = text.index("{", start)
    depth, quote, escaped = 0, None, False
    for pos in range(opening, len(text)):
        char = text[pos]
        if quote:
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == quote:
                quote = None
        elif char in "\"'":
            quote = char
        elif char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if not depth:
                return text[start:pos + 1]
    raise AssertionError("Unbalanced production function: " + declaration)


main = body(source, "int main(int argc, char* argv[])")
main = main.replace("int main(", "int motionforge_test_main(", 1)
run = body(source, "int AppHandler::Run()")
fatal = body(source, "void AppHandler::HandleFatalError(")
timer = body(source, "void AppHandler::timerEvent(")
catch = body(timer, "catch (const QString& ex)")
production = "namespace CppProject {\n" + run + "\n" + fatal + "\n" + \
    "void AppHandler::FatalFrameProbe() { try { throw QString(\"frame error\"); } " + catch + \
    "\n++submittedFrames; }\n}\n#define QProcess RecordingProcess\n" + main + "\n#undef QProcess\n"

if args.qt_include:
    flags = ["-I" + str(args.qt_include)] + ["-I" + str(args.qt_include / part) for part in ("QtCore", "QtGui", "QtWidgets")]
    if not args.qt_lib:
        parser.error("--qt-lib is required with --qt-include")
    libraries = [str(args.qt_lib / ("libQt5" + part + ".so.5")) for part in ("Widgets", "Gui", "Core")]
else:
    flags = shlex.split(subprocess.check_output(["pkg-config", "--cflags", "Qt5Widgets"], text=True))
    libraries = shlex.split(subprocess.check_output(["pkg-config", "--libs", "Qt5Widgets"], text=True))

with tempfile.TemporaryDirectory(prefix="motionforge-error-test-") as directory:
    build = Path(directory)
    (build / "error_flow_production.inc").write_text(production)
    executable = build / "test_error_dialog"
    command = [os.environ.get("CXX", "g++"), "-std=c++17", "-fPIC", "-Wall", "-Wextra", "-pedantic",
               '-DMOTIONFORGE_VERSION="native-test-build"', "-DOS_WINDOWS=0", "-I" + str(root / "CppProject"),
               "-I" + str(build), *flags, str(root / "tools/ui/test_error_dialog.cpp"),
               str(root / "CppProject/ErrorDialog.cpp"), str(root / "CppProject/UI/NativeDialogTheme.cpp"),
               *libraries, "-pthread", "-o", str(executable)]
    subprocess.run(command, check=True)
    runtime = build / "runtime"
    runtime.mkdir(mode=0o700)
    environment = dict(os.environ, QT_QPA_PLATFORM="offscreen", XDG_RUNTIME_DIR=str(runtime))
    subprocess.run([str(executable)], check=True, env=environment, timeout=30)
