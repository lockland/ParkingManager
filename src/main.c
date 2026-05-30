#include "parking.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static int find_monthly_client_with_plate(const ParkingContext* context, const char* plate) {
    for (size_t index = 0; index < context->client_count; index++) {
        const Client* client = &context->clients[index];
        if (client->excluded) {
            continue;
        }

        if (parking_find_vehicle_in_client(client, plate) >= 0) {
            return (int)index;
        }
    }

    return -1;
}

static void configure_system(ParkingContext* context) {
    ui_title("Configuracao do Sistema");
    ui_read_string("Nome do estabelecimento: ", context->system.name, sizeof context->system.name);
    context->system.daily_rate = ui_read_float("Valor diaria: ", 0.0f);
    context->system.overnight_rate = ui_read_float("Valor pernoite: ", 0.0f);
    context->system.monthly_rate = ui_read_float("Valor mensalista: ", 0.0f);
    context->system.hourly_rate = ui_read_float("Valor hora: ", 0.0f);
    context->system.half_hour_rate = ui_read_float("Valor meia hora: ", 0.0f);
    context->system.moto_rate = ui_read_float("Valor moto: ", 0.0f);
    context->system.moto_spots = ui_read_int("Quantidade de vagas p/ moto: ", 0, QTD_VAGA - 1);
    context->system.monthly_spots = ui_read_int("Quantidade de vagas p/ mensalistas: ", 0, QTD_VAGA - 1 - context->system.moto_spots);
    ui_read_password("Senha de acesso: ", context->system.password, sizeof context->system.password);

    time_t now = time(NULL);
    struct tm local = *localtime(&now);
    context->system.cash.open_weekday = local.tm_wday;
    context->system.cash.open_monthday = local.tm_mday;
    context->system.cash.open_month = local.tm_mon + 1;
    context->system.first_start = true;
    parking_save(context);
    ui_message("Configuracao salva com sucesso.");
    ui_pause();
}

static void show_reports(const ParkingContext* context) {
    ui_title("Relatorios");
    printf("Faturamento diario: %.2f\n", context->system.cash.daily_revenue);
    printf("Faturamento semanal: %.2f\n", context->system.cash.weekly_revenue);
    printf("Faturamento mensal: %.2f\n", context->system.cash.monthly_revenue);
    ui_pause();
}

static void list_spots(const ParkingContext* context) {
    ui_title("Listar Vagas");
    for (int index = 1; index < QTD_VAGA; index++) {
        const Spot* spot = &context->system.spots[index];
        printf("Vaga %2d - %s - %s - %s\n",
            index,
            spot->status == 1 ? "Ocupada" : "Livre",
            spot->status == 1 ? spot->customer_type : "-",
            spot->status == 1 ? spot->plate : "-");
    }
    ui_pause();
}

static void list_clients(const ParkingContext* context) {
    ui_title("Listar Clientes");
    for (size_t index = 0; index < context->client_count; index++) {
        const Client* client = &context->clients[index];
        if (client->excluded) {
            continue;
        }

        printf("Codigo: %d\n", client->code);
        printf("Nome: %s\n", client->name);
        printf("CPF: %s\n", client->cpf);
        printf("Endereco: %s\n", client->address);
        printf("Telefone: %s\n", client->phone);
        printf("Vagas disponiveis: %d\n", client->available_spots);
        printf("Veiculos cadastrados: %zu\n", client->vehicle_count);

        for (size_t vehicle_index = 0; vehicle_index < client->vehicle_count; vehicle_index++) {
            const Vehicle* vehicle = &client->vehicles[vehicle_index];
            if (vehicle->excluded) {
                continue;
            }
            printf("  - Placa: %s | Modelo: %s | Tipo: %s\n",
                vehicle->plate,
                vehicle->model,
                vehicle->type == 2 ? "Moto" : "Carro");
        }
        printf("\n");
    }
    ui_pause();
}

