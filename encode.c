#include <stdio.h>              // Standard input-output functions
#include "encode.h"             // Encode-related function declarations
#include "types.h"              // User-defined data types
#include <string.h>             // String handling functions
#include "common.h"             // Common macros like MAGIC_STRING and colors

/* Get image size
 * Calculates total usable image bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;                         // Variables to store width and height

    fseek(fptr_image, 18, SEEK_SET);            // Move file pointer to width offset in BMP header

    fread(&width, sizeof(int), 1, fptr_image);  // Read image width
    YELLOW("width = %u\n", width);              // Print width for debugging

    fread(&height, sizeof(int), 1, fptr_image); // Read image height
    YELLOW("height = %u\n", height);            // Print height for debugging

    return width * height * 3;                  // Return image capacity (RGB → 3 bytes per pixel)
}

/* Get size of secret file */
uint get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);                   // Move pointer to end of file
    uint len = ftell(fptr);                     // Get file size
    return len;                                 // Return file size
}

/* Read and validate encode arguments */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    char *str = strstr(argv[2], ".bmp");        // Check if source image has .bmp extension
    if (str != NULL && strcmp(str, ".bmp") == 0)
    {
        encInfo->src_image_fname = argv[2];     // Store source image name
    }
    else
    {
        return e_failure;                       // Return failure if not bmp
    }

    char *ptr = strrchr(argv[3], '.');          // Get last occurrence of '.' in secret file

    if (ptr != NULL &&                          // Validate allowed secret file extensions
       (strcmp(ptr, ".txt") == 0 ||
        strcmp(ptr, ".c") == 0   ||
        strcmp(ptr, ".h") == 0   ||
        strcmp(ptr, ".sh") == 0))
    {
        encInfo->secret_fname = argv[3];        // Store secret file name
    }
    else
    {
        return e_failure;                       // Return failure if extension not allowed
    }

    if (argv[4] != NULL)                        // Check if output image name is provided
    {
        char *ptr2 = strstr(argv[4], ".bmp");   // Validate stego image extension
        if (ptr2 != NULL && strcmp(ptr2, ".bmp") == 0)
        {
            encInfo->stego_image_fname = argv[4]; // Store stego image name
        }
        else
        {
            return e_failure;                   // Return failure if not bmp
        }
    }
    else
    {
        YELLOW("Output file not mentioned. Creating steged_image.bmp as default\n");
        encInfo->stego_image_fname = "steged_img.bmp"; // Default output image
    }

    return e_success;                           // Return success after validation
}

/* Open required files */
Status open_files(EncodeInfo *encInfo)
{
    YELLOW("INFO: opening required files\n");   // Print info message

    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb"); // Open source image
    if (encInfo->fptr_src_image == NULL)        // Check open failure
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);
        return e_failure;
    }

    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb"); // Open secret file
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);
        return e_failure;
    }

    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb"); // Open output image
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
        return e_failure;
    }

    YELLOW("INFO: Done\n");                     // Print success message
    return e_success;                           // Return success
}

/* Check if image has enough capacity */
Status check_capacity(EncodeInfo *encInfo)
{
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image); // Get image capacity
    YELLOW("INFO:checking for %s size\n", encInfo->secret_fname);

    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret); // Get secret file size

    if (encInfo->image_capacity >
       (32 + 32 + 32 + 16 + (encInfo->size_secret_file) * 8) &&
        encInfo->size_secret_file != 0)
    {
        YELLOW("INFO: Done. Not Empty\n");
        return e_success;                       // Sufficient capacity
    }
    else
    {
        return e_failure;                       // Insufficient capacity
    }
}

/* Copy BMP header */
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    YELLOW("INFO: copying image header\n");

    char buffer[54];                            // BMP header size is 54 bytes
    rewind(fptr_src_image);                     // Move to beginning of source image
    fread(buffer, 54, 1, fptr_src_image);       // Read header
    fwrite(buffer, 54, 1, fptr_dest_image);     // Write header to output image

    if (ftell(fptr_src_image) == ftell(fptr_dest_image))
    {
        YELLOW("INFO: Done\n");
        return e_success;
    }
    else
    {
        YELLOW("INFO: Failed\n");
        return e_failure;
    }
}

