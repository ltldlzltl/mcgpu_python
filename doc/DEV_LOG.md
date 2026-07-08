##### 2026xxxx

- [ ] 其他原始测试案例修改
- [ ] 双 raw 代替 vox 测试案例添加

##### 20260708

- [x] 1. 简化了 setup.py 的安装逻辑，删除了 Cmake 不分的建构逻辑，改为外部 CMake 构建，setup.py 仅负责安装 Python 包和 .so 文件。
- [x] 2. 新增 setup_env.sh 脚本，自动安装 CMake、Python3、pip、numpy、scipy、matplotlib、pybind11 等依赖，支持完整构建 conda 环境。

##### 20260707

- [x] 1. CMakeLists.txt 重构：清理 Windows 专用代码（MSVC /openmp、-ls·tdc++fs），重构整体 CmakeLists 项目框架与链接方式，严格限制 private/public 依赖，删除不必要的 find_package，删除不必要的 CMAKE_CXX_STANDARD 设置。
- [x] 2. src/CMakeLists.txt 简化：改用 file(GLOB ...) 自动扫描源文件，删除 DLL_EXPORTS、zlibwapi 等 Windows 遗留代码，Python 接口文件移入 src/python/ 子目录
- [x] 3. 修复 param_parser.py bug：detector_center 为列表但被当作字典索引（["x"]→[0]），C++ python_parameter.cpp 中 num_projections==1 时未从列表中取第 0 项直接传给 struct 解析
- [x] 4. 绝对路径清理：删除所有绝对路径，移除 setup.py 中 .dll/.pyd 相关逻辑，更新 MANIFEST.in。
- [x] 5. 项目结构整理：pymcgpu 包独立为纯 Python 库，/native/ 目录集中存放 .so 文件，测试代码放于 /tests/ 目录
- [x] 6. 输出路径统一：Linux 下所有编译产物（.so + 可执行文件）统一输出到 bin/，删除 CMAKE_ARCHIVE_OUTPUT_DIRECTORY 配置
- [x] 7. 修复了 vox 文件读取速度慢的问题，从逐元素 IF 判断改为 numpy 整体读取，并做全向量校验，分别校验：序号元素数量、密度元素数量、序号元素大小（1-20），密度元素值（>0）
- [x] 8. 设计常规 test 测试案例