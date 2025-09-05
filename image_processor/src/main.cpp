#include <iostream>
#include <fstream>
#include <cmath>
#include <cstring>
#include <getopt.h>
#include <regex>

#pragma pack(push, 1)

typedef struct {
	unsigned short signature;
	unsigned int filesize;
	unsigned short reserved1;
	unsigned short reserved2;
	unsigned int pixelArrOffset;
} BitmapFileHeader;

typedef struct {
	unsigned int headerSize;
	unsigned int width;
	unsigned int height;
	unsigned short planes;
	unsigned short bitsPerPixel;
	unsigned int compression;
	unsigned int imageSize;
	unsigned int xPixelsPerMeter;
	unsigned int yPixelsPerMeter;
	unsigned int colorsInColorTable;
	unsigned int importantColorCount;
} BitmapInfoHeader; 

typedef struct{
	unsigned char b;
	unsigned char g;
	unsigned char r;
}Rgb;

#pragma pack(pop)

static struct option keys[] = {
	{"help", no_argument, 0, 'h'},
	{"output", required_argument, 0, 'o'},
	{"input", required_argument, 0, 'i'},
	{"info", no_argument, 0, 'd'},
	{"rect", no_argument, 0, 'r'},
	{"hexagon", no_argument, 0, 'x'},
	{"copy", no_argument, 0, 'c'},
	{"left_up", required_argument, 0, 'u'},
	{"right_down", required_argument, 0, 'q'},
	{"thickness", required_argument, 0, 'w'},
	{"color", required_argument, 0, 'z'},
	{"fill", no_argument, 0, 'f'},
	{"fill_color", required_argument, 0, 'g'},
	{"center", required_argument, 0, 'm'},
	{"radius", required_argument, 0, 'l'},
	{"dest_left_up", required_argument, 0, 'v'},
	{"contrast", no_argument, 0, 'n'},
	{"alpha", required_argument, 0, 'a'},
	{"beta", required_argument, 0, 'b'},
	{0, 0, 0, 0}
};

static struct option selectAction[] = {
	{"help", no_argument, 0, 'h'},
	{"output", required_argument, 0, 'o'},
	{"input", required_argument, 0, 'i'},
	{"info", no_argument, 0, 'd'},
	{"rect", no_argument, 0, 'r'},
	{"hexagon", no_argument, 0, 'x'},
	{"copy", no_argument, 0, 'c'},
	{"contrast", no_argument, 0, 'n'},
	{0, 0, 0, 0}
};

static struct option rectKeys[] = {
	{"left_up", required_argument, 0, 'u'},
	{"right_down", required_argument, 0, 'd'},
	{"thickness", required_argument, 0, 't'},
	{"color", required_argument, 0, 'c'},
	{"fill", no_argument, 0, 'f'},
	{"fill_color", required_argument, 0, 'g'},
	{0, 0, 0, 0}
};

static struct option hexagonKeys[] = {
	{"center", required_argument, 0, 'm'},
	{"radius", required_argument, 0, 'r'},
	{"thickness", required_argument, 0, 't'},
	{"color", required_argument, 0, 'c'},
	{"fill", no_argument, 0, 'f'},
	{"fill_color", required_argument, 0, 'g'},
	{0, 0, 0, 0}
};

static struct option copyKeys[] = {
	{"left_up", required_argument, 0, 'l'},
	{"right_down", required_argument, 0, 'r'},
	{"dest_left_up", required_argument, 0, 'd'},
	{0, 0, 0, 0}
};

static struct option contrastKeys[] = {
	{"alpha", required_argument, 0, 'a'},
	{"beta", required_argument, 0, 'b'},
	{0, 0, 0, 0}
};

float get_max(float a, float b, float c){
	float max = a;
	if(b > max) max = b;
	if(c > max) max = c;
	return max;
}

float get_min(float a, float b, float c){
	float min = a;
	if(b < min) min = b;
	if(c < min) min = c;
	return min;
}

void getContrast(Rgb &pixel, float alpha, int beta){
	int R = static_cast<int>(static_cast<int>(pixel.r)*alpha + beta);
	int G = static_cast<int>(static_cast<int>(pixel.g)*alpha + beta);
	int B = static_cast<int>(static_cast<int>(pixel.b)*alpha + beta);
	if(R > 255) pixel.r = 255;
	else if(R < 0) pixel.r = 0;
	else if(1) pixel.r = R;
	if(G > 255) pixel.g = 255;
	else if(G < 0) pixel.g = 0;
	else if(1) pixel.g = G;
	if(B> 255) pixel.b = 255;
	else if(B < 0) pixel.b = 0;
	else if(1) pixel.b = B;
}

