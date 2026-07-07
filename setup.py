from setuptools import find_packages, setup

setup(
    packages=find_packages(include=["pymcgpu", "pymcgpu.*"]),
    include_package_data=True,
    package_data={"pymcgpu.native": ["*.so", "*.dylib"]},
)