/* Encode magic string */
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    YELLOW("INFO: Encoding magic string\n");

    char buffer[8];                             // Buffer for 8 bytes
    int len = strlen(magic_string);             // Length of magic string

    for (int i = 0; i < len; i++)
    {
        fread(buffer, 8, 1, encInfo->fptr_src_image); // Read 8 bytes
        encode_byte_to_lsb(magic_string[i], buffer);  // Encode character
        fwrite(buffer, 8, 1, encInfo->fptr_stego_image); // Write to output image
    }

    YELLOW("INFO: Done\n");
    return e_success;
}

/* Encode secret file extension size */
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    YELLOW("INFO: Encoding file Extension Size\n");

    char buffer[32];                            // Buffer for 32 bits
    fread(buffer, 32, 1, encInfo->fptr_src_image); // Read bytes
    encode_size_to_lsb(size, buffer);           // Encode size
    fwrite(buffer, 32, 1, encInfo->fptr_stego_image); // Write to image

    return e_success;
}

/* Encode secret file extension */
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    YELLOW("INFO: Encoding file Extension\n");

    char buffer[8];
    int len = strlen(file_extn);                // Get extension length

    for (int i = 0; i < len; i++)
    {
        fread(buffer, 8, 1, encInfo->fptr_src_image); // Read bytes
        encode_byte_to_lsb(file_extn[i], buffer);     // Encode character
        fwrite(buffer, 8, 1, encInfo->fptr_stego_image);
    }

    return e_success;
}

/* Encode secret file size */
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    YELLOW("INFO: Encoding file size\n");

    char buffer[32];
    fread(buffer, 32, 1, encInfo->fptr_src_image); // Read bytes
    encode_size_to_lsb(file_size, buffer);         // Encode size
    fwrite(buffer, 32, 1, encInfo->fptr_stego_image);

    return e_success;
}

/* Encode secret file data */
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    YELLOW("INFO: Encoding file data\n");

    char image_buffer[8];
    char ch;

    rewind(encInfo->fptr_secret);               // Move to start of secret file

    while (fread(&ch, 1, 1, encInfo->fptr_secret) > 0) // Read each byte
    {
        fread(image_buffer, 8, 1, encInfo->fptr_src_image); // Read image bytes
        encode_byte_to_lsb(ch, image_buffer);   // Encode byte
        fwrite(image_buffer, 8, 1, encInfo->fptr_stego_image);
    }

    return e_success;
}

/* Copy remaining image data */
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    YELLOW("INFO: copying remaining data\n");

    char ch;
    while (fread(&ch, 1, 1, fptr_src) > 0)      // Read remaining bytes
    {
        fwrite(&ch, 1, 1, fptr_dest);            // Write to output image
    }

    return e_success;
}

/* Encode one byte into LSB */
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    for (int i = 0; i < 8; i++)                  // Loop through 8 bits
    {
        char bit = (data >> (7 - i)) & 0x01;    // Extract bit from data
        image_buffer[i] = image_buffer[i] & 0xFE; // Clear LSB
        image_buffer[i] = image_buffer[i] | bit; // Set LSB
    }

    return e_success;
}

/* Encode size into LSB */
Status encode_size_to_lsb(int size, char *imageBuffer)
{
    for (int i = 0; i < 32; i++)                 // Loop through 32 bits
    {
        int bit = (size >> (31 - i)) & 0x01;     // Extract bit
        imageBuffer[i] = imageBuffer[i] & 0xFE;  // Clear LSB
        imageBuffer[i] = imageBuffer[i] | bit;   // Set LSB
    }

    return e_success;
}

/* Perform encoding */
Status do_encoding(EncodeInfo *encInfo)
{
    if (open_files(encInfo) != e_success)        // Open required files
        return e_failure;

    YELLOW("INFO: ## encoding procedure started ##\n");

    if (check_capacity(encInfo) != e_success)   // Check image capacity
        return e_failure;

    if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) != e_success)
        return e_failure;

    if (encode_magic_string(MAGIC_STRING, encInfo) != e_success)
        return e_failure;

    char *extn = strrchr(encInfo->secret_fname, '.'); // Extract file extension
    int extn_size = strlen(extn);                // Calculate extension size

    if (encode_secret_file_extn_size(extn_size, encInfo) != e_success)
        return e_failure;

    if (encode_secret_file_extn(extn, encInfo) != e_success)
        return e_failure;

    if (encode_secret_file_size(encInfo->size_secret_file, encInfo) != e_success)
        return e_failure;

    if (encode_secret_file_data(encInfo) != e_success)
        return e_failure;

    if (copy_remaining_img_data(encInfo->fptr_src_image,
                                encInfo->fptr_stego_image) != e_success)
        return e_failure;

    return e_success;                            // Return success
}
