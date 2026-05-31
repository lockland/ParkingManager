#include "parking.h"
#include "storage.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static int max_int(int a, int b) {
    return a < b ? b : a;
}

static void clear_spot(Spot* spot) {
    memset(spot, 0, sizeof *spot);
}

static bool is_valid_plate(const char* plate) {
    size_t length = strlen(plate);
    return plate != NULL && (length == 7 || length == 8);
}

static int find_free_spot(const ParkingSystem* system, int start, int end) {
    for (int index = start; index <= end && index < QTD_VAGA; index++) {
        if (system->spots[index].status == 0) {
            return index;
        }
    }
    return -1;
}

static float extra_half_hour(const ParkingSystem* system, int hours, int minutes, int threshold) {
    if (hours <= threshold) {
        return 0.0f;
    }

    int extra_half_periods = (hours - threshold) * 2;
    if (minutes > 0) {
        extra_half_periods += 1;
    }

    return extra_half_periods * system->half_hour_rate;
}

static float calculate_parking_charge(const ParkingSystem* system, const Spot* spot) {
    time_t now = time(NULL);
    int elapsed = (int)difftime(now, spot->entry);
    int hours = elapsed / 3600;
    int minutes = (elapsed % 3600) / 60;

    if (strcmp(spot->customer_type, "Mensalista") == 0) {
        return 0.0f;
    }

    if (strcmp(spot->customer_type, "Rotativo") == 0) {
        if (hours <= 1) {
            return system->hourly_rate;
        }

        if (hours < 8) {
            float fee = system->hourly_rate;
            fee += (hours - 1) * 2.0f * system->half_hour_rate;
            if (minutes > 0) {
                fee += system->half_hour_rate;
            }
            return fee;
        }

        float fee = system->daily_rate;
        if (hours < 10) {
            if (minutes > 0) {
                fee += system->half_hour_rate;
            }
            return fee;
        }

        return system->daily_rate + extra_half_hour(system, hours, minutes, 10);
    }

    if (strcmp(spot->customer_type, "Diaria") == 0) {
        if (hours <= 10) {
            return system->daily_rate;
        }
        return system->daily_rate + extra_half_hour(system, hours, minutes, 10);
    }

    if (strcmp(spot->customer_type, "Pernoite") == 0) {
        if (hours <= 10) {
            return system->overnight_rate;
        }
        return system->overnight_rate + extra_half_hour(system, hours, minutes, 10);
    }

    return system->daily_rate;
}

void parking_initialize(ParkingContext* context) {
    memset(context, 0, sizeof *context);
}

void parking_load(ParkingContext* context) {
    storage_load_system(&context->system);
    storage_load_clients(context->clients, &context->client_count, MAX_CLIENTES);
}

void parking_save(const ParkingContext* context) {
    storage_save_system(&context->system);
    storage_save_clients(context->clients, context->client_count);
}

int parking_find_client_by_code(const ParkingContext* context, int code) {
    if (code <= 0) {
        return -1;
    }

    for (size_t index = 0; index < context->client_count; index++) {
        if (!context->clients[index].excluded && context->clients[index].code == code) {
            return (int)index;
        }
    }

    return -1;
}

int parking_find_spot_by_plate(const ParkingSystem* system, const char* plate) {
    if (!is_valid_plate(plate)) {
        return -1;
    }

    for (int index = 1; index < QTD_VAGA; index++) {
        if (system->spots[index].status == 1 && strcmp(system->spots[index].plate, plate) == 0) {
            return index;
        }
    }
    return -1;
}

int parking_find_vehicle_in_client(const Client* client, const char* plate) {
    if (!is_valid_plate(plate)) {
        return -1;
    }

    for (size_t index = 0; index < client->vehicle_count; index++) {
        if (!client->vehicles[index].excluded && strcmp(client->vehicles[index].plate, plate) == 0) {
            return (int)index;
        }
    }

    return -1;
}

bool parking_add_client(ParkingContext* context, Client* client) {
    if (context->client_count >= MAX_CLIENTES || client == NULL) {
        return false;
    }

    int max_code = 0;
    for (size_t index = 0; index < context->client_count; index++) {
        max_code = max_int(max_code, context->clients[index].code);
    }

    client->code = max_code + 1;
    client->excluded = false;

    if (client->vehicle_count > QTD_VEI) {
        client->vehicle_count = QTD_VEI;
    }

    context->clients[context->client_count++] = *client;
    return true;
}

