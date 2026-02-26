### Description
This program implements a [non-local means algorithm](https://en.wikipedia.org/wiki/Non-local_means#). It was used for stress testing a CPU and comparing efficiency of std::thread and OpenMP, as well as determining the optimal number of threads to spawn for processing 

It was determined that the optimal number of threads to spawn is equal to the number of threads your CPU can support - same as number of cores, or 2x the number of cores if CPU supports Intel Hyperthreading technology.

The program pads the image with borders on all sides, half the size of the patch rounded down. It is done to ensure that the denoising happens on the whole image. It is done because program scans the patch-sized area around each pixel (e.g. a 7x7 square, centered on teh current pixel, if patch size is set to 7), and because pixels around edges don't exist, it would crash due to a segfault. So, borders around edges are added, and filled with gray color. NOTE: The program does not crop the borders after finishing.


### Running
Example command:
```
bin\debug\NonLocalMeans.exe -i noisy_images\0.bmp -o denoised_images\0_13t8.bmp -h 50 -p 13 -a o -t 8`.
```
The program accepts images in .bmp and .png formats.


`-i` - input filename

`-o` - output filename

`-p` - patch size. The bigger it is - the longer it will take to process an image. Can be any odd integer, if set to 1, program does nothing. WARNING: increases computation time square-wise! 2x the patch size -> 4x the workload.
`-h` - a distance value. TODO

`-a` - "algorithm" that it uses. Can take the folloding values:
	- `s` - do all operations sequentially (no multithreading)
	- `t` - use C++ std::thread for multithreading
	- `o` - use OpenMP for multithreading

`-t` - number of threads. Program was tested with 1,2,4,8,16,32,64,128,256,512,1024 threads. This option does nothing if sequential algorithm is used.

The program works under Windows 10, on Intel Core i5 (8 threads).

### Building commands

This project is compiled using g++ included in [this specific version](https://github.com/brechtsanders/winlibs_mingw/releases/download/14.2.0posix-19.1.1-12.0.0-ucrt-r2/winlibs-x86_64-posix-seh-gcc-14.2.0-mingw-w64ucrt-12.0.0-r2.7z) of winlibs MinGW. The winlibs MinGW is provided by Brecht Sanders: https://github.com/brechtsanders/winlibs_mingw/

Debug:
```
g++ -g src/main.cpp -o bin/debug/NonLocalMeans.exe -fopenmp -Iinclude/stb-master
```