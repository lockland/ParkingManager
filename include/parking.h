#ifndef PARKING_H
#define PARKING_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

#define QTD_VEI 5
#define QTD_VAGA 26
#define MAX_CLIENTES 64

typedef struct {
    char model[50];
    char plate[15];
    int type;
    bool excluded;
} Vehicle;

typedef struct {
    char name[80];
    char address[80];
    char phone[15];
    char cpf[14];
    int code;
    bool excluded;
    int available_spots;
    int payment_day;
    int payment_month;
    size_t vehicle_count;
    Vehicle vehicles[QTD_VEI];
} Client;

typedef struct {
    char customer_type[20];
    char plate[15];
    int status;
    time_t entry;
    int vehicle_type;
} Spot;

typedef struct {
    int open_weekday;
    int open_monthday;
    int open_month;
    float daily_revenue;
    float weekly_revenue;
    float monthly_revenue;
} CashRegister;

typedef struct {
    char name[80];
    char password[20];
    CashRegister cash;
    float overnight_rate;
    float daily_rate;
    float monthly_rate;
    float half_hour_rate;
    float hourly_rate;
    float moto_rate;
    bool first_start;
    int occupied_spots;
    int moto_spots;
    int monthly_spots;
    Spot spots[QTD_VAGA];
} ParkingSystem;

typedef struct {
    ParkingSystem system;
    Client clients[MAX_CLIENTES];
    size_t client_count;
} ParkingContext;

void parking_initialize(ParkingContext* context);
void parking_load(ParkingContext* context);
void parking_save(const ParkingContext* context);

int parking_find_client_by_code(const ParkingContext* context, int code);
int parking_find_spot_by_plate(const ParkingSystem* system, const char* plate);
int parking_find_vehicle_in_client(const Client* client, const char* plate);

bool parking_add_client(ParkingContext* context, Client* client);
bool parking_remove_client(ParkingContext* context, size_t index);
bool parking_update_client(ParkingContext* context, size_t index, const Client* updated);

bool parking_register_vehicle(
    ParkingContext* context,
    const char* plate,
    int vehicle_type,
    const char* customer_type,
    int client_code,
    int* out_spot_index);

bool parking_release_vehicle(
    ParkingContext* context,
    const char* plate,
    float* total_due,
    bool* is_monthly);

void parking_generate_reports(const ParkingContext* context);

bool parking_authenticate_system(const ParkingContext* context, const char* password);

#endif