static void add_client_flow(ParkingContext* context) {
    ui_title("Cadastro de Cliente Mensalista");
    Client client = {0};
    ui_read_string("Nome do cliente: ", client.name, sizeof client.name);
    ui_read_string("CPF do cliente: ", client.cpf, sizeof client.cpf);
    ui_read_string("Endereco do cliente: ", client.address, sizeof client.address);
    ui_read_string("Telefone do cliente: ", client.phone, sizeof client.phone);
    client.available_spots = ui_read_int("Numero de vagas: ", 0, QTD_VEI);

    int add_vehicle = ui_read_int("Cadastrar um veiculo agora? [1]Sim [0]Nao: ", 0, 1);
    while (add_vehicle == 1 && client.vehicle_count < QTD_VEI) {
        Vehicle* vehicle = &client.vehicles[client.vehicle_count++];
        ui_read_string("Modelo do veiculo: ", vehicle->model, sizeof vehicle->model);
        vehicle->type = ui_read_int("Tipo de veiculo [1]Carro [2]Moto: ", 1, 2);
        ui_read_string("Placa do veiculo: ", vehicle->plate, sizeof vehicle->plate);
        vehicle->excluded = false;
        add_vehicle = ui_read_int("Cadastrar outro veiculo? [1]Sim [0]Nao: ", 0, 1);
    }

    if (parking_add_client(context, &client)) {
        parking_save(context);
        ui_message("Cliente mensalista cadastrado.");
    } else {
        ui_message("Nao foi possivel cadastrar o cliente. Limite de clientes atingido.");
    }
    ui_pause();
}

static void search_client_flow(ParkingContext* context) {
    ui_title("Pesquisar / Editar Cliente");
    int code = ui_read_int("Digite o codigo do cliente: ", 1, 9999);
    int index = parking_find_client_by_code(context, code);
    if (index < 0) {
        ui_message("Cliente nao encontrado.");
        ui_pause();
        return;
    }

    Client updated = context->clients[index];
    ui_message("Digite os novos dados. Os campos atuais serao substituidos.");
    ui_read_string("Nome do cliente: ", updated.name, sizeof updated.name);
    ui_read_string("CPF do cliente: ", updated.cpf, sizeof updated.cpf);
    ui_read_string("Endereco do cliente: ", updated.address, sizeof updated.address);
    ui_read_string("Telefone do cliente: ", updated.phone, sizeof updated.phone);
    updated.available_spots = ui_read_int("Numero de vagas: ", 0, QTD_VEI);

    if (parking_update_client(context, index, &updated)) {
        parking_save(context);
        ui_message("Cliente atualizado.");
    } else {
        ui_message("Erro ao atualizar cliente.");
    }
    ui_pause();
}

static void remove_client_flow(ParkingContext* context) {
    ui_title("Excluir Cliente");
    int code = ui_read_int("Digite o codigo do cliente: ", 1, 9999);
    int index = parking_find_client_by_code(context, code);
    if (index < 0) {
        ui_message("Cliente nao encontrado.");
        ui_pause();
        return;
    }

    int confirm = ui_read_int("Deseja excluir este cliente? [1]Sim [0]Nao: ", 0, 1);
    if (confirm == 1 && parking_remove_client(context, index)) {
        parking_save(context);
        ui_message("Cliente excluido.");
    } else {
        ui_message("Operacao cancelada.");
    }
    ui_pause();
}

static void payment_client_flow(ParkingContext* context) {
    ui_title("Pagamento de Mensalista");
    int code = ui_read_int("Digite o codigo do cliente: ", 1, 9999);
    int index = parking_find_client_by_code(context, code);
    if (index < 0) {
        ui_message("Cliente nao encontrado.");
        ui_pause();
        return;
    }

    int confirm = ui_read_int("Confirmar pagamento do mensalista? [1]Sim [0]Nao: ", 0, 1);
    if (confirm != 1) {
        ui_message("Operacao cancelada.");
        ui_pause();
        return;
    }

    Client* client = &context->clients[index];
    time_t now = time(NULL);
    struct tm local = *localtime(&now);
    client->payment_month = local.tm_mon + 1;
    client->payment_day = local.tm_mday;
    context->system.cash.daily_revenue += context->system.monthly_rate;
    parking_save(context);
    ui_message("Pagamento registrado.");
    ui_pause();
}

