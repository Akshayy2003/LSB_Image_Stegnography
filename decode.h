#ifndef DECODE_H
#define DECODE_H
#include <stdio.h>
#include "types.h" // Contains user defined types

typedef struct _DecodeInfo
{
/*Steged image info*/
char dest_file_name[100];
FILE *fptr_dest_img;

/*secret file info*/
long size_secret_file_extn;
char extn_secret_file[10];
long size_secret_file;
char secret_data[100];

/*output txt file info*/
char output_file_name[100];
FILE *fptr_output_txt;
}DecodeInfo;

/* Read and validate Encode args from argv */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Perform the encoding */
Status do_decoding(DecodeInfo *deccInfo);

/* Get File pointers for i/p and o/p files */
Status open_decoded_files(DecodeInfo *decInfo);

/*Skip the 54 bytes of header of output image*/
Status Skip_bmp_header(FILE *dest_fptr);

/* Extract Magic String */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo);

/*Decode extension size*/
Status decode_secret_file_extn_size(DecodeInfo *decInfo);

/*Decode extension*/
Status decode_secret_file_extn(DecodeInfo *decInfo);

/*Decode data size*/
Status decode_secret_data_size(DecodeInfo *decInfo);

/*Decode the secret data*/
Status decode_secret_data(DecodeInfo *decInfo);

/*Decode Byte of image data from LSB of image*/
Status decode_byte_from_lsb(char *data, char *image_buffer);

/*Decode size of data from LSB of image*/
Status decode_size_from_lsb(long *size,char *image_buffer);

#endif