bool isBMP(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
		return false;
    }
    char header[2];
    file.read(header, 2);
    bool isBmp = (header[0] == 'B' && header[1] == 'M');
    file.close();
    return isBmp;
}

bool readBmp(std::string fileName, BitmapFileHeader &header,
             BitmapInfoHeader &infoHeader, Rgb** &pixelArray){
	std::fstream file(fileName, std::ios::binary | std::ios::in);
	try{
		if(file.is_open() == false) return false;
		file.read(reinterpret_cast<char*>(&header), sizeof(BitmapFileHeader));
		file.read(reinterpret_cast<char*>(&infoHeader), sizeof(BitmapInfoHeader));
		int rowSize = ((infoHeader.width * sizeof(Rgb)) + 3) & (~3);
		pixelArray = new Rgb*[infoHeader.height];
		for(int i = infoHeader.height - 1; i >= 0; i--){
			pixelArray[i] = new Rgb[infoHeader.width];
			file.read(reinterpret_cast<char*>(pixelArray[i]), rowSize);
		}
		file.close();
	} catch(const std::bad_alloc& a){
		return false;
	}
	if(isBMP(fileName) == false) return false;
	return true;
}

void writeBmp(std::string fileName, BitmapFileHeader &header,
              BitmapInfoHeader &infoHeader, Rgb** &pixelArray){
	std::fstream file(fileName, std::ios::binary | std::ios::out);
	file.write(reinterpret_cast<char*>(&header), sizeof(BitmapFileHeader));
	file.write(reinterpret_cast<char*>(&infoHeader), sizeof(BitmapInfoHeader));
	int rowSize = ((infoHeader.width * sizeof(Rgb)) + 3) & (~3);
	for(int i = infoHeader.height - 1; i >= 0; i--){
		file.write(reinterpret_cast<char*>(pixelArray[i]), rowSize);
	}
	file.close();
}

bool checkValidCoord(int& x, int& y, BitmapInfoHeader &infoHeader){
	if(static_cast<unsigned int>(x) >= infoHeader.width || x < 0) return false;
	if(static_cast<unsigned int>(y) >= infoHeader.height || y < 0) return false;
	return true;
}

void getRgb(std::string &color, int* arrayRgb){
	char colorRgb[color.size()+1];
	char* pointer;
	strcpy(colorRgb, color.c_str());
	pointer = strtok(colorRgb, ".");
	arrayRgb[0] = atoi(pointer);
	pointer = strtok(NULL, ".");
	arrayRgb[1] = atoi(pointer);
	pointer = strtok(NULL, ".");
	arrayRgb[2] = atoi(pointer);
}

void drawCircle(int& x, int& y, int thickness, std::string& color,
                Rgb** &pixelArray, BitmapInfoHeader &infoHeader){
    int r = thickness / 2;
    int arrayRgb[3];
    getRgb(color, arrayRgb); 
    if(r < 1){ 
		if(checkValidCoord(x, y, infoHeader)){
        	pixelArray[y][x].r = arrayRgb[0];
        	pixelArray[y][x].g = arrayRgb[1]; 
        	pixelArray[y][x].b = arrayRgb[2];
		} 
        return; 
    }
    int xc = r;
    int yc = 0;
    int P = 1 - r;
    while (xc >= yc) {
		int xMinusXC  = x - xc;
		int xPlusXC = x + xc;
		int yPlusYC = y + yc;
		int yMinusYC = y - yc;
		int yPlusXC = y + xc;
		int xPlusYC = x + yc;
		int xMinusYC  = x - yc;
		int yMinusXC = y - xc;
        for (int i = xMinusXC; (i <= xPlusXC)&&(i < static_cast<int>(infoHeader.width)); i++) {
            if ((yPlusYC >= 0)&&(i >= 0)&&(yPlusYC < static_cast<int>(infoHeader.height))){
                pixelArray[yPlusYC][i].r = arrayRgb[0];
				pixelArray[yPlusYC][i].g = arrayRgb[1];
				pixelArray[yPlusYC][i].b = arrayRgb[2];
            }
            if ((yMinusYC >= 0)&&(i >= 0)&&(yMinusYC < static_cast<int>(infoHeader.height))) {
                pixelArray[yMinusYC][i].r = arrayRgb[0];
				pixelArray[yMinusYC][i].g = arrayRgb[1];
				pixelArray[yMinusYC][i].b = arrayRgb[2];
            }
        }
        for (int i = xMinusYC; (i <= xPlusYC)&&(i < static_cast<int>(infoHeader.width)); i++) {
    		if ((yPlusXC >= 0)&&(i >= 0)&&(yPlusXC < static_cast<int>(infoHeader.height))) {
        		pixelArray[yPlusXC][i].r = arrayRgb[0];
        		pixelArray[yPlusXC][i].g = arrayRgb[1];
       			pixelArray[yPlusXC][i].b = arrayRgb[2];
    		}
    		if ((yMinusXC >= 0)&&(i >= 0)&&(yMinusXC < static_cast<int>(infoHeader.height))) {
        		pixelArray[yMinusXC][i].r = arrayRgb[0];
        		pixelArray[yMinusXC][i].g = arrayRgb[1];
       			pixelArray[yMinusXC][i].b = arrayRgb[2];
    		}
		}
		yc++;
		if (P <= 0) {
    		P = P + 2 * yc + 1;
		} else {
    		xc--;
    		P = P + 2 * (yc - xc) + 1;
		}
	}
}

