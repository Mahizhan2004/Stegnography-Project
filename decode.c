#include <stdio.h>              // Standard input-output functions
#include <string.h>             // String handling functions
#include "decode.h"             // Decode-related function declarations
#include "types.h"              // User-defined data types
#include "common.h"             // Common macros like MAGIC_STRING and colors

/* Read and validate decode arguments */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    char *ptr = strrchr(argv[2], '.');         // Find last occurrence of '.' in filename

    if (ptr == NULL || strcmp(ptr, ".bmp") != 0) // Check if input file is a .bmp
    {
        return e_failure;                     // Return failure if not bmp
    }

    decInfo->stego_image_fname = argv[2];     // Store stego image filename

    if (argv[3] != NULL)                      // Check if output file name is given
    {
        decInfo->output_fname = argv[3];      // Store user-given output filename
    }
    else
    {
        decInfo->output_fname = NULL;         // Set NULL to generate default filename
    }

    return e_success;                         // Return success after validation
}

/* Open required files for decoding */
Status open_files_decode(DecodeInfo *decInfo)
{
    YELLOW("INFO: opening required files for decoding\n"); // Print info message

    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb"); // Open stego image in read mode
    if (decInfo->fptr_stego_image == NULL)   // Check if file open failed
    {
        return e_failure;                    // Return failure if file cannot be opened
    }

    return e_success;                        // Return success
}

/* Decode magic string */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    YELLOW("INFO: Decoding magic string\n"); // Print info message

    char image_buffer[8];                    // Buffer to hold 8 image bytes
    char decoded_char;                       // Variable to store decoded character

    for (int i = 0; magic_string[i] != '\0'; i++) // Loop through magic string characters
    {
        fread(image_buffer, 8, 1, decInfo->fptr_stego_image); // Read 8 bytes from image
        decode_byte_from_lsb(&decoded_char, image_buffer);   // Decode one character from LSB

        if (decoded_char != magic_string[i]) // Compare decoded character with expected one
        {
            printf("Expected: %c | Got: %c\n", magic_string[i], decoded_char); // Debug output
            return e_failure;                // Return failure if mismatch
        }
    }

    YELLOW("INFO: Magic string matched\n");  // Print success message
    return e_success;                        // Return success
}

/* Decode secret file extension size */
Status decode_secret_file_extn_size(int *size, DecodeInfo *decInfo)
{
    YELLOW("INFO: Decoding secret file extension size\n"); // Print info message

    char buffer[32];                         // Buffer to hold 32 bits
    *size = 0;                               // Initialize size to zero

    fread(buffer, 32, 1, decInfo->fptr_stego_image); // Read 32 bytes from image
    decode_size_from_lsb(size, buffer);      // Decode extension size from LSBs

    YELLOW("INFO: Extension size = %d\n", *size); // Print decoded extension size
    return e_success;                        // Return success
}

/* Decode secret file extension */
Status decode_secret_file_extn(char *file_extn, int size, DecodeInfo *decInfo)
{
    YELLOW("INFO: Decoding secret file extension\n"); // Print info message

    char image_buffer[8];                    // Buffer for 8 bytes
    char ch;                                 // Variable to store decoded character

    for (int i = 0; i < size; i++)           // Loop for extension size
    {
        fread(image_buffer, 8, 1, decInfo->fptr_stego_image); // Read 8 bytes
        decode_byte_from_lsb(&ch, image_buffer);              // Decode one character
        file_extn[i] = ch;                   // Store character in extension array
    }

    file_extn[size] = '\0';                  // Null terminate the extension string
    YELLOW("INFO: Decoded file extension = %s\n", file_extn); // Print extension

    return e_success;                        // Return success
}

/* Decode secret file size */
Status decode_secret_file_size(long *file_size, DecodeInfo *decInfo)
{
    YELLOW("INFO: Decoding secret file size\n"); // Print info message

    char buffer[32];                         // Buffer for 32 bits
    int size = 0;                            // Temporary variable to store size

    fread(buffer, 32, 1, decInfo->fptr_stego_image); // Read 32 bytes
    decode_size_from_lsb(&size, buffer);     // Decode file size from LSB

    *file_size = size;                       // Store decoded size
    YELLOW("INFO: Secret file size = %ld bytes\n", *file_size); // Print file size

    return e_success;                        // Return success
}

