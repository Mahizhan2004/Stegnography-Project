/*

Name           : Mahizhan A
Date           : 26-01-2026 
Description :
Encoding (Hiding Data) :
read_and_validate_encode_args() – Checks whether input arguments are correct
open_files_encode() – Opens required files for encoding
encode_magic_string() – Stores a special string to confirm valid data
encode_secret_file_size() – Hides the size of the secret file
encode_secret_file_data() – Hides the actual secret data in the image
do_encoding() – Performs the complete encoding process

Decoding (Extracting Data) :
read_and_validate_decode_args() – Checks decoding arguments
open_files_decode() – Opens required files for decoding
decode_magic_string() – Verifies the hidden magic string
decode_secret_file_size() – Reads the hidden file size
decode_secret_file_data() – Extracts the secret data
do_decoding() – Performs the complete decoding process

 */

#include <stdio.h>              
#include <string.h>             
#include "encode.h"             
#include "decode.h"             
#include "types.h"              
#include "common.h"             

OperationType check_operation_type(char *);   // Prototype to determine operation mode

int main(int argc, char *argv[])              // Entry point with command-line parameters
{
    if (argc < 3)                             // Verify minimum argument count
    {
        printf("Insufficient arguments\n");   // Display error
        return 0;                             // Terminate program
    }

    OperationType op_type = check_operation_type(argv[1]); // Identify encode/decode option

    if (op_type == e_encode)                  // When encode mode is chosen
    {
        if (argc < 4)                         // Ensure required encode arguments exist
        {
            printf("Insufficient arguments for encoding\n"); // Show error message
            return 0;                         // Exit execution
        }

        EncodeInfo encInfo;                   // Create structure for encode details

        if (read_and_validate_encode_args(argv, &encInfo) == e_success) // Check encode inputs
        {
            if (do_encoding(&encInfo) == e_success) // Start encoding process
            {
                printf("### Secret text successfully encoded into the image ###\n"); // Encoding success
            }
            else
            {
                printf("Encoding failed\n");  // Encoding error message
            }
        }
        else
        {
            printf("Invalid encoding arguments\n"); // Incorrect encode parameters
        }
    }
    else if (op_type == e_decode)              // When decode mode is chosen
    {
        DecodeInfo decInfo;                    // Create structure for decode details

        if (read_and_validate_decode_args(argv, &decInfo) == e_success) // Check decode inputs
        {
            if (do_decoding(&decInfo) == e_success) // Start decoding process
            {
                YELLOW("INFO: ## Decoding completed successfully ##\n"); // Decoding success info
            }
            else
            {
                printf("Decoding failed\n");   // Decoding error message
            }
        }
        else
        {
            printf("Invalid decoding arguments\n"); // Incorrect decode parameters
        }
    }
    else
    {
        printf("%s is an invalid option\n", argv[1]); // Unsupported command-line option
    }

    return 0;                                  // Program finished
}

OperationType check_operation_type(char *symbol) // Determines requested operation
{
    if (strcmp(symbol, "-e") == 0)             // Check for encode flag
    {
        return e_encode;                       // Select encode mode
    }
    else if (strcmp(symbol, "-d") == 0)        // Check for decode flag
    {
        return e_decode;                       // Select decode mode
    }
    else
    {
        return e_unsupported;                  // Unknown operation
    }
}
