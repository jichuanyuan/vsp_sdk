/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 Nationalchip Co., Ltd
 * All Rights Reserved!
 *
 * ledgen.cc: Generate LED Ring frame table
 *
 */

#include <png.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <iostream>
#include <vector>
#include <fstream>
#include <iomanip>
#include <sstream>
#define PNG_BYTES_TO_CHECK 4
#define _POSIX_SOURCE 1
using namespace std;

int ChangeStringToInt(string sstr)
{
    std::stringstream ss;
    int temp;
    ss << sstr;
    ss >> temp;
    return temp;
}


int read_png(char *file_name,char *newFileName, char *duration)  /* We need to open the file */
{
    png_structp png_ptr;
    png_infop info_ptr;
    png_bytep* row_pointers;
    int sig_read = 0;
    char buf[PNG_BYTES_TO_CHECK];
    png_uint_32 width, height;
    int bit_depth,  interlace_type;
    int w, h, x, y, temp, color_type;
    FILE *fp;
    vector<unsigned int> buff;
    int png_transforms;
    if ((fp = fopen(file_name, "rb")) == NULL)
        return 0;
    //如果新的文件名称没有.h的话加上.h
    const char *b = ".h";
    string newFileNameH;
    if(strstr(newFileName,b)!=NULL)
    {
        newFileNameH += newFileName;
    }
    else
    {
        newFileNameH += newFileName;
        newFileNameH += ".h";
    }
    ofstream fn;
    
    fn.open(newFileNameH.c_str());
    if(fn.fail())
    {
        printf("some thing is error.\n");
        return 0;
    }
    
    string newFileName_H = newFileNameH.replace(newFileNameH.find("."),1,"_");
    fn<<"static const int "<<newFileName_H<<"[] = {"<<endl;
    png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, 0, 0, 0);
    /* 为这个结构体分配空间 存储这图像的信息*/
    info_ptr = png_create_info_struct(png_ptr);
    setjmp( png_jmpbuf(png_ptr) );
    /* 若读到的数据并没有PNG_BYTES_TO_CHECK个字节 */
    temp = fread( buf, 1, PNG_BYTES_TO_CHECK, fp );
    if( temp < PNG_BYTES_TO_CHECK ) {
        fclose(fp);
        png_destroy_read_struct( &png_ptr, &info_ptr, 0);
        printf("没有充足的字节\n");
        return 0/* 返回值 */;
    }
    temp = png_sig_cmp( (png_bytep)buf, (png_size_t)0, PNG_BYTES_TO_CHECK );
    if( temp != 0 ) {
        fclose(fp);
        printf("不匹配字符串\n");
        png_destroy_read_struct( &png_ptr, &info_ptr, 0);
        return 0/* 返回值 */;
    }
    /* 复位文件指针 */
    rewind( fp );
    /*如果我们已经读取了这些信息  跳过相应的函数*/
    /* 开始读文件 */
    png_init_io(png_ptr, fp);
    /* 获取图像的色彩类型 */
    png_read_png(png_ptr, info_ptr, PNG_TRANSFORM_EXPAND, 0);
    color_type = png_get_color_type( png_ptr, info_ptr );
    /* 获取图像的宽高 */
    w = png_get_image_width( png_ptr, info_ptr );
    h = png_get_image_height( png_ptr, info_ptr );
    int _duration = ChangeStringToInt(duration);
    int oneRowTime = _duration*1000/h;
    /* 获取图像的所有行像素数据，row_pointers里边就是rgba数据 */
    row_pointers = png_get_rows( png_ptr, info_ptr );
    /* 根据不同的色彩类型进行相应处理 */
    switch( color_type ) {
        case PNG_COLOR_TYPE_RGB_ALPHA:
            for( y=0; y<h; ++y ) {
                //fn<<"   { ";
                buff.push_back(oneRowTime);
                for( x=0; x<w*4; ) {
                    /* 以下是RGBA数据，需要自己补充代码，保存RGBA数据 */
                    /* 目标内存 *///buff.push_back(row_pointers[y][x++]); // red
                    /* 目标内存 *///buff.push_back(row_pointers[y][x++]); // green
                    /* 目标内存 *///buff.push_back(row_pointers[y][x++]); // blue
                    /* 目标内存 *///buff.push_back(row_pointers[y][x++]); // alpha
                    buff.push_back((unsigned char)row_pointers[y][x++]|(unsigned char)row_pointers[y][x++]<<8|(unsigned char)row_pointers[y][x++]<<16|(unsigned char)row_pointers[y][x++]<<24);
                }
                for(int i = 0; i < buff.size(); i++)
                {
                    if(i == 0)
                        fn<<right<<setw(2)<<dec<<buff[0];
                    else
                        fn<< right <<setw(2) <<"0x"<<hex<< buff[i] ;
                    //if(i != buff.size() - 1)
                    {
                        fn<<",";
                    }
                }
                //fn<<" }";
                //if(y != h-1)
                {
                    //  fn<<",";
                }
                fn<<endl;
                buff.clear();
            }
            fn<<"};";
            break;
            
        case PNG_COLOR_TYPE_RGB:
            for( y=0; y<h; ++y ) {
                //fn<<"   { ";
                buff.push_back(oneRowTime);
                for( x=0; x<w*3; ) {
                    /* 目标内存 *///buff.push_back(row_pointers[y][x++]); // red
                    /* 目标内存 *///buff.push_back(row_pointers[y][x++]); // green
                    /* 目标内存 *///buff.push_back(row_pointers[y][x++]); // blue
                    /* 目标内存 *///buff.push_back(255);
                    buff.push_back((unsigned char)row_pointers[y][x++]|(unsigned char)row_pointers[y][x++]<<8|(unsigned char)row_pointers[y][x++]<<16|(unsigned char)255<<24);
                }
                for(int i = 0; i < buff.size(); i++)
                {
                    if(i != 0)
                        fn<< right << setw(2) <<"0x"<<hex<< buff[i] ;
                    else
                        fn<< right << setw(2) <<dec <<buff[i];
                    //if(i != buff.size() - 1)
                    {
                        fn<<",";
                    }
                }
                //fn<<" }";
                //if(y != h-1)
                {
                    //fn<<",";
                }
                fn<<endl;
                buff.clear();
            }
            fn<<"};";
            break;
            /* 其它色彩类型的图像就不读了 */
        default:
            fclose(fp);
            temp = PNG_COLOR_TYPE_RGB_ALPHA;
            printf("其他格式不读了%d \n", color_type);
            png_destroy_read_struct( &png_ptr, &info_ptr, 0);
            return 0/* 返回值 */;
    }
    
    fclose(fp);
    fn.close();
    png_destroy_read_struct( &png_ptr, &info_ptr, 0);
    return 0;
    
}

int main(int argc, char** argv)
{
    
    FILE *fp;
    int temp = 0;
    char buf[PNG_BYTES_TO_CHECK];
    //vector<unsigned char > one;
    /* 打开源头文件 */
    if(argc < 3)
    {
        printf("sorry,i need more argv:[1] filename.png ,[2] newFileName.h, [3]allTime(s) ==> return (ms)\n");
        return 0;
    }
    if ((fp = fopen(argv[1], "rb")) == NULL)
    {
        return 0;
        printf("I can't find the png number,sir.\n");
    }
    /* 读取标志位 如果不是png文件退出 */
    if (fread(buf, 1, PNG_BYTES_TO_CHECK, fp) != PNG_BYTES_TO_CHECK)
    {
        printf("Sorry,it is not the png file");
        return 0;
    }
    else
    {
        printf("yes,goog luck\n");
    }
    read_png(argv[1],argv[2],argv[3]);
    //printf("%d",check_if_png("hei.png",fp));
    return 0;
}