void drawLine(int firstX, int firstY, int secondX, int secondY, int thickness, 
              std::string& color, Rgb** &pixelArray, BitmapInfoHeader &infoHeader){
    int dx = abs(secondX - firstX);
    int dy = abs(secondY - firstY);
    int sx = firstX < secondX ? 1 : -1;
    int sy = firstY < secondY ? 1 : -1;
    int err = dx - dy;
    int x = firstX;
    int y = firstY;
    while(x != secondX || y != secondY){
        drawCircle(x, y, thickness, color, pixelArray, infoHeader);
        int err2 = 2 * err;
        if(err2 > -dy){
            err -= dy;
            x += sx;
        }
        if(err2 < dx){
            err += dx;
            y += sy;
        }
    }
	drawCircle(secondX, secondY, thickness, color, pixelArray, infoHeader);
}

void fillRect(int leftX, int leftY, int rightX, int rightY, int thickness, Rgb** &pixelArray, std::string &fillColor, BitmapInfoHeader &infoHeader){
	int arrayFillRgb[3];
	getRgb(fillColor, arrayFillRgb);
	for(int i = leftX; i <= rightX; i++){
		for(int k = leftY; k <= rightY; k++){
			if(checkValidCoord(i, k, infoHeader)){
				pixelArray[k][i].r = arrayFillRgb[0];
				pixelArray[k][i].g = arrayFillRgb[1];
				pixelArray[k][i].b = arrayFillRgb[2];
			}
		}
	}
}


bool isPointInsideHexagon(int coordArray[6][2], int x, int y) {
    int count = 0;
    int x1, x2, y1, y2;
    for (int i = 0; i < 6; i++) {
        x1 = coordArray[i][0];
        y1 = coordArray[i][1];
        x2 = coordArray[(i + 1) % 6][0];
        y2 = coordArray[(i + 1) % 6][1];
        if (((y1 > y) != (y2 > y)) &&
            (x < (x2 - x1) * (y - y1) / (y2 - y1) + x1))
            count++;
    }
	return (count % 2 == 1);
}

void fillHexagon(int x, int y, int radius, int coordArray[6][2], std::string fillColor, Rgb** &pixelArray, BitmapInfoHeader &infoHeader){
	int leftX = x - radius;
	int leftY = y - round((float)radius*(sqrt(3)/2));
	int rightX = x + radius;
	int rightY = y + round((float)radius*(sqrt(3)/2));
	int arrayFillRgb[3];
	getRgb(fillColor, arrayFillRgb);
	for(int i = leftX; i <= rightX; i++){
		for(int k = leftY; k <= rightY; k++){
			if(checkValidCoord(i, k, infoHeader)){
				if(isPointInsideHexagon(coordArray, i, k)){
					pixelArray[k][i].r = arrayFillRgb[0];
					pixelArray[k][i].g = arrayFillRgb[1];
					pixelArray[k][i].b = arrayFillRgb[2];
				}
			}
		}
	}
}

