#!/bin/bash
set -e

ENV_NAME="${1:-mcgpu}"

conda create -n "$ENV_NAME" python=3.13 -y
conda install -n "$ENV_NAME" -y zlib cmake

eval "$(conda shell.bash hook)"
conda activate "$ENV_NAME"
pip install numpy

mkdir -p build
cd build
cmake .. && make -j$(nproc)
cd ..
pip install .
