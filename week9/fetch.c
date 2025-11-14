#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *fetch(char *url){
    int fd[2];
    pipe(fd);

    pid_t pid = fork();
    if (pid == 0)
    {
        close(fd[0]);
        dup2(fd[1], STDOUT_FILENO);
        close(fd[1]);

        execlp("curl", "curl", "-s", url, NULL);
        perror("execlp failed");
        exit(1);
    }
    close(fd[1]);
    char buffer[1024];
    ssize_t n;
    char *response = NULL;
    size_t total = n;
    while ((n=read(fd[0], buffer, sizeof(buffer)-1))>0){
        buffer[n] = '\0';
        char *temp = realloc(response, total + n + 1);
        if (!temp) {
            free(response);
            close(fd[0]);
            perror("realloc failed");
            return NULL;
        }
        response = temp;
        memcpy(response+total, buffer, n);
        total+=n;
        response[total] = '\0';
        
    }
    close(fd[0]);
    wait(NULL);

    
    return response;
    
}