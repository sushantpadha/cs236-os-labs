#include <signal.h>
#include<stdlib.h>
#include<stdio.h>

void handle_sigint(int code) {
    char buf;
    if (code == 2) {
//        while(1) printf("I am going to write some stuff here?\0 ");
          while(1) read(1, &buf, 1);
    }
    
}

int main() {
    char buf[1024];
    signal(2, handle_sigint);
    scanf("%s", buf);
    int x = 0;
    while(1) {
        x++;
    }
    return 0;
}
