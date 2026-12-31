"""Build the platform library into the Python wheel."""

import shutil
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

from setuptools import Distribution, setup
from setuptools.command.bdist_wheel import bdist_wheel
from setuptools.command.build_py import build_py

REPOSITORY = Path(__file__).resolve().parent.parent


class BinaryDistribution(Distribution):
    def has_ext_modules(self):
        return True


class PlatformWheel(bdist_wheel):
    def get_tag(self):
        _, _, platform = super().get_tag()
        return "py3", "none", platform


class BuildLibrary(build_py):
    def run(self):
        super().run()
        if sys.platform == "darwin":
            name = "libquransource_adhan_native.dylib"
        elif sys.platform == "win32":
            name = "quransource_adhan_native.dll"
        else:
            name = "libquransource_adhan_native.so"
        destination = Path(self.build_lib) / "quransource_adhan"
        with TemporaryDirectory(prefix="adhan-wheel-") as target:
            output = Path(target) / "lib"
            build = Path(target) / "build"
            subprocess.run(
                ["cmake", "-S", str(REPOSITORY / "c"), "-B", str(build),
                 "-DCMAKE_BUILD_TYPE=Release", "-DBUILD_TESTING=OFF",
                 "-DQSA_BUILD_CPP=OFF", "-DQSA_BUILD_OBJC=OFF",
                 f"-DCMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE={output}",
                 f"-DCMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE={output}"],
                check=True,
            )
            subprocess.run(["cmake", "--build", str(build), "--config", "Release"], check=True)
            shutil.copy2(output / name, destination / name)
        shutil.copy2(REPOSITORY / "LICENSE", destination / "LICENSE")
        shutil.copy2(REPOSITORY / "rust" / "engine" / "astronomy" / "LICENSE",
                     destination / "AstronomyEngine-LICENSE")


setup(distclass=BinaryDistribution, cmdclass={"build_py": BuildLibrary, "bdist_wheel": PlatformWheel})
