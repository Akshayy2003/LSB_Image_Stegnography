#include <stdio.h>
#include<string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
OperationType check_operation_type(char *);

int main(int argc, char *argv[])
{
    if(argc>=4)
    {
        //step1 : Call the check_operation_type(argv[1])==e_encode;
        if(check_operation_type(argv[1])==e_encode)
        {
            EncodeInfo encInfo;
            if(read_and_validate_encode_args(argv,&encInfo)==e_success)
            do_encoding(&encInfo);
        }
        else if(check_operation_type(argv[1])==e_decode)
        {
            DecodeInfo decInfo;
            if(read_and_validate_decode_args(argv,&decInfo)==e_success)
            do_decoding(&decInfo);
        }
        else
        {
           printf("---------------HELP---------------\n");
        printf("Encoding : ./a.out -e <source_img.bmp> <secret_file.txt> <output.bmp[optional]>\n");
        printf("Decoding : ./a.out -d <output_img_file_name.bmp>  <output_text_file_name[optional]>\n");
        }
    }
    else if(argc>=3)
    {
        if(check_operation_type(argv[1])==e_decode)
        {
            DecodeInfo decInfo;
            if(read_and_validate_decode_args(argv,&decInfo)==e_success)
            do_decoding(&decInfo);
        }
        else
        {
            printf("---------------HELP---------------\n");
        printf("Encoding : ./a.out -e <source_img.bmp> <secret_file.txt> <output.bmp[optional]>\n");
        printf("Decoding : ./a.out -d <output_img_file_name.bmp>  <output_text_file_name[optional]>\n");
        }
    }
    else
    {
        printf("---------------HELP---------------\n");
        printf("Encoding : ./a.out -e <source_img.bmp> <secret_file.txt> <output.bmp[optional]>\n");
        printf("Decoding : ./a.out -d <output_img_file_name.bmp>  <output_text_file_name[optional]>\n");
    }
}

OperationType check_operation_type(char *symbol)
{
   //step1 : check it is -e or not if yes return e_encode else step2
   //step2 : check it is -d or not if yes return e_dncode else return e_unsuppoerted
   if(strcmp(symbol,"-e")==0)
   return e_encode;
   else if(strcmp(symbol,"-d")==0)
   return e_decode;
   else
   return e_unsupported;
    
}