bool parking_remove_client(ParkingContext* context, size_t index) {
    if (index >= context->client_count) {
        return false;
    }

    context->clients[index].excluded = true;
    for (size_t vehicle_index = 0; vehicle_index < context->clients[index].vehicle_count; vehicle_index++) {
        context->clients[index].vehicles[vehicle_index].excluded = true;
    }

    return true;
}

bool parking_update_client(ParkingContext* context, size_t index, const Client* updated) {
    if (index >= context->client_count || updated == NULL) {
        return false;
    }

    Client copy = *updated;
    copy.code = context->clients[index].code;
    copy.excluded = context->clients[index].excluded;
    context->clients[index] = copy;
    return true;
}

bool parking_register_vehicle(
    ParkingContext* context,
    const char* plate,
    int vehicle_type,
    const char* customer_type,
    int client_code,
    int* out_spot_index) {

    if (!is_valid_plate(plate) || customer_type == NULL || out_spot_index == NULL) {
        return false;
    }

    if (parking_find_spot_by_plate(&context->system, plate) >= 0) {
        return false;
    }

    int start = 1;
    int end = QTD_VAGA - 1 - context->system.monthly_spots;
    bool monthly_client = false;
    int client_index = -1;

    if (strcmp(customer_type, "Mensalista") == 0) {
        client_index = parking_find_client_by_code(context, client_code);
        if (client_index < 0) {
            return false;
        }

        Client* client = &context->clients[client_index];
        if (client->available_spots <= 0) {
            return false;
        }

        if (parking_find_vehicle_in_client(client, plate) < 0) {
            return false;
        }

        start = QTD_VAGA - context->system.monthly_spots;
        end = QTD_VAGA - 1;
        monthly_client = true;
    } else if (vehicle_type == 2) {
        end = context->system.moto_spots;
        start = 1;
    } else {
        start = context->system.moto_spots + 1;
    }

    int spot_index = find_free_spot(&context->system, start, end);
    if (spot_index < 0) {
        return false;
    }

    Spot* spot = &context->system.spots[spot_index];
    spot->status = 1;
    spot->vehicle_type = vehicle_type;
    spot->entry = time(NULL);
    strncpy(spot->plate, plate, sizeof spot->plate - 1);
    spot->plate[sizeof spot->plate - 1] = '\0';
    strncpy(spot->customer_type, customer_type, sizeof spot->customer_type - 1);
    spot->customer_type[sizeof spot->customer_type - 1] = '\0';

    context->system.occupied_spots++;

    if (monthly_client) {
        context->clients[client_index].available_spots--;
    }

    *out_spot_index = spot_index;
    return true;
}

bool parking_release_vehicle(
    ParkingContext* context,
    const char* plate,
    float* total_due,
    bool* is_monthly) {

    if (!is_valid_plate(plate) || total_due == NULL || is_monthly == NULL) {
        return false;
    }

    int spot_index = parking_find_spot_by_plate(&context->system, plate);
    if (spot_index < 0) {
        return false;
    }

    Spot* spot = &context->system.spots[spot_index];
    float amount = calculate_parking_charge(&context->system, spot);
    bool monthly = strcmp(spot->customer_type, "Mensalista") == 0;

    if (!monthly) {
        context->system.cash.daily_revenue += amount;
    }

    context->system.occupied_spots--;

    if (monthly) {
        *is_monthly = true;
        for (size_t client_index = 0; client_index < context->client_count; client_index++) {
            Client* client = &context->clients[client_index];
            if (client->excluded) {
                continue;
            }
            if (parking_find_vehicle_in_client(client, plate) >= 0) {
                client->available_spots++;
                break;
            }
        }
    } else {
        *is_monthly = false;
    }

    *total_due = monthly ? 0.0f : amount;
    clear_spot(spot);
    return true;
}

void parking_generate_reports(const ParkingContext* context) {
    (void)context;
}

bool parking_authenticate_system(const ParkingContext* context, const char* password) {
    if (!context || !password) {
        return false;
    }
    return strcmp(context->system.password, password) == 0;
}
