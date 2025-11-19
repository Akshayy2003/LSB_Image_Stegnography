#include <stdio.h>
#include<string.h>
#include "encode.h"
#include "common.h"
#include "types.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

uint get_file_size(FILE *fptr)
{
    // Find the size of secret file data
    long size;
    fseek(fptr,0,SEEK_END);
    size=ftell(fptr);
    fseek(fptr,0,SEEK_SET);
    printf("Size of the secret text file is %ld\n",size);
    return size;
}

/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    //1)argv[2] is having .bmp or not(use strstr)
       //True->Store into structure member=argv[2]
       //False->return e_failiure(before this print an error msg)
    char * ptr;
    if((ptr=strstr(argv[2],".bmp"))!=NULL)
    {
        if(!(strcmp(ptr,".bmp")))
        {
            strcpy(encInfo->src_image_fname,argv[2]);
        }
        else
        {
            printf("Unsupported file format(Only accept .bmp files)");
            return e_failure;
        }
    }
    else
    {
        printf("Unsupported file format(Only accept .bmp image files)");
        return e_failure;
    }
    //2)argv[3] is having .txt or not
       //T->Store in to the structure member=argv[3]
       //F->return e_failiure
    if((ptr=strstr(argv[3],".txt"))!=NULL)
    {
        if(!(strcmp(ptr,".txt")))
        {
            strcpy(encInfo->secret_fname,argv[3]);
            strcpy(encInfo->extn_secret_file,".txt");
        }
        else
        {
            printf("Unsupported file format(Only accept .txt text files)");
            return e_failure;
        }
    }
    else
    {
        printf("Unsupported file format(Only accept .txt text files)");
        return e_failure;
    }
    //3)argv[4]!=NULL
       //T-> argv[4] is having .bmp or not
         //T->encInfo->dest_img_fname=arg[4]
         //F->return e_failiure
       //F->Store by default name into the structure member(encInfo->dest_img_fname="default.bmp")
    if(argv[4]!=NULL)
       {
        if((ptr=strstr(argv[4],".bmp"))!=NULL)
        {
            if(!(strcmp(ptr,".bmp")))
            {
            strcpy(encInfo->stego_image_fname,argv[4]);
            }
            else
            {
            printf("Unsupported file format(Only accept .bmp files)");
            return e_failure;
            }
        }
        else
        {
        printf("Unsupported file format(Only accept .bmp image files)");
        return e_failure;
        }
    }
    else
    {
        strcpy(encInfo->stego_image_fname,"Stego.bmp");
    }
    printf("Validated all arguments\n");
    return e_success;
}

Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

        return e_failure;
    }

    // No failure return e_success

    return e_success;//oncde we open all file we can return e success
     //T->Print the success message
}