void drawRect(int leftX, int leftY, int rightX, int rightY, int thickness,
              std::string& color, bool fill, std::string fillColor, Rgb** &pixelArray, BitmapInfoHeader &infoHeader){
	if(fill == true) fillRect(leftX, leftY, rightX, rightY, thickness, pixelArray, fillColor, infoHeader);
	drawLine(leftX, leftY, rightX, leftY, thickness, color, pixelArray, infoHeader);
	drawLine(rightX, leftY, rightX, rightY, thickness, color, pixelArray, infoHeader);
	drawLine(leftX, rightY, rightX, rightY, thickness, color, pixelArray, infoHeader);
	drawLine(leftX, leftY, leftX, rightY, thickness, color, pixelArray, infoHeader);
}

void drawHexagon(int x, int y, int radius, int thickness, std::string& color,
                 bool fill, std::string fillColor, Rgb** &pixelArray, BitmapInfoHeader &infoHeader){
	int coordArray[6][2];
	coordArray[0][0] = x+radius;
	coordArray[0][1] = y;
	coordArray[1][0] = x+radius/2;
	coordArray[1][1] = y-round((float)radius*(sqrt(3)/2));
	coordArray[2][0] = x-radius/2;
	coordArray[2][1] = y-round((float)radius*(sqrt(3)/2));
	coordArray[3][0] = x-radius;
	coordArray[3][1] = y;
	coordArray[4][0] = x-radius/2;
	coordArray[4][1] = y+round((float)radius*(sqrt(3)/2));
	coordArray[5][0] = x+radius/2;
	coordArray[5][1] = y+round((float)radius*(sqrt(3)/2));
	if(fill == true) fillHexagon(x, y, radius, coordArray, fillColor, pixelArray, infoHeader);
	for(int i = 0; i <= 5; i++){
		if(i !=5 ) drawLine(coordArray[i][0], coordArray[i][1], coordArray[i+1][0], coordArray[i+1][1],
							thickness, color, pixelArray, infoHeader);
		else drawLine(coordArray[i][0], coordArray[i][1], coordArray[0][0], coordArray[0][1],
				 	  thickness, color, pixelArray, infoHeader);
	}
};

void copyArea(int leftX, int leftY, int rightX, int rightY, int x, int y,
			  Rgb** &pixelArray, BitmapInfoHeader &infoHeader){
	if(checkValidCoord(leftX, leftY, infoHeader) == 0) return;
	if(checkValidCoord(rightX, rightY, infoHeader)== 0) return;
	Rgb copiedPixels[rightY-leftY+1][rightX-leftX+1];
	for(int i = 0; i < rightY - leftY; i++){
		for(int k = 0; k < rightX - leftX; k++){
			copiedPixels[i][k] = pixelArray[i+leftY][k+leftX];
		}
	}
	for(int i = 0; i < rightY - leftY; i++){
		for(int k = 0; k < rightX - leftX; k++){
			int kPlusX = k + x;
			int iPlusY = i + y;
			if(checkValidCoord(kPlusX, iPlusY, infoHeader)) pixelArray[i+y][k+x] = copiedPixels[i][k];
		}
	}
}

bool convertCoords(std::string stringCoords, int &x, int &y){
	if(!std::regex_match(stringCoords.c_str(), std::regex("(-?[0-9]+).(-?[0-9]+)"))) return false;
	x = atoi(stringCoords.c_str());
	int i = 0;
	while(true){
		if(stringCoords[i] == '.') break;
		i++;
	}
	y = atoi(i + 1 + stringCoords.c_str());
	return true;
}

bool checkValidName(std::string name){
	return(std::regex_match(name, std::regex("((./)||((\\w+/)+))?(\\w+).(\\w+)")));
}

void description(){
	std::cout << "Course work for option 4.9, created by Ivan Lodygin." << std::endl;
}

