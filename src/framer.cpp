#include <iostream>
#include <vector>

using namespace std;

void print2DVector(vector<vector<unsigned char>> input2D)
{
	for(int row =0; row<size(input2D); row++)
	{
		for(int col =0; col < size(input2D[row]); col++)
		{
			cout << (int)input2D[row][col] << " ";
		}
		cout << endl;
	}
	cout << endl;
}

vector<vector<unsigned char>> addFrame2D(vector<vector<unsigned char>>& input_vector, int inputWidth, int inputHeight, int frameWidth, int frameHeight, int frameFill)
{
	int newHeight = (inputHeight+(frameHeight*2));
	int newWidth = (inputWidth+(frameWidth*2));
	cout << "Calculated framed height: " << newHeight << endl;
	cout << "Calculated framed width: " << newWidth << endl;
	// declare a new vector
	vector<vector<unsigned char>> out_vector(newHeight, vector<unsigned char>(newWidth,frameFill));
	print2DVector(out_vector);
	
	for(int row = 0; row<size(input_vector); row++)
	{
		for(int col = 0; col<size(input_vector[0]); col++)
		{
			out_vector[row+frameHeight][col+frameWidth] = input_vector[row][col];
		}
	}
	return out_vector;
}

void print1DVectorAs2D(vector<unsigned char> input2D, int tabSize)
{
	for(int row =0; row<(size(input2D)/tabSize); row++)
	{
		for(int col =0; col < tabSize; col++)
		{
			cout << (int)input2D[(row*tabSize+col)] << " ";
		}
		cout << endl;
	}
	cout << endl;
}

vector<unsigned char> addFrame1D(vector<unsigned char>& input_vector, int input_width, int frame_width, int frame_height, int frame_fill)
{
	int input_size = size(input_vector);
	int new_height = (input_size/input_width) + (2*frame_height);
	int new_width = input_width + (2*frame_width);
	
	vector<unsigned char> out_vector((new_height*new_width), frame_fill);
	print1DVectorAs2D(out_vector, new_width);
	
	//out_vector[4*input_width + 3] = input_vector[2*input_width+3];
	// for every row, calculated by dividing total size by width of one row
	for(int row =0; row<(size(input_vector)/input_width); row++)
	{
		for(int col =0; col < input_width; col++)
		{
			//cout << (int)input2D[(row*input_width+col)] << " ";
			out_vector[(row+frame_height)*(input_width+2*frame_width)+col+frame_width] = input_vector[row*input_width+col];
			
		}
	}
	return out_vector;
}


void print1DChannels(vector<unsigned char> input_vector, int input_width, int channels)
{
	for(int row =0; row<(size(input_vector)/(input_width*channels)); row++)
	{
		for(int col =0; col < input_width; col++)
		{
			cout << "( ";
			for(int ch = 0; ch < channels; ch++)
			{
				cout << (int)input_vector[(row*input_width+col)*channels+ch] << ",";
			}
			cout << ") ";
		}
		cout << endl;
	}
	cout << endl;
}

vector<unsigned char> addFrame1DChannels(vector<unsigned char> input_vector, int input_width, int channels, int frame_width, int frame_height, int frame_fill)
{
	int input_size = size(input_vector)/channels;
	int new_height = (input_size/input_width) + (2*frame_height);
	int new_width = (input_width + (2*frame_width));
	vector<unsigned char> out_vector((new_height*new_width), frame_fill);
	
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
	
	return out_vector;
}

int main(int argc, char** argv)
{
	//int frameHeight = to_int_type(argv[1]);
	//int frameWidth = to_int_type(argv[2]);
	
	//vector<vector<unsigned char>> input2D = {{3,3,3,3,3},{3,2,2,2,3},{3,2,1,2,3},{3,2,2,2,3},{3,3,3,3,3}};
	//print2DVector(input_vector);
	//vector<vector<unsigned char>> output2D = addFrame2D(input_vector, 5, 5, 10, 10, 0);
	//print2DVector(output_vector);
	
	//vector<unsigned char> input1D = {3,3,3,3,3,3,2,2,2,3,3,2,1,2,3,3,2,2,2,3,3,3,3,3,3};
	//print1DVectorAs2D(input1D, 5);
	//#define FRAMEWIDTH 1
	//#define FRAMEHEIGHT 5
	//#define INPUTWIDTH 5
	//vector<unsigned char> output1D = addFrame1D(input1D, INPUTWIDTH, FRAMEWIDTH, FRAMEHEIGHT, 0);
	//print1DVectorAs2D(output1D, 2*FRAMEWIDTH+INPUTWIDTH);
	
	//vector<unsigned char> inputCh = {255,255,255,250,250,250,200,200,200,195,195,195,175,175,175,160,160,160,150,150,150,120,120,120,110,110,110};
	
	
	#define FRAMEWIDTH 1
	#define FRAMEHEIGHT 1
	#define INPUTWIDTH 9
	#define CHANNELCOUNT 3
	vector<unsigned char> inputCh = {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,};
	print1DChannels(inputCh, INPUTWIDTH, CHANNELCOUNT);
	
	vector<unsigned char> outCh = addFrame1DChannels(inputCh, INPUTWIDTH, CHANNELCOUNT, FRAMEWIDTH, FRAMEHEIGHT, 0);
	print1DChannels(outCh, 2*FRAMEWIDTH+INPUTWIDTH, CHANNELCOUNT);
}