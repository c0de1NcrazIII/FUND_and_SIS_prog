#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/types.h>
#include <unistd.h>

#define MAX_MSG_SIZE 256
#define PERMS 0644

typedef struct {
	long mtype;
	char mtext[MAX_MSG_SIZE];
	int client_id;
} Message;

void handle_signal(int sig) {
	printf("\nClient shutting down...\n");
	exit(0);
}

int send_command(int msgqid, int client_id, const char* command) {
	Message msg;
	msg.mtype = 1;
	strncpy(msg.mtext, command, MAX_MSG_SIZE);
	msg.client_id = client_id;

	if (msgsnd(msgqid, &msg, sizeof(msg.mtext) + sizeof(int), 0) == -1) {
		perror("send_command: msgsnd");
		return 1;
	}

	Message reply;
	if (msgrcv(msgqid, &reply, sizeof(reply.mtext) + sizeof(int), client_id, 0) == -1) {
		perror("msgrcv");
		return 1;
	}

	printf("Server reply: %s\n", reply.mtext);
	if (strcmp(reply.mtext, "game_over") == 0) {
		return 0;
	}
	return 1;
}

int register_client(int msgqid) {
	Message msg;
	msg.mtype = 1;
	strcpy(msg.mtext, "register");
	msg.client_id = getpid();

	if (msgsnd(msgqid, &msg, sizeof(msg.mtext) + sizeof(int), 0) == -1) {
		perror("register_client: msgsnd");
		return -1;
	}

	Message reply;
	if (msgrcv(msgqid, &reply, sizeof(reply.mtext) + sizeof(int), getpid(), 0) == -1) {
		perror("register_client: msgrcv");
		return -1;
	}

	if (strcmp(reply.mtext, "registered") == 0) {
		int client_id = getpid();
		printf("Registered with id %d\n", client_id);
		return client_id; 
	} else {
		printf("Registration failed\n");

		return 1;
	}
	
	return 1;
}

int process_file(const char* filename, int msgqid, int client_id) {
	FILE* file = fopen(filename, "r");
	if (!file) {
		perror("fopen");
		return 1;
	}

	char line[MAX_MSG_SIZE];
	while (fgets(line, sizeof(line), file)) {
		line[strcspn(line, "\n")] = '\0';

		if (strlen(line) == 0) continue;

		printf("Sending command: %s\n", line);
		if (!send_command(msgqid, client_id, line)) {
			fclose(file);
			return 0;
		}
		sleep(1);
	}

	fclose(file);
	return 0;
}

int main(int argc, char* argv[]) {
	signal(SIGINT, handle_signal);

	if (argc != 2) {
		fprintf(stderr, "Usage: %s <command_file>\n", argv[0]);

		return 1;
	}

	key_t key = ftok("server.c", 'A');
	if (key == -1) {
		perror("ftok");
		return 1;
	}

	int msgqid = msgget(key, PERMS);
	if (msgqid == -1) {
		perror("msgget");
		return 1;
	}

	int client_id = register_client(msgqid);
	if (client_id == -1) {
		return 1; 
	}
	process_file(argv[1], msgqid, client_id);

	return 0;
}