void outputHelp(){
	std::cout << "Help: данная программа предназначена для обработки BMP изображения." << std::endl <<
				 "Последним аргументом нужно подать имя входного BMP файла. Имя файла, куда нужно поместить итоговое изображения задётся с помощью ключа --output(по умолчанию out.bmp)" << std::endl <<
				 "С помощью ключа --info можно получить подробную информацию о BMP изображении" << std::endl << std::endl <<
				  "С помощью данной программы можно нарисовать прямоугольник(ключ --rect)." << std::endl <<
				  "Он определяется:" << std::endl <<
				  "1) Координатами левого верхнего угла. Флаг `--left_up`, значение задаётся в формате `left.up`, где left – координата по x, up – координата по y." << std::endl <<
				  "2) Координатами правого нижнего угла.Флаг `--right_down`, значение задаётся в формате `right.down`, где right – координата по x, down – координата по y." << std::endl <<
				  "3) Толщиной линий. Флаг `--thickness`. На вход принимает число больше 0" << std::endl <<
				  "4) Цветом линий. Флаг `--color` (цвет задаётся строкой `rrr.ggg.bbb`, где rrr/ggg/bbb – числа, задающие цветовую компоненту." << std::endl <<
				  "5) Прямоугольник может быть залит или нет. Флаг `--fill`. Работает как бинарное значение: флага нет – false , флаг есть – true." << std::endl <<
				  "6) Цветом которым он залит, если пользователем выбран залитый. Флаг `--fill_color` (работает аналогично флагу `--color`)" << std::endl << std::endl <<
				  "Также с помощью данной программы можно нарисовать шестиугольник(ключ --hexagon)." << std::endl <<
				  "Он определяется:" << std::endl <<
				  "1) Координатами его центра и радиусом в который он вписан. Флаги `--center` и `--radius`. Значение флаг `--center` задаётся в формате `x.y`, где x – координата по оси x, y – координата по оси y. Флаг `--radius` На вход принимает число больше 0." << std::endl <<
                  "2) Толщиной линий. Флаг `--thickness`. На вход принимает число больше 0." << std::endl <<
				  "3) Цветом линий. Флаг `--color` (цвет задаётся строкой `rrr.ggg.bbb`, где rrr/ggg/bbb – числа, задающие цветовую компоненту. пример `--color 255.0.0` задаёт красный цвет)." << std::endl <<
				  "4) Шестиугольник может быть залит или нет. Флаг `--fill`. Работает как бинарное значение: флага нет – false , флаг есть – true." << std::endl <<
                  "5) Цветом которым залит шестиугольник, если пользователем выбран залитый. Флаг `--fill_color` (работает аналогично флагу `--color`)" << std::endl << std::endl <<
				  "Кроме того с помощью данной программы можно скопировать область в другое место изображения(флаг --copy):" << std::endl <<
				  "Функционал определяется:" << std::endl <<
				  "1) Координатами левого верхнего угла области-источника. Флаг `--left_up`, значение задаётся в формате `left.up`, где left – координата по x, up – координата по y." << std::endl <<
				  "2) Координатами правого нижнего угла области-источника. Флаг `--right_down`, значение задаётся в формате `right.down`, где right – координата по x, down – координата по y." << std::endl <<
                  "3) Координатами левого верхнего угла области-назначения. Флаг `--dest_left_up`, значение задаётся в формате `left.up`, где left – координата по x, up – координата по y." << std::endl;
}

void outputInfo(BitmapInfoHeader &infoHeader){
	printf("BMP file info:\n1) Разрешение файла %dx%d.\n", infoHeader.width, infoHeader.height);
	printf("2) Размер файла: %d байтов\n", infoHeader.imageSize);
	printf("3) Глубина изображения: %d\n", infoHeader.bitsPerPixel);
	printf("4) Количестов цветовых плоскостей: %d\n", infoHeader.planes);
}

void processRectCommand(BitmapInfoHeader &infoHeader, Rgb** &pixelArray, int argc, char* argv[]){
	int opt;
	int keyIndex;
	int leftX = -1;
	int leftY = -1;
	int rightX = -1;
	int rightY = -1;
	int thickness = -1;
	std::string color = "";
	std::string fillColor = "";
	bool fill = false;
	while(true){
		opt = getopt_long(argc, argv, "", rectKeys, &keyIndex);
		if(opt == -1){
			opt = 0;			
			break;
		}
		switch(opt){
			case 'u':
				convertCoords(optarg, leftX, leftY);
				break;
			case 'd':
				convertCoords(optarg, rightX, rightY);
				break;
			case 't':
				if(std::regex_match(optarg, std::regex("([0-9]+)"))) thickness = atoi(optarg);
				break;
			case 'c':
				if(std::regex_match(optarg, std::regex
				("(25[0-5]|2[0-4][0-9]|[01]?[0-9]?[0-9]).(25[0-5]|2[0-4][0-9]|[01]?[0-9]?[0-9]).(25[0-5]|2[0-4][0-9]|[01]?[0-9]?[0-9])")))
					color = optarg;
				break;
			case 'f':
				fill = true;
				break;
			case 'g':
				if(std::regex_match(optarg, std::regex
				("(25[0-5]|2[0-4][0-9]|[01]?[0-9]?[0-9]).(25[0-5]|2[0-4][0-9]|[01]?[0-9]?[0-9]).(25[0-5]|2[0-4][0-9]|[01]?[0-9]?[0-9])")))
					fillColor = optarg;
				break;
		}
	}
	if(leftX == -1 || leftY == -1 || rightX == -1 || rightY == -1 || thickness == -1 || color == ""){
		std::cout << "Invalid data" << std::endl;
		exit(41);
		return;
	}
	if(fill == true && fillColor == ""){
		std::cout << "Invalid data" << std::endl;
		exit(41);
		return;
	}
	if(leftX > rightX){
		int var = rightX;
		rightX = leftX;
		leftX = var;
	}
	if(leftY > rightY){
		int var = rightY;
		rightY = leftY;
		leftY = var;
	}
	drawRect(leftX, leftY, rightX, rightY, thickness, color, fill, fillColor, pixelArray, infoHeader);
}