/* Decode secret file data */
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    YELLOW("INFO: Decoding secret file data\n"); // Print info message

    char image_buffer[8];                    // Buffer to store image bytes
    char ch;                                 // Variable to store decoded byte

    for (long i = 0; i < decInfo->secret_file_size; i++) // Loop through file size
    {
        fread(image_buffer, 8, 1, decInfo->fptr_stego_image); // Read 8 bytes
        decode_byte_from_lsb(&ch, image_buffer);              // Decode character
        fwrite(&ch, 1, 1, decInfo->fptr_output);              // Write to output file
    }

    YELLOW("INFO: Secret file data decoded successfully\n"); // Print success
    return e_success;                        // Return success
}

/* Decode a byte from LSB */
Status decode_byte_from_lsb(char *data, char *image_buffer)
{
    *data = 0;                               // Initialize data to zero

    for (int i = 0; i < 8; i++)              // Loop for 8 bits
    {
        *data = (*data << 1) | (image_buffer[i] & 1); // Extract LSB and build byte
    }

    return e_success;                        // Return success
}

/* Decode size from LSB */
Status decode_size_from_lsb(int *size, char *image_buffer)
{
    *size = 0;                               // Initialize size to zero

    for (int i = 0; i < 32; i++)             // Loop for 32 bits
    {
        *size = (*size << 1) | (image_buffer[i] & 1); // Extract LSB and build integer
    }

    return e_success;                        // Return success
}

/* Perform decoding */
Status do_decoding(DecodeInfo *decInfo)
{
    if (open_files_decode(decInfo) == e_failure) // Open required files
    {
        printf("ERROR opening file");        // Print error message
        return e_failure;                    // Return failure
    }

    YELLOW("INFO: Skipping BMP header (54 bytes)\n"); // Print info message
    fseek(decInfo->fptr_stego_image, 54, SEEK_SET);  // Skip BMP header

    if (decode_magic_string(MAGIC_STRING, decInfo) == e_failure) // Decode magic string
    {
        printf("ERROR decoding magic string\n"); // Print error
        return e_failure;                    // Return failure
    }

    if (decode_secret_file_extn_size(&decInfo->extn_size, decInfo) == e_failure) // Decode extension size
    {
        printf("ERROR decoding secret file extension size\n"); // Print error
        return e_failure;                    // Return failure
    }

    if (decInfo->extn_size >= sizeof(decInfo->extn)) // Check extension size limit
    {
        printf("ERROR: Extension size too large\n"); // Print error
        return e_failure;                    // Return failure
    }

    if (decode_secret_file_extn(decInfo->extn, decInfo->extn_size, decInfo) == e_failure) // Decode extension
    {
        printf("ERROR decoding secret file extension\n"); // Print error
        return e_failure;                    // Return failure
    }

    if (decInfo->output_fname == NULL)       // Check if output filename not given
    {
        static char output_name[50];         // Static buffer for output filename
        sprintf(output_name, "decoded%s", decInfo->extn); // Create default filename
        decInfo->output_fname = output_name; // Assign generated filename
    }

    YELLOW("INFO: Creating output file %s\n", decInfo->output_fname); // Print info message

    decInfo->fptr_output = fopen(decInfo->output_fname, "wb"); // Open output file
    if (decInfo->fptr_output == NULL)        // Check if open failed
    {
        printf("ERROR opening output file\n"); // Print error
        return e_failure;                    // Return failure
    }

    YELLOW("INFO: Output file opened successfully\n"); // Print success message

    if (decode_secret_file_size(&decInfo->secret_file_size, decInfo) == e_failure) // Decode file size
    {
        printf("ERROR decoding secret file size\n"); // Print error
        return e_failure;                    // Return failure
    }

    if (decode_secret_file_data(decInfo) == e_failure) // Decode file data
    {
        printf("ERROR decoding secret file data\n"); // Print error
        return e_failure;                    // Return failure
    }

    fclose(decInfo->fptr_stego_image);       // Close stego image file
    fclose(decInfo->fptr_output);             // Close output file

    return e_success;                        // Return success
}
