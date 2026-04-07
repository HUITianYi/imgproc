# imgproc

输入/输出支持：
- PGM: .pgm（灰度，P5）
- PPM: .ppm（RGB，P6）
- PNG: .png（Windows 下使用 WIC 读写，无第三方依赖）

## 构建（CLI）

```powershell
cmake -S . -B build-cli -G Ninja -DIMGPROC_BUILD_GUI=OFF
cmake --build build-cli
```

产物：`build-cli/imgproc.exe`

## 构建（GUI）

如果本机安装了 Qt6 或 Qt5（Widgets），可构建 GUI：`imgproc_gui.exe`

```powershell
cmake -S . -B build-gui -G Ninja -DIMGPROC_BUILD_GUI=ON -DQT_FORCE_MIN_CMAKE_VERSION_FOR_USING_QT="3.20" -DCMAKE_PREFIX_PATH="E:/Qt/6.10.2/mingw_64" -DCMAKE_C_COMPILER="E:/Qt/Tools/mingw1310_64/bin/gcc.exe" -DCMAKE_CXX_COMPILER="E:/Qt/Tools/mingw1310_64/bin/g++.exe"
cmake --build build-gui
```

如果双击运行报缺 DLL，可在 build 目录执行：

```powershell
cd build-gui
& "E:\Qt\6.10.2\mingw_64\bin\windeployqt.exe" .\imgproc_gui.exe
```

## 命令行说明

`imgproc.exe` 是命令行程序，双击会一闪而过属于正常现象。建议在项目目录打开 PowerShell 运行，例如：

```powershell
cd <repo-root>
.\build-cli\imgproc.exe in.png out.png --mode sobel --preblur --threshold 40
```

### 输出自动命名（避免覆盖）

当输出文件已存在且未指定 `--overwrite` 时，会自动在文件名里追加处理方法标签并避开重名；也可以用 `--tag` 强制总是追加标签。

示例：

```powershell
.\build-cli\imgproc.exe in.png out.png --mode sobel --preblur --threshold 40
.\build-cli\imgproc.exe in.png out.png --mode histeq
```

如果 `out.png` 已存在，会生成类似 `out_sobel_preblur_t40.png`、`out_histeq.png`（以及必要时 `..._1.png`）。

GUI 提供：选图、选择模式与参数、预览处理前/后、另存为（默认文件名带方法标签）。

## 用法

### 1) Sobel 边缘检测

```bash
imgproc.exe in.ppm out.pgm --mode sobel
imgproc.exe in.ppm out.pgm --mode sobel --threshold 40
imgproc.exe in.png out.png --mode sobel --preblur
```

### 2) 3x3 锐化

```bash
imgproc.exe in.ppm out.ppm --mode sharpen
imgproc.exe in.png out.png --mode sharpen
```

### 3) 反遮罩锐化（Unsharp Mask）

`--amount` 为百分比强度，默认 100（范围 0~300）；`--blur` 为 3x3 高斯模糊次数（范围 1~10），用于在高分辨率照片上增强效果。

```bash
imgproc.exe in.ppm out.ppm --mode unsharp --amount 200 --blur 3
imgproc.exe in.png out.png --mode unsharp --amount 200 --blur 3
```

### 4) 直方图均衡化（提升辨识度）

- 输入为灰度（PGM）时：对灰度做均衡化，输出 PGM
- 输入为彩色（PPM）时：对亮度 Y 通道做均衡化，再转回 RGB，输出 PPM

```bash
imgproc.exe in.pgm out.pgm --mode histeq
imgproc.exe in.ppm out.ppm --mode histeq
imgproc.exe in.ppm out_any --mode histeq --gray
imgproc.exe in.png out.png --mode histeq
```