void processHexCommand(BitmapInfoHeader &infoHeader, Rgb** &pixelArray, int argc, char* argv[]){
	int opt;
	int keyIndex;
	int x = -1;
	int y = -1;
	int radius = -1;
	int thickness = -1;
	std::string color = "";
	std::string fillColor = "";
    bool fill = false;
	while(true){
		opt = getopt_long(argc, argv, "", hexagonKeys, &keyIndex);
		if(opt == -1){
			opt = 0;
			break;
		}
		switch(opt){
			case 'm':
				convertCoords(optarg, x, y);
				break;
			case 'r':
				if(std::regex_match(optarg, std::regex("([0-9]+)"))) radius = atoi(optarg);
				break;
			case 't':
				if(std::regex_match(optarg, std::regex("([0-9]+)"))) thickness = atoi(optarg);
				break;
			case 'c':
				if(std::regex_match(optarg,std::regex
				("(25[0-5]|2[0-4][0-9]|[01]?[0-9]?[0-9]).(25[0-5]|2[0-4][0-9]|[01]?[0-9]?[0-9]).(25[0-5]|2[0-4][0-9]|[01]?[0-9]?[0-9])")))
					color = optarg;
				break;
			case 'f':
				fill = true;
				break;
			case 'g':
				if(std::regex_match(optarg,std::regex
				("(25[0-5]|2[0-4][0-9]|[01]?[0-9]?[0-9]).(25[0-5]|2[0-4][0-9]|[01]?[0-9]?[0-9]).(25[0-5]|2[0-4][0-9]|[01]?[0-9]?[0-9])")))
					fillColor = optarg;
				break;
		}
	}
	if(x == -1 || y == -1 || radius == -1 || thickness == -1 || color == ""){
		std::cout << "Invalid data" << std::endl;
		exit(41);
		return;
	}
	if(fill == true && fillColor == ""){
		std::cout << "Invalid data" << std::endl;
		exit(41);
		return;
	}
	drawHexagon(x, y, radius, thickness, color, fill, fillColor, pixelArray, infoHeader);
}

bool findUnknownKey(int argc, char *argv[]){
	int keyIndex;
	int opt;
	char** argvCopy = new char*[argc];
    for (int i = 0; i < argc; ++i) {
        size_t len = strlen(argv[i]) + 1;
        argvCopy[i] = new char[len];
        strncpy(argvCopy[i], argv[i], len);
    }
	while(true){
		opt = getopt_long(argc, argvCopy, "io:h", keys, &keyIndex);
		if(opt == -1){
			opt = 0;
			break;
		}
		switch(opt){
			case '?':
				optind = 1;
				return true;
				break;
		}
	}
	optind = 1;
	return false;
}

void processCopyCommand(BitmapInfoHeader &infoHeader, Rgb** &pixelArray, int argc, char* argv[]){
	int opt;
	int keyIndex;
	int leftX = -1;
	int leftY = -1;
	int rightX = -1;
	int rightY = -1;
	int x = -1;
	int y = -1;
	while(true){
		opt = getopt_long(argc, argv, "", copyKeys, &keyIndex);
		if(opt == -1){
			opt = 0;
			break;
		}
		switch(opt){
			case 'l':
				convertCoords(optarg, leftX, leftY);
				break;
			case 'r':
				convertCoords(optarg, rightX, rightY);
				break;
			case 'd':
				convertCoords(optarg, x, y);
				break;
		}
		}
		if(x == -1 || y == -1 || leftX == -1 || leftY == -1 || rightX == -1 || rightY == -1){
			std::cout << "Invalid data" << std::endl;
			exit(41);
			return;
		}
		if(leftX > rightX){
			int var = rightX;
			rightX = leftX;
			leftX = var;
		}
		if(leftY > rightY){
			int var = rightY;
			rightY = leftY;
			leftY = var;
		}
		copyArea(leftX, leftY, rightX, rightY, x, y, pixelArray, infoHeader);
}

