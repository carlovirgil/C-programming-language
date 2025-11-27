#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <time.h>
#include <string.h>
#include <errno.h>

#define NUM_COMMANDS 5

// Estructura para almacenar la información de cada proceso hijo
typedef struct {
    pid_t pid;
    char *command_name;
    int exit_status;
    struct timeval start_time;
    struct timeval end_time;
    double execution_time_ms;
    int index;
} ProcessInfo;

// Función para calcular la diferencia de tiempo en milisegundos (Advanced Requirement)
double time_diff_ms(struct timeval *start, struct timeval *end) {
    long seconds = end->tv_sec - start->tv_sec;
    long micros = end->tv_usec - start->tv_usec;
    return (double)seconds * 1000.0 + (double)micros / 1000.0;
}

// Array global de comandos a ejecutar
char *commands[NUM_COMMANDS][3] = {
    {"ls", "-l", NULL},
    {"date", NULL, NULL},
    {"whoami", NULL, NULL},
    {"pwd", NULL, NULL},
    {"ps", "aux", NULL}
};

int main() {
    ProcessInfo processes[NUM_COMMANDS];
    pid_t parent_pid = getpid();
    struct timeval total_start, total_end;
    
    // Iniciar seguimiento del tiempo total
    gettimeofday(&total_start, NULL);

    // Inicializar la estructura de información de procesos
    for (int i = 0; i < NUM_COMMANDS; i++) {
        processes[i].pid = 0;
        processes[i].command_name = commands[i][0];
        processes[i].exit_status = -1; 
        processes[i].index = i;
        processes[i].execution_time_ms = 0.0;
    }

    printf("=== Process Monitor ===\n");
    printf("Parent PID: %d\n\n", parent_pid);
    printf("Creating child processes...\n");

    // --- Bucle de Creación de Procesos (fork) ---
    for (int i = 0; i < NUM_COMMANDS; i++) {
        pid_t rc = fork();
        
        if (rc < 0) {
            // Manejo de error de fork (Advanced Requirement)
            fprintf(stderr, "ERROR: Fork failed for command %s. Reason: %s\n", 
                    commands[i][0], strerror(errno));
            // No salir para intentar crear los procesos restantes
        } else if (rc == 0) {
            // Proceso Hijo
            
            // Registrar el tiempo de inicio justo antes de exec
            gettimeofday(&(processes[i].start_time), NULL);

            printf("Child %d (PID: %d) executing: %s\n", 
                   i, getpid(), commands[i][0]);
            
            // Ejecutar el comando (execvp)
            execvp(commands[i][0], commands[i]);
            
            // Si execvp retorna, falló (Manejo de error de exec - Advanced Requirement)
            fprintf(stderr, "ERROR: Exec failed for command: %s. Reason: %s\n", 
                    commands[i][0], strerror(errno));
            exit(127); // Código de error estándar para comando no encontrado
        } else {
            // Proceso Padre
            processes[i].pid = rc;
            // Registrar el tiempo de inicio del hijo (en el contexto del padre)
            gettimeofday(&(processes[i].start_time), NULL);
            printf("Parent created child %d with PID: %d\n", i, rc);
        }
    }
    
    printf("\nChild processes executing...\n\n");
    
    // --- Bucle de Monitoreo de Procesos (wait) ---
    // Esperar a que todos los hijos completen y recolectar estados
    for (int i = 0; i < NUM_COMMANDS; i++) {
        int status;
        pid_t wc = wait(&status);
        
        // Registrar el tiempo de finalización cuando wait() retorna
        struct timeval end_time;
        gettimeofday(&end_time, NULL);

        if (wc == -1) {
            fprintf(stderr, "ERROR: Wait failed. Reason: %s\n", strerror(errno));
            continue; 
        }
        
        // Buscar qué estructura de hijo coincide con el PID retornado (wc)
        int child_index = -1;
        for (int j = 0; j < NUM_COMMANDS; j++) {
            if (processes[j].pid == wc) {
                child_index = j;
                // Calcular y almacenar el tiempo de ejecución (Advanced Requirement)
                processes[j].end_time = end_time; 
                processes[j].execution_time_ms = time_diff_ms(&(processes[j].start_time), &end_time);
                break;
            }
        }
        
        // Actualizar el estado de salida
        if (child_index != -1) {
             if (WIFEXITED(status)) {
                processes[child_index].exit_status = WEXITSTATUS(status);
            } else if (WIFSIGNALED(status)) {
                // Terminación anormal por señal (e.g., Segfault)
                processes[child_index].exit_status = 128 + WTERMSIG(status); 
            } else {
                processes[child_index].exit_status = -2; // Terminación anormal desconocida
            }
        }
    }
    
    // Detener seguimiento del tiempo total
    gettimeofday(&total_end, NULL);
    double total_execution_time = time_diff_ms(&total_start, &total_end) / 1000.0; // Convertir a segundos

    // --- Impresión de Resultados ---
    printf("\nProcess Results:\n");
    printf("----------------------------------------------------------------------------------\n");
    printf("%-5s | %-10s | %-15s | %-15s | %-15s\n", 
           "Idx", "PID", "Command", "Exit Status", "Exec Time (ms)");
    printf("----------------------------------------------------------------------------------\n");
    
    for (int i = 0; i < NUM_COMMANDS; i++) {
        printf("%-5d | %-10d | %-15s | %-15d | %-15.3f\n",
               processes[i].index,
               processes[i].pid,
               processes[i].command_name,
               processes[i].exit_status,
               processes[i].execution_time_ms);
    }
    printf("----------------------------------------------------------------------------------\n");
    
    printf("\nTotal execution time (Parent's perspective): %.3f seconds\n", total_execution_time);

    return 0;
}