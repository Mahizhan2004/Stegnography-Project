#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "types.h"

/* Structure to store information required for decoding secret data from stego image */

typedef struct _DecodeInfo
{
    /* Stego Image Info */
    char *stego_image_fname;     // To store stego image file name
    FILE *fptr_stego_image;      // To store stego image file pointer

    /* Output Secret File Info */
    char *output_fname;          // To store output file name
    FILE *fptr_output;           // To store output file pointer

    /* Secret File  Data */
    int extn_size;               // To store secret file extension size
    char extn[10];               // To store secret file extension
    long secret_file_size;       // To store decoded secret file size

} DecodeInfo;

/* Decoding function prototypes */

/* Read and validate Decode args from argv */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Perform the decoding */
Status do_decoding(DecodeInfo *decInfo);

/* Open required files for decoding */
Status open_files_decode(DecodeInfo *decInfo);

/* Decode magic string */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo);

/* Decode secret file extension size */
Status decode_secret_file_extn_size(int *size, DecodeInfo *decInfo);

/* Decode secret file extension */
Status decode_secret_file_extn(char *file_extn, int size, DecodeInfo *decInfo);

/* Decode secret file size */
Status decode_secret_file_size(long *file_size, DecodeInfo *decInfo);

/* Decode secret file data */
Status decode_secret_file_data(DecodeInfo *decInfo);

/* Decode a byte from LSB of image data */
Status decode_byte_from_lsb(char *data, char *image_buffer);

/* Decode size from LSB */
Status decode_size_from_lsb(int *size, char *image_buffer);

#endif
