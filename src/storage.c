#include "storage.h"
#include <stdio.h>
#include <string.h>

static bool open_file_or_create(const char* path, const char* mode, FILE** file) {
    *file = fopen(path, mode);
    return *file != NULL;
}

bool storage_load_system(ParkingSystem* system) {
    FILE* file = NULL;
    if (!open_file_or_create("sistema.bin", "rb", &file)) {
        file = fopen("sistema.bin", "wb");
        if (!file) {
            return false;
        }
        memset(system, 0, sizeof *system);
        fwrite(system, sizeof *system, 1, file);
        fclose(file);
        return true;
    }

    if (fread(system, sizeof *system, 1, file) != 1) {
        memset(system, 0, sizeof *system);
    }

    fclose(file);
    return true;
}

bool storage_save_system(const ParkingSystem* system) {
    FILE* file = fopen("sistema.bin", "wb");
    if (!file) {
        return false;
    }
    size_t written = fwrite(system, sizeof *system, 1, file);
    fclose(file);
    return written == 1;
}

bool storage_load_clients(Client clients[], size_t* count, size_t max_count) {
    FILE* file = fopen("clientes.bin", "rb");
    if (!file) {
        file = fopen("clientes.bin", "wb");
        if (!file) {
            return false;
        }
        fclose(file);
        *count = 0;
        return true;
    }

    *count = 0;
    while (*count < max_count && fread(&clients[*count], sizeof clients[0], 1, file) == 1) {
        (*count)++;
    }

    fclose(file);
    return true;
}

bool storage_save_clients(const Client clients[], size_t count) {
    FILE* file = fopen("clientes.bin", "wb");
    if (!file) {
        return false;
    }

    for (size_t index = 0; index < count; index++) {
        if (fwrite(&clients[index], sizeof clients[0], 1, file) != 1) {
            fclose(file);
            return false;
        }
    }

    fclose(file);
    return true;
}