static void process_client_menu(ParkingContext* context) {
    bool run = true;
    while (run) {
        ui_title("Opcoes Mensalistas");
        printf("[1] Cadastrar Cliente\n");
        printf("[2] Listar Clientes\n");
        printf("[3] Pesquisa / Editar Cliente\n");
        printf("[4] Excluir Cliente\n");
        printf("[5] Pagamento\n");
        printf("[0] Voltar\n");

        int option = ui_read_int("Escolha uma opcao: ", 0, 5);
        switch (option) {
            case 1:
                add_client_flow(context);
                break;
            case 2:
                list_clients(context);
                break;
            case 3:
                search_client_flow(context);
                break;
            case 4:
                remove_client_flow(context);
                break;
            case 5:
                payment_client_flow(context);
                break;
            case 0:
                run = false;
                break;
            default:
                break;
        }
    }
}

static void handle_entry(ParkingContext* context) {
    ui_title("Entrada de Veiculo");
    char plate[15];
    ui_read_string("Digite a placa do veiculo: ", plate, sizeof plate);

    int client_index = find_monthly_client_with_plate(context, plate);
    int vehicle_type = 0;
    const char* customer_type = NULL;
    int client_code = 0;

    if (client_index >= 0) {
        customer_type = "Mensalista";
        client_code = context->clients[client_index].code;
        int vehicle_index = parking_find_vehicle_in_client(&context->clients[client_index], plate);
        if (vehicle_index >= 0) {
            vehicle_type = context->clients[client_index].vehicles[vehicle_index].type;
        }
    } else {
        vehicle_type = ui_read_int("Tipo de veiculo [1]Carro [2]Moto: ", 1, 2);
        int option = ui_read_int("Tipo de cliente [1]Diaria [2]Pernoite [3]Rotativo: ", 1, 3);
        if (option == 1) {
            customer_type = "Diaria";
        } else if (option == 2) {
            customer_type = "Pernoite";
        } else {
            customer_type = "Rotativo";
        }
    }

    int spot_index = -1;
    bool success = parking_register_vehicle(context, plate, vehicle_type, customer_type, client_code, &spot_index);
    if (success) {
        parking_save(context);
        printf("Veiculo estacionado na vaga %d.\n", spot_index);
    } else {
        ui_message("Nao foi possivel estacionar o veiculo. Vaga indisponivel ou placa invalida.");
    }

    ui_pause();
}

static void handle_exit(ParkingContext* context) {
    ui_title("Saida de Veiculo");
    char plate[15];
    ui_read_string("Digite a placa do veiculo: ", plate, sizeof plate);

    float total_due = 0.0f;
    bool is_monthly = false;
    bool success = parking_release_vehicle(context, plate, &total_due, &is_monthly);
    if (success) {
        parking_save(context);
        if (is_monthly) {
            ui_message("Veiculo de mensalista liberado. Nenhum valor a pagar no momento.");
        } else {
            printf("Valor a pagar: %.2f reais\n", total_due);
        }
    } else {
        ui_message("Veiculo nao encontrado ou erro na saida.");
    }
    ui_pause();
}

static bool authenticate_and_configure(ParkingContext* context) {
    if (context->system.first_start) {
        char password[20];
        ui_read_password("Senha de acesso: ", password, sizeof password);
        if (!parking_authenticate_system(context, password)) {
            ui_message("Senha incorreta.");
            ui_pause();
            return false;
        }
    }

    configure_system(context);
    return true;
}

int main(void) {
    ParkingContext context;
    parking_initialize(&context);
    parking_load(&context);

    if (!context.system.first_start) {
        ui_message("Primeira inicializacao. Configure o sistema antes de usar.");
        ui_pause();
        configure_system(&context);
    }

    bool running = true;
    while (running) {
        ui_title(context.system.name[0] ? context.system.name : "Parking Manager");
        printf("[1] Entrada Veiculo\n");
        printf("[2] Saida Veiculo\n");
        printf("[3] Opcoes Mensalistas\n");
        printf("[4] Listar Vagas\n");
        printf("[5] Relatorios\n");
        printf("[6] Configuracao do Sistema\n");
        printf("[0] Sair\n");

        int option = ui_read_int("Escolha uma opcao: ", 0, 6);
        switch (option) {
            case 1:
                handle_entry(&context);
                break;
            case 2:
                handle_exit(&context);
                break;
            case 3:
                process_client_menu(&context);
                break;
            case 4:
                list_spots(&context);
                break;
            case 5:
                show_reports(&context);
                break;
            case 6:
                authenticate_and_configure(&context);
                break;
            case 0:
                parking_save(&context);
                running = false;
                break;
            default:
                break;
        }
    }

    return 0;
}
