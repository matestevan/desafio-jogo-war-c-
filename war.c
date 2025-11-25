
// war.c
// Compilar: gcc -std=c11 -Wall -Wextra -o war war.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_NAME_LEN 100

typedef enum { MISSION_CONQUER_N, MISSION_CONTROL_COLOR } MissionType;

typedef struct {
    char *name;     // nome do território
    char *color;    // cor/proprietário (string simples)
    int troops;     // número de tropas
} Territory;

typedef struct {
    MissionType type;
    int targetN;        // para MISSION_CONQUER_N
    char *targetColor;  // para MISSION_CONTROL_COLOR
    int completed;      // 0/1
} Mission;

/* ---------- helpers de alocação de string (evita strdup não-portável) ---------- */
char *strdup_local(const char *s) {
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

/* ---------- criação e liberação de territórios ---------- */
Territory *create_territories(int n) {
    if (n <= 0) return NULL;
    Territory *arr = malloc(sizeof(Territory) * n);
    if (!arr) return NULL;
    for (int i = 0; i < n; ++i) {
        arr[i].name = NULL;
        arr[i].color = NULL;
        arr[i].troops = 0;
    }
    return arr;
}

void free_territories(Territory *arr, int n) {
    if (!arr) return;
    for (int i = 0; i < n; ++i) {
        free(arr[i].name);
        free(arr[i].color);
    }
    free(arr);
}

/* ---------- criação e liberação de missões ---------- */
Mission *create_missions(int m) {
    if (m <= 0) return NULL;
    Mission *ms = malloc(sizeof(Mission) * m);
    if (!ms) return NULL;
    for (int i = 0; i < m; ++i) {
        ms[i].type = MISSION_CONQUER_N;
        ms[i].targetN = 0;
        ms[i].targetColor = NULL;
        ms[i].completed = 0;
    }
    return ms;
}

void free_missions(Mission *ms, int m) {
    if (!ms) return;
    for (int i = 0; i < m; ++i) free(ms[i].targetColor);
    free(ms);
}

/* ---------- utilitário de entrada segura ---------- */
void read_line(char *buffer, int size) {
    if (!fgets(buffer, size, stdin)) {
        buffer[0] = '\0';
        return;
    }
    size_t L = strlen(buffer);
    if (L > 0 && buffer[L-1] == '\n') buffer[L-1] = '\0';
}

/* ---------- funções para manipular territórios ---------- */
void set_territory(Territory *t, const char *name, const char *color, int troops) {
    if (!t) return;
    free(t->name);
    free(t->color);
    t->name = strdup_local(name);
    t->color = strdup_local(color);
    t->troops = troops;
}

void print_territories(Territory *arr, int n) {
    if (!arr) return;
    printf("---- Territórios (%d) ----\n", n);
    for (int i = 0; i < n; ++i) {
        printf("[%d] %s | Cor: %s | Tropas: %d\n",
               i, arr[i].name ? arr[i].name : "(vazio)",
               arr[i].color ? arr[i].color : "(sem dono)",
               arr[i].troops);
    }
    printf("-------------------------\n");
}

/* ---------- rolagem de dados e comparação (simula Risk) ---------- */
/* retorna array de 'count' inteiros alocados dinamicamente (caller libera) */
int *roll_dice(int count) {
    if (count <= 0) return NULL;
    int *d = malloc(sizeof(int) * count);
    if (!d) return NULL;
    for (int i = 0; i < count; ++i) d[i] = (rand() % 6) + 1;
    return d;
}

/* comparador para qsort decrescente */
int cmp_desc(const void *a, const void *b) {
    int ia = *(const int *)a;
    int ib = *(const int *)b;
    return ib - ia;
}

/* resolve batalha entre índices de territórios; retorna 1 se atacante conquista (defensor fica com 0 tropas), 0 caso contrário */
int attack(Territory *arr, int attacker_idx, int defender_idx) {
    if (!arr) return 0;
    Territory *att = &arr[attacker_idx];
    Territory *def = &arr[defender_idx];
    if (att->troops < 2) {
        printf("Ataque inválido: atacante precisa ter pelo menos 2 tropas (uma para ficar e outra para atacar).\n");
        return 0;
    }
    if (attacker_idx == defender_idx) {
        printf("Não é possível atacar o mesmo território.\n");
        return 0;
    }

    int attackDice = att->troops - 1; // só pode atacar com tropas-1
    if (attackDice > 3) attackDice = 3;
    int defendDice = def->troops;
    if (defendDice > 2) defendDice = 2;

    int *ad = roll_dice(attackDice);
    int *dd = roll_dice(defendDice);
    qsort(ad, attackDice, sizeof(int), cmp_desc);
    qsort(dd, defendDice, sizeof(int), cmp_desc);

    printf("Dados atacante (%d): ", attackDice);
    for (int i = 0; i < attackDice; ++i) printf("%d ", ad[i]);
    printf("\nDados defensor (%d): ", defendDice);
    for (int i = 0; i < defendDice; ++i) printf("%d ", dd[i]);
    printf("\n");

    int comparisons = (attackDice < defendDice) ? attackDice : defendDice;
    int attackerLoss = 0, defenderLoss = 0;
    for (int i = 0; i < comparisons; ++i) {
        if (ad[i] > dd[i]) defenderLoss++;
        else attackerLoss++;
    }

    att->troops -= attackerLoss;
    def->troops -= defenderLoss;

    printf("Resultado: atacante perde %d tropas, defensor perde %d tropas\n", attackerLoss, defenderLoss);
    if (ad) free(ad);
    if (dd) free(dd);

    if (def->troops <= 0) {
        printf("Território %s foi conquistado por %s!\n", def->name, att->color ? att->color : "(atacante sem cor)");
        // transferir território: definir cor do defensor para cor do atacante e mover no mínimo 1 tropa (opcional: mover mais)
        free(def->color);
        def->color = strdup_local(att->color ? att->color : "Conquistador");
        // mover tropas: obrigar o atacante a mover ao menos 1 tropa (aqui movemos 1)
        def->troops = 1;
        att->troops -= 1; // mover 1 tropa para novo território
        if (att->troops < 0) att->troops = 0;
        return 1;
    }
    return 0;
}

/* ---------- sistema de missões ---------- */
void assign_mission_conquer_n(Mission *m, int n) {
    if (!m) return;
    m->type = MISSION_CONQUER_N;
    m->targetN = n;
    free(m->targetColor);
    m->targetColor = NULL;
    m->completed = 0;
}

void assign_mission_control_color(Mission *m, const char *color) {
    if (!m) return;
    m->type = MISSION_CONTROL_COLOR;
    m->targetN = 0;
    free(m->targetColor);
    m->targetColor = strdup_local(color);
    m->completed = 0;
}

/* verifica missões com base no estado atual dos territórios */
void evaluate_missions(Mission *ms, int mcount, Territory *arr, int n) {
    if (!ms || !arr) return;
    for (int i = 0; i < mcount; ++i) {
        if (ms[i].type == MISSION_CONQUER_N) {
            int owned = 0;
            for (int j = 0; j < n; ++j) {
                if (arr[j].color && strcmp(arr[j].color, "") != 0) {
                    // assumimos que missão de "conquistar N" refere-se a possuir N territórios qualquer
                    // (poderia ser refinada por jogador)
                    owned++;
                }
            }
            ms[i].completed = (owned >= ms[i].targetN) ? 1 : 0;
        } else if (ms[i].type == MISSION_CONTROL_COLOR) {
            int allMatch = 1;
            for (int j = 0; j < n; ++j) {
                if (!arr[j].color || strcmp(arr[j].color, ms[i].targetColor) != 0) {
                    allMatch = 0;
                    break;
                }
            }
            ms[i].completed = allMatch ? 1 : 0;
        }
    }
}

void print_missions(Mission *ms, int mcount) {
    if (!ms) return;
    printf("---- Missões (%d) ----\n", mcount);
    for (int i = 0; i < mcount; ++i) {
        printf("[%d] ", i);
        if (ms[i].type == MISSION_CONQUER_N) {
            printf("Conquer at least %d territories. ", ms[i].targetN);
        } else if (ms[i].type == MISSION_CONTROL_COLOR) {
            printf("Control all territories with color \"%s\". ", ms[i].targetColor ? ms[i].targetColor : "(?)");
        }
        printf("Status: %s\n", ms[i].completed ? "COMPLETED" : "INCOMPLETE");
    }
    printf("----------------------\n");
}

/* ---------- menu interativo simplificado ---------- */
int main(void) {
    srand((unsigned)time(NULL));
    int nTerr = 0, nMissions = 0;
    Territory *territories = NULL;
    Mission *missions = NULL;
    char buffer[256];

    printf("=== Sistema simplificado WAR (Risk-like) em C ===\n");

    while (1) {
        printf("\nMenu:\n");
        printf("1) Criar/Redefinir vetor de territórios\n");
        printf("2) Cadastrar território\n");
        printf("3) Listar territórios\n");
        printf("4) Criar missões\n");
        printf("5) Atribuir missão (exemplo rápido)\n");
        printf("6) Listar missões e avaliar\n");
        printf("7) Simular ataque entre territórios\n");
        printf("8) Sair\n");
        printf("Escolha: ");
        read_line(buffer, sizeof(buffer));
        int choice = atoi(buffer);

        if (choice == 1) {
            printf("Quantos territórios deseja criar? ");
            read_line(buffer, sizeof(buffer));
            int n = atoi(buffer);
            if (n <= 0) { printf("Número inválido.\n"); continue; }
            free_territories(territories, nTerr);
            territories = create_territories(n);
            if (!territories) { printf("Erro de memória.\n"); nTerr = 0; continue; }
            nTerr = n;
            printf("Vetor de %d territórios criado.\n", nTerr);
        } else if (choice == 2) {
            if (nTerr <= 0) { printf("Crie o vetor de territórios primeiro (opção 1).\n"); continue; }
            printf("Índice do território (0 .. %d): ", nTerr-1);
            read_line(buffer, sizeof(buffer));
            int idx = atoi(buffer);
            if (idx < 0 || idx >= nTerr) { printf("Índice inválido.\n"); continue; }
            printf("Nome: ");
            read_line(buffer, sizeof(buffer));
            char name[MAX_NAME_LEN];
            strncpy(name, buffer, MAX_NAME_LEN); name[MAX_NAME_LEN-1]='\0';
            printf("Cor/proprietário (string): ");
            read_line(buffer, sizeof(buffer));
            char color[MAX_NAME_LEN];
            strncpy(color, buffer, MAX_NAME_LEN); color[MAX_NAME_LEN-1]='\0';
            printf("Quantidade de tropas (inteiro): ");
            read_line(buffer, sizeof(buffer));
            int troops = atoi(buffer);
            if (troops < 0) troops = 0;
            set_territory(&territories[idx], name, color, troops);
            printf("Território cadastrado em índice %d.\n", idx);
        } else if (choice == 3) {
            if (nTerr <= 0) { printf("Nenhum território criado.\n"); continue; }
            print_territories(territories, nTerr);
        } else if (choice == 4) {
            printf("Quantas missões deseja criar? ");
            read_line(buffer, sizeof(buffer));
            int m = atoi(buffer);
            if (m <= 0) { printf("Número inválido.\n"); continue; }
            free_missions(missions, nMissions);
            missions = create_missions(m);
            if (!missions) { printf("Erro de memória.\n"); nMissions = 0; continue; }
            nMissions = m;
            printf("%d missões criadas (você deve atribuir tipo/target a cada uma - use opção 5 para exemplo rápido).\n", nMissions);
        } else if (choice == 5) {
            if (!missions || nMissions == 0) { printf("Crie missões primeiro (opção 4).\n"); continue; }
            // atribui duas missões exemplo (pode ser adaptado)
            if (nMissions >= 1) assign_mission_conquer_n(&missions[0], 3); // conquistar >=3 territórios
            if (nMissions >= 2) assign_mission_control_color(&missions[1], "Vermelho"); // controlar cor "Vermelho"
            printf("Missões de exemplo atribuídas (veja opção 6).\n");
        } else if (choice == 6) {
            if (!missions || nMissions == 0) { printf("Nenhuma missão criada.\n"); continue; }
            evaluate_missions(missions, nMissions, territories, nTerr);
            print_missions(missions, nMissions);
        } else if (choice == 7) {
            if (nTerr <= 1) { printf("Precisa de pelo menos 2 territórios para atacar.\n"); continue; }
            printf("Índice do território atacante: ");
            read_line(buffer, sizeof(buffer));
            int a = atoi(buffer);
            printf("Índice do território defensor: ");
            read_line(buffer, sizeof(buffer));
            int d = atoi(buffer);
            if (a < 0 || a >= nTerr || d < 0 || d >= nTerr) { printf("Índices inválidos.\n"); continue; }
            attack(territories, a, d);
        } else if (choice == 8) {
            printf("Saindo. Liberando memória...\n");
            break;
        } else {
            printf("Opção inválida.\n");
        }
    }

    free_territories(territories, nTerr);
    free_missions(missions, nMissions);
    return 0;
}