Status check_capacity(EncodeInfo *encInfo)//(For finding size of img)
{
    encInfo->image_capacity=get_image_size_for_bmp(encInfo->fptr_src_image);
    encInfo->size_secret_file=get_file_size(encInfo->fptr_secret);
    if(encInfo->image_capacity>16+32+32+32+(encInfo->size_secret_file*8))//MS+extn_size+.txt_size+file_size+file_data
    {
        printf("capacity of Image file is checked\n");
        return e_success;
    }
    else
    {
        printf("Text file size is more than image file size\n");
        return e_failure;
    }
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
   char img_buffer[54];
   rewind(fptr_src_image);
   //Read 54 byte header from src
   if((fread(img_buffer,1,54,fptr_src_image))!=54)
   {
   printf("Error: Unable to read BMP header\n");
   return e_failure;
   }
   //Write 54 byte header to dest file
   if((fwrite(img_buffer,1,54,fptr_dest_image))!=54)
   {
    printf("Error: Unable to write BMP header to destination file\n");
   }
   //check offset of both files are same
   if(ftell(fptr_src_image)!=ftell(fptr_dest_image))
   {
    printf("Error: Unable to copy the header properly\n");
    return e_failure;
   }
   printf("Successfully copied source file header to destination file\n");
   return e_success;
}
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char image_buffer[8];//we need 8 byte for storing 8 bit(#)-LSB storing
    for(int i=0;i<2;i++)//loop up to length of the magic string
    {
        if((fread(image_buffer,1,8,encInfo->fptr_src_image)!=8))
        {
            printf("Error: Unable to read 8 bytes from source file\n");
            return e_failure;
        }
        encode_byte_to_lsb(magic_string[i],image_buffer);
        if((fwrite(image_buffer,1,8,encInfo->fptr_stego_image))!=8)
        {
            printf("Error: Unable to write magic string encoded byte to destination file\n");
            return e_failure;
        }
    }
    if(ftell(encInfo->fptr_src_image)!=ftell(encInfo->fptr_stego_image))
    {
        printf("Error: Unable to encode the magic string\n");
        return e_failure;
    }
    printf("Successfully encodded the magic string\n");
    return e_success;
}
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char image_buffer[32];
    if((fread(image_buffer,1,32,encInfo->fptr_src_image))!=32)
    {
        printf("Error: Unable to read 32 bytes from source file for encoding secret file extn size\n");
        return e_failure;
    }
    encode_size_to_lsb(size,image_buffer);
    if((fwrite(image_buffer,1,32,encInfo->fptr_stego_image))!=32)
    {
        printf("Error: Unable to write secret file extn size encodded bytes to desination file\n");
        return e_failure;
    }
    if(ftell(encInfo->fptr_src_image)!=ftell(encInfo->fptr_stego_image))
    {
        printf("Error: Unable to encode secret file extension size properly\n");
        return e_failure;
    }
    printf("Successfully encodded secret file extension size\n");
    return e_success;

}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char image_buffer[8];
    for(int i=0;i<4;i++)
    {
        if((fread(image_buffer,1,8,encInfo->fptr_src_image))!=8)
        {
            printf("Error: Unable to read binary data from source image file\n");
            return e_failure;
        }
        encode_byte_to_lsb(file_extn[i],image_buffer);
        if((fwrite(image_buffer,1,8,encInfo->fptr_stego_image))!=8)
        {
            printf("Error: Unable to write the encoded data to destination file\n");
            return e_failure;
        }
    }
     if(ftell(encInfo->fptr_src_image)!=ftell(encInfo->fptr_stego_image))
        {
            printf("Error: Unable to encode the secret file extension properly\n");
            return e_failure;
        }
        printf("Successfully encoded secret file extension\n");
        return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char image_buffer[32];
    if((fread(image_buffer,1,32,encInfo->fptr_src_image))!=32)
    {
        printf("Error: Unable to read binary data from source image file\n");
        return e_failure;
    }
    encode_size_to_lsb(file_size,image_buffer);
    if((fwrite(image_buffer,1,32,encInfo->fptr_stego_image))!=32)
    {
        printf("Error: Unable to write secret file size encoded bytes to destination file\n");
        return e_failure;
    }
    if(ftell(encInfo->fptr_src_image)!=ftell(encInfo->fptr_stego_image))
    {
        printf("Error: Unable to encode the secret file size properly\n");
    }
    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    rewind(encInfo->fptr_secret);
    char secret_data[encInfo->size_secret_file];
    if((fread(secret_data,1,encInfo->size_secret_file,encInfo->fptr_secret))!=encInfo->size_secret_file)
    {
        printf("Error: Unable to read secret file data");
        return e_failure;
    }
    char image_buffer[8];
    for(int i=0;i<encInfo->size_secret_file;i++)
    {
        if((fread(image_buffer,1,8,encInfo->fptr_src_image))!=8)
        {
            printf("Error: Unable to read binary data from source image file\n");
            return e_failure;
        }
        encode_byte_to_lsb(secret_data[i],image_buffer);
        if((fwrite(image_buffer,1,8,encInfo->fptr_stego_image))!=8)
        {
            printf("Error: Unable to write secret data encoded bytes to destination file\n");
            return e_failure;
        }
    }
    if(ftell(encInfo->fptr_src_image)!=ftell(encInfo->fptr_stego_image))
    {
        printf("Error: Unable to encode the secret data properly\n");
        return e_failure;
    }
    printf("Successfully encoded secret file data\n");
    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    int ch;
    while ((ch = fgetc(fptr_src)) != EOF)
    {
        fputc(ch, fptr_dest);
    }

    if (ferror(fptr_src) || ferror(fptr_dest))
    {
        printf("Error: Unable to copy remaining image data properly\n");
        return e_failure;
    }
    printf("Successfully copied remaining data\n");
    return e_success;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
   for(int i=0;i<8;i++)//loop for 8 times
   {
    image_buffer[i]=image_buffer[i] & 0xFE;
    int get_bit=(data>>i) & 1;
    image_buffer[i]=image_buffer[i] | get_bit;
   }
   return e_success;
}

Status encode_size_to_lsb(int size, char *imageBuffer)
{
    for (int i = 0; i < 32; i++)
    {
        imageBuffer[i] = imageBuffer[i] & 0xFE;         // Clear LSB
        int get_bit = (size >> i) & 1;      // Extract 1 bit
        imageBuffer[i]= imageBuffer[i] | get_bit;          // Set extracted bit to LSB
    }
    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
//check the return_value==e_success
   if(open_files(encInfo)!=e_success)
   {
    printf("ERROR: Unable to open file");
    return e_failure;
   }
   else
   {
    if(check_capacity(encInfo)!=e_success)
    return e_failure;
    if(copy_bmp_header(encInfo->fptr_src_image,encInfo->fptr_stego_image)!=e_success)//copy 54 byte header
    return e_failure;
    if(encode_magic_string(MAGIC_STRING,encInfo)!=e_success)
    return e_failure;
    int size=strlen(encInfo->extn_secret_file);
    if(encode_secret_file_extn_size(size,encInfo)!=e_success)
    return e_failure;
    if(encode_secret_file_extn(encInfo->extn_secret_file,encInfo)!=e_success)
    return e_failure;
    if(encode_secret_file_size(encInfo->size_secret_file,encInfo)!=e_success)
    return e_failure;
    if(encode_secret_file_data(encInfo)!=e_success)
    return e_failure;
    if(copy_remaining_img_data(encInfo->fptr_src_image,encInfo->fptr_stego_image)!=e_success)
    return e_failure;
    printf("---------------ENCODING COMPLETED SUCCESSFULLY---------------\n");
    return e_success;
   }
}
