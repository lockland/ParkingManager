#ifndef STORAGE_H
#define STORAGE_H

#include <stddef.h>
#include "parking.h"

bool storage_load_system(ParkingSystem* system);
bool storage_save_system(const ParkingSystem* system);
bool storage_load_clients(Client clients[], size_t* count, size_t max_count);
bool storage_save_clients(const Client clients[], size_t count);

#endif
