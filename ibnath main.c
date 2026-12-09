/*
 * STUDENT_24.BIN decoder
 * Compile: gcc decoder.c -o decoder
 * Run:     ./decoder STUDENT_24.bin
 *
 * The file uses a 16-byte header followed by 20 fixed 48-byte records.
 * All multi-byte fields are little-endian.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define HEADER_SIZE 16
#define RECORD_SIZE 48

static uint16_t read_u16(const unsigned char *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}
static uint32_t read_u32(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static void copy_string(char *out, size_t out_size,
                        const unsigned char *in, size_t in_size) {
    size_t n = 0;
    while (n < in_size && in[n] != '\0' && n + 1 < out_size) {
        out[n] = (char)in[n];
        n++;
    }
    out[n] = '\0';
}

int main(int argc, char *argv[]) {
    const char *filename = (argc >= 2) ? argv[1] : "STUDENT_24.bin";
    FILE *fp = fopen(filename, "rb");
    unsigned char header[HEADER_SIZE];

    if (fp == NULL) {
        printf("Error: cannot open %s\n", filename);
        return 1;
    }
    if (fread(header, 1, HEADER_SIZE, fp) != HEADER_SIZE) {
        printf("Error: file is too small to contain the header.\n");
        fclose(fp);
        return 1;
    }

    if (memcmp(header, "CIUF", 4) != 0) {
        printf("Warning: unexpected magic signature: %.4s\n", header);
    }

    uint16_t version = read_u16(header + 4);
    uint16_t count = read_u16(header + 6);
    uint16_t record_size = read_u16(header + 8);
    uint16_t header_size = read_u16(header + 10);

    printf("BINARY FILE DECODER\n");
    printf("Magic: %.4s\n", header);
    printf("Version: %u\n", version);
    printf("Record count: %u\n", count);
    printf("Record size: %u bytes\n", record_size);
    printf("Header size: %u bytes\n\n", header_size);

    if (record_size != RECORD_SIZE || header_size != HEADER_SIZE) {
        printf("Error: unsupported record/header size.\n");
        fclose(fp);
        return 1;
    }

    for (uint16_t i = 0; i < count; i++) {
        unsigned char rec[RECORD_SIZE];
        char name[17];
        if (fread(rec, 1, RECORD_SIZE, fp) != RECORD_SIZE) {
            printf("Error: incomplete record %u.\n", i + 1);
            break;
        }

        uint16_t field1 = read_u16(rec);
        uint16_t type = read_u16(rec + 2);
        uint16_t length = read_u16(rec + 4);
        uint16_t field2 = read_u16(rec + 6);
        copy_string(name, sizeof(name), rec + 8, 16);

        if (length > 24) {
            printf("Record %u: invalid data length %u\n\n", i + 1, length);
            continue;
        }

        printf("Record %u\n", i + 1);
        printf("  Name: %s\n", name);
        printf("  Field 1: %u (0x%04X)\n", field1, field1);
        printf("  Type: 0x%04X\n", type);
        printf("  Data length: %u\n", length);
        printf("  Field 2: %u (0x%04X)\n", field2, field2);

        if (strstr(name, ".txt") != NULL) {
            char text[25];
            copy_string(text, sizeof(text), rec + 24, length);
            printf("  Text: %s\n", text);
        } else if (strstr(name, ".gps") != NULL && length >= 8) {
            uint32_t lat_bits = read_u32(rec + 24);
            uint32_t lon_bits = read_u32(rec + 28);
            float latitude, longitude;
            memcpy(&latitude, &lat_bits, sizeof(float));
            memcpy(&longitude, &lon_bits, sizeof(float));
            printf("  Float values: %.6f, %.6f\n", latitude, longitude);
            if (type != 0x03A1)
                printf("  WARNING: unexpected GPS type code.\n");
        } else {
            printf("  Payload values (little-endian uint32):");
            for (unsigned int j = 0; j + 4 <= length; j += 4) {
                printf(" %u", read_u32(rec + 24 + j));
            }
            printf("\n  Payload hex:");
            for (unsigned int j = 0; j < length; j++)
                printf(" %02X", rec[24 + j]);
            printf("\n");
        }
        printf("\n");
    }

    fclose(fp);
    return 0;
}
