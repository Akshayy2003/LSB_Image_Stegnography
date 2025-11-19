#include<stdio.h>
#include<string.h>
#include"decode.h"
#include"types.h"
#include"common.h"

Status read_and_validate_decode_args(char *argv[],DecodeInfo *decInfo)
{
    char * ptr;
    if((ptr=strstr(argv[2],".bmp"))!=NULL)
    {
        if(!(strcmp(ptr,".bmp")))
        {
            strcpy(decInfo->dest_file_name,argv[2]);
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
    if(argv[3]!=NULL)
    {
        if((ptr = strchr(argv[3], '.')) != NULL)
        {
         *ptr='\0';
         strcpy(decInfo->output_file_name,argv[3]);
        }
        else
        {
            strcpy(decInfo->output_file_name,argv[3]);
        }
    }
    else{
        strcpy(decInfo->output_file_name,"output");
    }
    printf("Validated all arguments\n");
    return e_success;
}
Status open_decoded_files(DecodeInfo *decInfo)
{
    //open encodded image in read mode
    decInfo->fptr_dest_img=fopen(decInfo->dest_file_name,"r");
    if(decInfo->fptr_dest_img==NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->dest_file_name);
        return e_failure;
    }
    //open output txt file in write mode
    /*decInfo->fptr_output_txt=fopen(decInfo->output_file_name,"w");
    if(decInfo->fptr_output_txt==NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->fptr_output_txt);
        return d_failure;
    }*/
    printf("Successfully opened encoded image file\n");
    return e_success;

}
Status Skip_bmp_header(FILE *dest_fptr)
{
    fseek(dest_fptr,54,SEEK_SET);//skipp 54 byte header
    printf("Successfully skipped 54 header bytes\n");
    return e_success;
}
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    char img_buffer[8];
    char ms[3];
    for(int i=0;i<2;i++)
    {
        if((fread(img_buffer,1,8,decInfo->fptr_dest_img)!=8))
        {
            printf("Error: Unable to read 8 bytes from destination image file\n");
            return e_failure;
        }
        decode_byte_from_lsb(&ms[i],img_buffer);
    }
    if(strcmp(ms,magic_string)!=0)
    {
        printf("Magic string is not found\n");
        return e_failure;
    }
    printf("Successfully decodded magic string\n");
    return e_success;
}

Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char img_buffer[32];
    long extn_size=0;
    if((fread(img_buffer,1,32,decInfo->fptr_dest_img)!=32))
        {
            printf("Error: Unable to read 32 bytes from destination image file\n");
            return e_failure;
        }
        decode_size_from_lsb(&extn_size,img_buffer);
        decInfo->size_secret_file_extn=extn_size;
        printf("Successfully decoded the size of the extention\nExtention size:%ld\n",decInfo->size_secret_file_extn);
        return e_success;
    
}
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    char img_buffer[8];
    for(int i=0;i<decInfo->size_secret_file_extn;i++)
    {
        if((fread(img_buffer,1,8,decInfo->fptr_dest_img)!=8))
        {
            printf("Error: Unable to read 8 bytes from destination image file\n");
            return e_failure;
        }
        decode_byte_from_lsb(&decInfo->extn_secret_file[i],img_buffer);
    }
    decInfo->extn_secret_file[(decInfo->size_secret_file_extn)]='\0';
    strcat(decInfo->output_file_name,decInfo->extn_secret_file);
    if((decInfo->fptr_output_txt=fopen(decInfo->output_file_name,"w"))==NULL)
    {
        printf("Error: Unable to open output file");
        return e_failure;
    }
    printf("Successfully decoded secret file extention\n");
    printf("Successfully concatenated file extention with file name\n");
    printf("successfully opened output file\n");
    return e_success;
}

Status decode_secret_data_size(DecodeInfo *decInfo)
{
    char img_buffer[32];
    long data_size=0;
    if((fread(img_buffer,1,32,decInfo->fptr_dest_img)!=32))
        {
            printf("Error: Unable to read 32 bytes from destination image file\n");
            return e_failure;
        }
        decode_size_from_lsb(&data_size,img_buffer);
        decInfo->size_secret_file=data_size;
        printf("Successfully decoded the size of the secret data\nData size:%ld\n",decInfo->size_secret_file);
        return e_success; 
}

Status decode_secret_data(DecodeInfo *decInfo)
{
     char img_buffer[8];
    for(int i=0;i<decInfo->size_secret_file;i++)
    {
        if((fread(img_buffer,1,8,decInfo->fptr_dest_img)!=8))
        {
            printf("Error: Unable to read 8 bytes from destination image file\n");
            return e_failure;
        }
        decode_byte_from_lsb(&decInfo->secret_data[i],img_buffer);
    }
    decInfo->secret_data[decInfo->size_secret_file]='\0';
    if((fprintf(decInfo->fptr_output_txt,"%s",decInfo->secret_data))!=decInfo->size_secret_file)
    {
        printf("Error: Unable to decode secret data properly\n");
    }
    printf("Successfully decoded secret data & store in to output file\n");
    return e_success;
}

Status decode_byte_from_lsb(char *data,char *img_buffer)
{
    *data = 0;
    for(int i=0;i<8;i++)
    {
        char bit=img_buffer[i] & 1;
        *data=*data | (bit<<i);
    }
    return e_success;
}
Status decode_size_from_lsb(long *size,char *img_buffer)
{
    for(int i=0;i<32;i++)
    {
    char bit=img_buffer[i] & 1;
    *size=*size | (bit<<i);
    }
    return e_success;
}
Status do_decoding(DecodeInfo *decInfo)
{
    if(open_decoded_files(decInfo)==e_success)
    {
        if(Skip_bmp_header(decInfo->fptr_dest_img)!=e_success)
        return e_failure;
        if(decode_magic_string(MAGIC_STRING,decInfo)!=e_success)
        return e_failure;
        if(decode_secret_file_extn_size(decInfo)!=e_success)
        return e_failure;
        if(decode_secret_file_extn(decInfo)!=e_success)
        return e_failure;
        if(decode_secret_data_size(decInfo)!=e_success)
        return e_failure;
        if(decode_secret_data(decInfo)!=e_success)
        return e_failure;
        printf("---------------DECODING COMPLETED SUCCESSFULLY---------------\n");
    }
    else
    {
        return e_failure;
    }
}