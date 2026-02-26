#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <string>
#include <thread>
#include <windows.h> // for QueryPerformanceCounter and QueryPerformanceFrequency
#include <omp.h>
#include <mutex>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION

#include <stb_image.h>
#include <stb_image_write.h>

#define CHANNEL_COUNT 3

//int actionCount = 0;
//std::mutex mtx;

// Load image into memory from filename
bool load_image(const std::string& filename, std::vector<unsigned char>& image, int& width, int& height, int& channels) {
	image.clear();
	// Do the loading
	unsigned char* img_data = stbi_load(filename.c_str(), &width, &height, &channels, 0);
	// Check if it loaded correctly
	if (!img_data) {
		std::cerr << "Error: Unable to load image!" << std::endl;
		return false;
	}
	// Move the image into the provided pointer
	image.assign(img_data, img_data + width * height * channels);
	stbi_image_free(img_data);
	// Declare success
	return true;
}

// Function to save an image
bool save_image(const std::string& filename, const std::vector<unsigned char>& image, int width, int height, int channels) {
	//std::cout << "Image size inside writer: " << width << "x" << height << std::endl;
	if (!stbi_write_png(filename.c_str(), width, height, channels, image.data(), width * channels)) {
		std::cerr << "Error: Unable to save image!" << std::endl;
		return false;
	}
	return true;
}

bool save_image_bmp(const std::string& filename, const std::vector<unsigned char>& image, int width, int height, int channels) {
	//std::cout << "Image size inside writer: " << width << "x" << height << std::endl;
	if (!stbi_write_bmp(filename.c_str(), width, height, channels, image.data())) {
		std::cerr << "Error: Unable to save image!" << std::endl;
		return false;
	}
	return true;
}

// Function to compute the squared Euclidean distance between two patches
double squared_distance(const std::vector<unsigned char>& patch1, const std::vector<unsigned char>& patch2, int patch_size) {
	double dist = 0.0;
	for (int i = 0; i < patch_size; i++) {
		dist += std::pow(patch1[i] - patch2[i], 2);
	}
	return dist;
}

void nlmeans_denoise_omp(const std::vector<unsigned char>& input_image,
						 std::vector<unsigned char>& output_image,
						 int width, int height, int channels,
						 int patch_size, double h, int num_threads) {
	output_image = input_image;
	int half_patch = patch_size / 2;

	#pragma omp parallel for num_threads(num_threads) schedule(dynamic)
	for (int y = half_patch; y < height - half_patch; ++y) {
		for (int x = half_patch; x < width - half_patch; ++x) {
			std::vector<double> weighted_sum(channels, 0.0);
			double sum_weights = 0.0;

			for (int dy = -half_patch; dy <= half_patch; ++dy) {
				for (int dx = -half_patch; dx <= half_patch; ++dx) {
					int neighbor_x = x + dx;
					int neighbor_y = y + dy;
					
					
					double dist = 0.0;
					for (int c = 0; c < channels; ++c) {
						int index1 = ((y * width + x) * channels + c);
						int index2 = ((neighbor_y * width + neighbor_x) * channels + c);
						dist += std::pow(input_image[index1] - input_image[index2], 2);
					}

					double weight = std::exp(-dist / (h * h));
					sum_weights += weight;

					for (int c = 0; c < channels; ++c) {
						weighted_sum[c] += weight * input_image[(neighbor_y * width + neighbor_x) * channels + c];
					}
				}
			}

			for (int c = 0; c < channels; ++c) {
				if (sum_weights > 0) {
					output_image[(y * width + x) * channels + c] = static_cast<unsigned char>(weighted_sum[c] / sum_weights);
				}
			}
		}
	}
}


// Function to apply the NL-means denoising algorithm (sequential version)
void nlmeans_denoise(const std::vector<unsigned char>& input_image,
					 std::vector<unsigned char>& output_image,
					 int width, int height, int channels,
					 int patch_size = 7, double h = 10.0) {
	int half_patch = patch_size / 2;
	//output_image = input_image;  // Keep the same size but will modify in place
	
	// For every pixel in the image
	for (int y = half_patch; y < height - half_patch; ++y) {
		for (int x = half_patch; x < width - half_patch; ++x) {
			
			// Sum of all colors
			std::vector<double> weighted_sum(channels, 0.0);
			double sum_weights = 0.0;
			
			// for every Main Pixel in the patch
			for (int dy = -half_patch; dy <= half_patch; ++dy) {
				for (int dx = -half_patch; dx <= half_patch; ++dx) {
					// obrain coordinates of Neighbor Pixel 
					int neighbor_x = x + dx;
					int neighbor_y = y + dy;
					
					// Calculate squared distance, for some reason without using the squared_distance() functions
					double dist = 0.0;
					for (int c = 0; c < channels; ++c) {
						int index1 = ((y * width + x) * channels + c);
						int index2 = ((neighbor_y * width + neighbor_x) * channels + c);
						dist += std::pow(input_image[index1] - input_image[index2], 2);
					}
					
					double weight = std::exp(-dist / (h * h));
					sum_weights += weight;
					
					for (int c = 0; c < channels; ++c) {
						weighted_sum[c] += weight * input_image[(neighbor_y * width + neighbor_x) * channels + c];
					}
				}
			}
			
			// Normalize the weights and assign to output image
			for (int c = 0; c < channels; ++c) {
				if (sum_weights > 0) {
					output_image[(y * width + x) * channels + c] = static_cast<unsigned char>(weighted_sum[c] / sum_weights);
				}
			}
			//actionCount++;
		}
	}
}

