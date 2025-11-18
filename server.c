#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define PORT 12345
#define MAX_TASK_LEN 256

typedef struct TaskNode {
    char task[MAX_TASK_LEN];
    char due_date[11];  // Format: yyyy/mm/dd
    struct TaskNode* next;
} TaskNode;

typedef struct User {
    char username[50];
    TaskNode* tasks;
    struct User* next;
} User;

User* users = NULL;
pthread_mutex_t users_mutex = PTHREAD_MUTEX_INITIALIZER;

// ===== User and Task Management =====

User* get_or_create_user(const char* username) {
    pthread_mutex_lock(&users_mutex);
    User* curr = users;
    while (curr) {
        if (strcmp(curr->username, username) == 0) {
            pthread_mutex_unlock(&users_mutex);
            return curr;
        }
        curr = curr->next;
    }

    User* new_user = (User*)malloc(sizeof(User));
    strcpy(new_user->username, username);
    new_user->tasks = NULL;
    new_user->next = users;
    users = new_user;
    pthread_mutex_unlock(&users_mutex);
    return new_user;
}

void add_task(User* user, const char* input) {
    TaskNode* new_task = (TaskNode*)malloc(sizeof(TaskNode));
    new_task->next = NULL;

    char temp[MAX_TASK_LEN];
    strncpy(temp, input, MAX_TASK_LEN);
    temp[MAX_TASK_LEN - 1] = '\0';

    char* last_space = strrchr(temp, ' ');
    if (last_space && strlen(last_space + 1) == 10 && last_space[5] == '/' && last_space[8] == '/') {
        strcpy(new_task->due_date, last_space + 1);
        *last_space = '\0'; // Cut off date from task
        strncpy(new_task->task, temp, MAX_TASK_LEN);
    } else {
        strncpy(new_task->task, input, MAX_TASK_LEN);
        strcpy(new_task->due_date, "N/A");
    }

    if (!user->tasks) {
        user->tasks = new_task;
    } else {
        TaskNode* curr = user->tasks;
        while (curr->next) curr = curr->next;
        curr->next = new_task;
    }
}

int delete_task(User* user, int index) {
    if (!user->tasks) return 0;
    TaskNode *curr = user->tasks, *prev = NULL;
    int i = 1;

    while (curr && i < index) {
        prev = curr;
        curr = curr->next;
        i++;
    }

    if (!curr) return 0;

    if (!prev) {
        user->tasks = curr->next;
    } else {
        prev->next = curr->next;
    }
    free(curr);
    return 1;
}

void list_tasks(User* user, char* buffer, size_t size) {
    if (!user->tasks) {
        snprintf(buffer, size, "No tasks.\n");
        return;
    }

    buffer[0] = '\0';
    TaskNode* curr = user->tasks;
    int i = 1;
    while (curr) {
        char line[300];
        snprintf(line, sizeof(line), "%d. %s (%s)\n", i++, curr->task, curr->due_date);
        strncat(buffer, line, size - strlen(buffer) - 1);
        curr = curr->next;
    }
}

void print_user_tasks_to_console(User* user) {
    printf("\n[%s's Task List]\n", user->username);
    if (!user->tasks) {
        printf("No tasks.\n");
    } else {
        TaskNode* curr = user->tasks;
        int i = 1;
        while (curr) {
            printf("%d. %s (%s)\n", i++, curr->task, curr->due_date);
            curr = curr->next;
        }
    }
    printf("-------------------------\n");
}

// ===== Client Handler Thread =====

void* handle_client(void* arg) {
    int client_sock = *(int*)arg;
    free(arg);

    char buffer[1024];
    char username[50];

    send(client_sock, "Enter username:\n", 16, 0);
    int valread = read(client_sock, username, sizeof(username) - 1);
    if (valread <= 0) {
        close(client_sock);
        return NULL;
    }
    username[valread] = '\0';
    username[strcspn(username, "\r\n")] = 0;

    User* user = get_or_create_user(username);

    send(client_sock, "Welcome! Commands: ADD <task> <yyyy/mm/dd>, LIST, DELETE <num>, EXIT\n", 70, 0);

    while (1) {
        valread = read(client_sock, buffer, sizeof(buffer) - 1);
        if (valread <= 0) break;
        buffer[valread] = '\0';
        buffer[strcspn(buffer, "\r\n")] = 0;

        if (strncmp(buffer, "ADD ", 4) == 0) {
            pthread_mutex_lock(&users_mutex);
            add_task(user, buffer + 4);
            print_user_tasks_to_console(user);
            pthread_mutex_unlock(&users_mutex);
            send(client_sock, "Task added.\n", 13, 0);
        }
        else if (strcmp(buffer, "LIST") == 0) {
            char list_buf[2048];
            pthread_mutex_lock(&users_mutex);
            list_tasks(user, list_buf, sizeof(list_buf));
            print_user_tasks_to_console(user);
            pthread_mutex_unlock(&users_mutex);
            send(client_sock, list_buf, strlen(list_buf), 0);
        }
        else if (strncmp(buffer, "DELETE ", 7) == 0) {
            int idx = atoi(buffer + 7);
            pthread_mutex_lock(&users_mutex);
            int deleted = delete_task(user, idx);
            print_user_tasks_to_console(user);
            pthread_mutex_unlock(&users_mutex);
            if (deleted)
                send(client_sock, "Task deleted.\n", 14, 0);
            else
                send(client_sock, "Invalid task number.\n", 22, 0);
        }
        else if (strcmp(buffer, "EXIT") == 0) {
            break;
        }
        else {
            send(client_sock, "Unknown command.\n", 17, 0);
        }
    }

    close(client_sock);
    return NULL;
}

// ===== Main =====

int main() {
    int server_fd;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == 0) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 10) < 0) {
        perror("Listen failed");
        exit(EXIT_FAILURE);
    }

    printf("Todo Server with Due Dates running on port %d...\n", PORT);

    while (1) {
        int* new_sock = malloc(sizeof(int));
        *new_sock = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
        if (*new_sock < 0) {
            perror("Accept failed");
            free(new_sock);
            continue;
        }

        pthread_t tid;
        pthread_create(&tid, NULL, handle_client, new_sock);
        pthread_detach(tid);
    }

    close(server_fd);
    return 0;
}