void processContrast(BitmapInfoHeader &infoHeader, Rgb** &pixelArray, int argc, char* argv[]){
	float alpha;
	int beta;
	int opt;
	int keyIndex;
	while(true){
		opt = getopt_long(argc, argv, "", contrastKeys, &keyIndex);
		if(opt == -1){
			opt = 0;
			break;
		}
		switch(opt){
			case 'a':
				alpha = std::stof(optarg);
				break;
			case 'b':
				beta = atoi(optarg);
				break;
		}
	}
	for(int i = 0; i < static_cast<int>(infoHeader.width); i++){
		for(int k = 0; k < static_cast<int>(infoHeader.height); k++){
			getContrast(pixelArray[k][i], alpha, beta);
		}
	}
}

bool processCommand(BitmapFileHeader& header, BitmapInfoHeader &infoHeader, Rgb** &pixelArray, int argc, char* argv[], std::string &outputName, std::string &inputName){
	int opt;
	int keyIndex;
	opterr = 0;
	bool validFileName = false;
	bool rect = false;
	bool hexagon = false;
	bool copy = false;
	bool contrast = false;
	bool printInfo = false;
	int count = 0;
	char** argvCopy = new char*[argc];
    for (int i = 0; i < argc; ++i) {
        size_t len = strlen(argv[i]) + 1;
        argvCopy[i] = new char[len];
        strncpy(argvCopy[i], argv[i], len);
    }
	if(argc == 1) outputHelp();
	while(true){
		opt = getopt_long(argc, argvCopy, "ho:irxc", selectAction, &keyIndex);
		if(opt == -1){
			opt = 0;
			break;
		}
		switch(opt){
			case 'h':
				outputHelp();
				break;
			case 'o':
				if(checkValidName(optarg)) outputName = optarg;
				break;
			case 'i':
				if(checkValidName(optarg)){
					if(readBmp(optarg, header, infoHeader, pixelArray)) validFileName = true;
					inputName = optarg;
				}
				break;
			case 'd':
				printInfo = true;
				break;
			case 'r':
				rect = true;
				count++;
				break;
			case 'x':
				hexagon = true;
				count++;
				break;
			case 'c':
				copy = true;
				count++;
				break;
			case 'n':
				contrast = true;
				count++;
		}
	}
	if(printInfo){
		if(validFileName) outputInfo(infoHeader);
		else{
			std::cout << "Error: the input file name is invalid or the input file is corrupted" << std::endl;
			exit(41);
		}
	}
	optind = 1;
	if(count > 1){
		std::cout << "Error: too many arguments" << std::endl;
		exit(41);
	}
	else{
		if(validFileName&&rect) processRectCommand(infoHeader, pixelArray, argc, argv);
		else if(validFileName&&hexagon) processHexCommand(infoHeader, pixelArray, argc, argv);
		else if(validFileName&&copy) processCopyCommand(infoHeader, pixelArray, argc, argv);
		else if(validFileName&&contrast) processContrast(infoHeader, pixelArray, argc, argv);
		else if(rect || hexagon || copy){
			std::cout << "Invalid input file name" << std::endl;
			exit(41);
		}
	}
	return validFileName;
};

int main(int argc, char* argv[]){
	BitmapFileHeader header;
	BitmapInfoHeader infoHeader;
	Rgb** pixelArray;
	std::string outputName = "out.bmp";
	std::string inputName = "";
	description();
	if(findUnknownKey(argc, argv)){
		exit(41);
		return 0;
	}
	if(processCommand(header, infoHeader, pixelArray, argc, argv, outputName, inputName)){
		if(outputName == inputName){
			std::cout << "Error: the names of the input and output files are the same" << std::endl;
			exit(41);
		} else writeBmp(outputName, header, infoHeader, pixelArray);
	}
	return 0;
}