void nlmeans_denoise_worker(const std::vector<unsigned char>& input_image,
							std::vector<unsigned char>& output_image,
							int width, int height, int channels,
							int patch_size, double h,
							int start_y, int end_y) {
	int half_patch = patch_size / 2;
	//printf("Thread started working! Start: %d , end: %d\n",start_y,end_y);
	for (int y = start_y; y < end_y; ++y)
	{
		for (int x = half_patch; x < width - half_patch; ++x)
		{
			std::vector<double> weighted_sum(channels, 0.0);
			double sum_weights = 0.0;

			for (int dy = -half_patch; dy <= half_patch; ++dy) {
				for (int dx = -half_patch; dx <= half_patch; ++dx) {
					int neighbor_x = x + dx;
					int neighbor_y = y + dy;

					// Ensure neighbor_x and neighbor_y are within bounds
					if (neighbor_x < 0 || neighbor_x >= width || neighbor_y < 0 || neighbor_y >= height)
						continue; // Skip out-of-bounds neighbors

					double dist = 0.0;
					for (int c = 0; c < channels; ++c) {
						int index1 = ((y * width + x) * channels + c);
						int index2 = ((neighbor_y * width + neighbor_x) * channels + c);
						dist += std::pow(input_image[index1] - input_image[index2], 2);
					}

					double weight = std::exp(-dist / (h * h));
					sum_weights += weight;

					for (int c = 0; c < channels; ++c) {
						weighted_sum[c] += weight * input_image[(neighbor_y * width + neighbor_x) * channels + c];
					}
				}
			}

			for (int c = 0; c < channels; ++c) {
				if (sum_weights > 0) {
					output_image[(y * width + x) * channels + c] = static_cast<unsigned char>(weighted_sum[c] / sum_weights);
				}
			}
			//mtx.lock();
			//actionCount++;
			//mtx.unlock();
		}
	}
}


void nlmeans_denoise_mt(const std::vector<unsigned char>& input_image,
						std::vector<unsigned char>& output_image,
						int width, int height, int channels,
						int patch_size, double h, int num_threads)
{
	output_image = input_image;
	std::vector<std::thread> threads;
	int chunk_size = height / num_threads;

	for (int t = 0; t < num_threads; t++)
	{
		int start_y = t * chunk_size;
		int end_y = (t == num_threads - 1) ? height : (t + 1) * chunk_size;
		threads.emplace_back(nlmeans_denoise_worker, std::cref(input_image), std::ref(output_image),width, height, channels, patch_size, h, start_y, end_y);
	}
	//printf("Thread starter:\n num_threads");
	
	for (auto& thread : threads)
	{
		thread.join();
	}
}

void print1DChannels(std::vector<unsigned char> input_vector, int input_width, int channels)
{
	for(int row =0; row<(size(input_vector)/(input_width*channels)); row++)
	{
		for(int col =0; col < input_width; col++)
		{
			std::cout << "( ";
			for(int ch = 0; ch < channels; ch++)
			{
				std::cout << (int)input_vector[(row*input_width+col)*channels+ch] << ",";
			}
			std::cout << ") ";
		}
		std::cout << std::endl;
	}
	std::cout << std::endl;
}

