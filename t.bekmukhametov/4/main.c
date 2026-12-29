#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct node {
    struct node *next;
    char text[];
};

int main(void)
{
    struct node *head = NULL, *tail = NULL;
    char line[4096];

    while (fgets(line, sizeof(line), stdin) && line[0] != '.') {
        struct node *item = malloc(sizeof(*item) + strlen(line) + 1);
        if (!item) {
            perror("malloc");
            return 1;
        }
        strcpy(item->text, line);
        item->next = NULL;
        if (tail) tail->next = item;
        else head = item;
        tail = item;
    }

    while (head) {
        struct node *next = head->next;
        fputs(head->text, stdout);
        free(head);
        head = next;
    }
    return 0;
}
