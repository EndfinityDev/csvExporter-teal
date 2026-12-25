import os
import subprocess
import sys

def findMsBuild():
    # 1. msbuild already on PATH (e.g. inside a Developer command prompt)
    for directory in os.environ.get("PATH", "").split(os.pathsep):
        candidate = os.path.join(directory, "msbuild.exe")
        if os.path.isfile(candidate):
            return candidate

    # 2. Locate via vswhere (standard installer location, independent of the VS install path)
    vswhere = os.path.join(os.environ.get("ProgramFiles(x86)", ""),
                           "Microsoft Visual Studio", "Installer", "vswhere.exe")
    if os.path.isfile(vswhere):
        try:
            result = subprocess.run(
                [vswhere, "-latest", "-products", "*", "-requires", "Microsoft.Component.MSBuild",
                 "-find", r"MSBuild\**\Bin\MSBuild.exe"],
                capture_output=True, text=True)
            if result.returncode == 0:
                for line in result.stdout.splitlines():
                    line = line.strip()
                    if line and os.path.isfile(line):
                        return line
        except OSError:
            pass

    return None

def main():
    repoRoot = os.path.dirname(os.path.abspath(__file__))
    solution = os.path.join(repoRoot, "csvExporter.sln")
    if not os.path.isfile(solution):
        print("csvExporter.sln not found next to this script")
        return 1

    msbuild = findMsBuild()
    if msbuild is None:
        print("Could not locate MSBuild.exe. Install Visual Studio 2022 or run this script "
              "from a Developer command prompt.")
        return 1

    print("Using MSBuild: " + msbuild)
    result = subprocess.call([msbuild, solution,
                              "/p:Configuration=Release", "/p:Platform=x64",
                              "/v:minimal", "/nologo"],
                             cwd=repoRoot)
    if result != 0:
        print("Build failed with exit code " + str(result))
    return result

if __name__ == "__main__":
    sys.exit(main())