std::vector<unsigned char> addFrame1DChannels(std::vector<unsigned char> input_vector, int input_width, int channels, int frame_width, int frame_height, int frame_fill)
{
	std::cout << "Input size: " << size(input_vector) << std::endl;
	std::cout << "Input width: " << input_width << std::endl;
	std::cout << "Input height: " << size(input_vector)/channels/input_width << std::endl;
	
	int input_size = size(input_vector)/channels;
	int new_height = (input_size/input_width) + (2*frame_height);
	int new_width = (input_width + (2*frame_width));
	std::vector<unsigned char> out_vector((new_height*new_width)*channels, frame_fill);
	
	
	std::cout << "New height: " << new_height << std::endl;
	std::cout << "New width: " << new_width << std::endl;
	
	for(int row =0; row<(size(input_vector)/(input_width*channels)); row++)
	{
		for(int col =0; col < input_width; col++)
		{
			for(int ch = 0; ch < channels; ch++)
			{
				out_vector[((row+frame_height)*(input_width+2*frame_width)+(col+frame_width))*channels + ch] = input_vector[(row*input_width+col)*channels+ch];
			}
		}
	}
	//print1DChannels(out_vector, new_width, channels);
	return out_vector;
}

std::vector<unsigned char> averageColor(std::vector<unsigned char> input_image, int channels)
{
	std::vector<double> allSum(channels, 0.0);
	return {0,0,0};
}

int main(int argc, char* argv[]) {
	/*if (argc != 5) {
		std::cerr << "Usage: nlmeans.exe -i input_image.png -o output_image.png" << std::endl;
		return 1;
	}*/

	std::string input_file;
	std::string output_file;

	int patch_size = 5, thread_count = 0;
	double h = 50;
	char choice = 's';

 	unsigned __int64 denoise_time_start, denoise_time_stop, disk_time_start, disk_time_stop, cpuFreqHz;
	double denoise_time, disk_time;
	QueryPerformanceFrequency(reinterpret_cast<LARGE_INTEGER*> (&cpuFreqHz));

	// Parse the command line options
	for (int i = 1; i < argc; i++) {
		if (std::string(argv[i]) == "-i") {
			input_file = argv[i + 1];
		}
		if (std::string(argv[i]) == "-o") {
			output_file = argv[i + 1];
		}
		if (std::string(argv[i]) == "-p") {
			patch_size = atoi(argv[i + 1]);
		}
		if (std::string(argv[i]) == "-h") {
			h = atoi(argv[i + 1]);
		}
		if (std::string(argv[i]) == "-a") {
			choice = argv[i + 1][0];
		}
		if (std::string(argv[i]) == "-t") {
			thread_count = atoi(argv[i + 1]);
		}
	}
	
	int width, height, channels;
	std::vector<unsigned char> input_image;
	std::vector<unsigned char> output_image;
	
	//printf("Confirm startup - Press Enter."); getchar();
	std::cout << "Image denoising started..." << std::endl;
	// Load image from file into the vector
	QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*> (&disk_time_start));
	if (!load_image(input_file, input_image, width, height, channels)) {
		return 1;
	}
	QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*> (&disk_time_stop));
	disk_time = ((static_cast<long double> (disk_time_stop - disk_time_start)) / (cpuFreqHz));
	
	std::cout << "Choice: " << choice << std::endl;
	input_image = addFrame1DChannels(input_image, width, CHANNEL_COUNT, patch_size/2, patch_size/2, 127);
	output_image = input_image;
	if(choice=='s')
	{
		QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*> (&denoise_time_start));
		
		nlmeans_denoise(input_image, output_image, (width+(patch_size/2*2)), (height+(patch_size/2*2)), channels, patch_size, h);
		
		QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*> (&denoise_time_stop));
	}
	else if(choice=='t')
	{
		QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*> (&denoise_time_start));
		
		nlmeans_denoise_mt(input_image, output_image, (width+(patch_size/2*2)), (height+(patch_size/2*2)), channels, patch_size, h, thread_count);
		
		QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*> (&denoise_time_stop));
	}
	else if(choice=='o')
	{
		QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*> (&denoise_time_start));
		
		nlmeans_denoise_omp(input_image, output_image, (width+(patch_size/2*2)), (height+(patch_size/2*2)), channels, patch_size, h, thread_count);
		
		QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*> (&denoise_time_stop));
	}
	
	denoise_time = ((static_cast<long double> (denoise_time_stop - denoise_time_start)) / (cpuFreqHz));
	
	
	
	QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*> (&disk_time_start));
	if (!save_image_bmp(output_file, output_image, (width+(patch_size/2*2)), (height+(patch_size/2*2)), CHANNEL_COUNT)) {
		return 1;
	}
	QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*> (&disk_time_stop));
	
	disk_time += ((static_cast<long double> (disk_time_stop - disk_time_start)) / (cpuFreqHz));
	
	std::cout << "Image denoising complete!" << std::endl;
	std::cout << "Time spent: " << denoise_time << " [sec]\n" << std::endl;
	std::cout << "Disk time: " << disk_time << " [sec]\n" << std::endl;

	return 0;
}
