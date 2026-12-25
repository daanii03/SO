
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

double globalCuentas(int id_cuentas) { return (double)id_cuentas * 10.5; }

double globalTarjetas(int id_tarjetas) { return (double)id_tarjetas * -2.15; }

int Descuento(int id_cliente) { return (id_cliente % 2 == 0) ? 10 : 5; }

int calculoComisiones(double val_cuentas, double val_tarjetas) {
    if (val_cuentas + val_tarjetas < 1000.0) {
        return 25;
    }
    return 10;
}

#define SIZE 1024

int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Error. Uso: %s <id-cliente> \n", argv[0]);
        exit(1);
    }

    char buffer[SIZE];
    FILE* client = fopen(argv[1], "r");
    int data[2];

    if (!client) {
        fprintf(stderr, "Error. No existe el fichero %s", argv[1]);
        exit(1);
    }

    for (int i = 0; i < 2 && fgets(buffer, SIZE, client) != NULL; i++) {
        data[i] = atoi(buffer);
    }

    int account_id = data[0];
    int card_id = data[1];
    pid_t pids[2];
    int pipes[2][2];
    if (pipe(pipes[0]) < 0 || pipe(pipes[1]) < 0) {
        perror("Error al crear pipe");
        exit(1);
    }

    fclose(client);

    for (int i = 0; i < 2; i++) {
        if ((pids[i] = fork()) < 0) {
            perror("Error en el fork");
            for (int j = 0; j < 2; j++) {
                for (int k = 0; k < 2; k++) close(pipes[j][k]);
            }
            exit(1);
        }

        if (pids[i] == 0) {
            close(pipes[i][0]);
            close(pipes[1 - i][0]);
            close(pipes[1 - i][1]);

            double account_total;
            double card_total;
            if (i == 0) {
                account_total = globalCuentas(account_id);
                write(pipes[i][1], &account_total, sizeof(double));
            } else {
                card_total = globalTarjetas(card_id);
                write(pipes[i][1], &card_total, sizeof(double));
            }
            close(pipes[i][1]);
            exit(0);
        }
    }

    for (int i = 0; i < 2; i++) close(pipes[i][1]);
    double val_accounts, val_cards;
    int discount = Descuento(atoi(argv[1]));

    read(pipes[0][0], &val_accounts, sizeof(double));
    read(pipes[1][0], &val_cards, sizeof(double));
    for (int i = 0; i < 2; i++) close(pipes[i][0]);
    for (int i = 0; i < 2; i++) waitpid(pids[i], NULL, 0);
    int comisions = calculoComisiones(val_accounts, val_cards);
    printf("ID Cliente: %s\n", argv[1]);
    printf("Saldo global cuentas: %g\n", val_accounts);
    printf("Saldo global tarjetas: %g\n", val_cards);
    printf("Comisión: %d\n", comisions);
    printf("Descuento: %d\n", discount);
    return 0;
}
