#include "gitw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <regex.h>

// ============================================================================
// Exception Management — Global
// ============================================================================

void load_exceptions(const char *path, ExceptionNode **head) {
FILE *f = fopen(path, "r");
if (!f) return;

char line[256];
while (fgets(line, sizeof(line), f)) {
line[strcspn(line, "\n")] = '\0';
if (strlen(line) == 0) continue;
if (line[0] == '#') continue;

ExceptionNode *node = malloc(sizeof(ExceptionNode));
if (!node) continue;

strncpy(node->pattern, line, sizeof(node->pattern) - 1);
node->pattern[sizeof(node->pattern) - 1] = '\0';
node->next = *head;
*head = node;
}
fclose(f);
}

void save_exceptions(const char *path, ExceptionNode *head) {
FILE *f = fopen(path, "w");
if (!f) return;

ExceptionNode *current = head;
while (current) {
fprintf(f, "%s\n", current->pattern);
current = current->next;
}
fclose(f);
}

void free_exceptions(ExceptionNode *head) {
while (head) {
ExceptionNode *next = head->next;
free(head);
head = next;
}
}

int is_exception(int argc, char **argv) {
if (argc < 2) return 0;

ExceptionNode *exceptions = NULL;
const char *home = getenv("HOME");
if (!home) home = "/tmp";

char path[PATH_MAX];
snprintf(path, sizeof(path), "%s%s/exceptions", home, RULES_DIR);

load_exceptions(path, &exceptions);

int match = 0;
ExceptionNode *current = exceptions;
while (current && !match) {
char full_cmd[512] = {0};
for (int i = 1; i < argc; i++) {
if (i > 1) strcat(full_cmd, " ");
strncat(full_cmd, argv[i], sizeof(full_cmd) - strlen(full_cmd) - 1);
}

regex_t regex;
int ret = regcomp(&regex, current->pattern, REG_EXTENDED | REG_NOSUB);
if (ret == 0) {
ret = regexec(&regex, full_cmd, 0, NULL, 0);
if (ret == 0) {
match = 1;
}
regfree(&regex);
}
current = current->next;
}

free_exceptions(exceptions);
return match;
}

void add_exception(const char *pattern) {
const char *home = getenv("HOME");
if (!home) home = "/tmp";

char path[PATH_MAX];
snprintf(path, sizeof(path), "%s%s/exceptions", home, RULES_DIR);

char *last = strrchr(path, '/');
if (last) *last = '\0';
ensure_dir(path);
if (last) *last = '/';

ExceptionNode *exceptions = NULL;
load_exceptions(path, &exceptions);

ExceptionNode *current = exceptions;
while (current) {
if (strcmp(current->pattern, pattern) == 0) {
printf("✓ Exception exists: %s (global)\n", pattern);
free_exceptions(exceptions);
return;
}
current = current->next;
}

ExceptionNode *node = malloc(sizeof(ExceptionNode));
if (!node) return;

strncpy(node->pattern, pattern, sizeof(node->pattern) - 1);
node->pattern[sizeof(node->pattern) - 1] = '\0';
node->next = exceptions;
exceptions = node;

save_exceptions(path, exceptions);
free_exceptions(exceptions);
printf("✓ Exception added: %s (global)\n", pattern);
}

void remove_exception(const char *pattern) {
const char *home = getenv("HOME");
if (!home) home = "/tmp";

char path[PATH_MAX];
snprintf(path, sizeof(path), "%s%s/exceptions", home, RULES_DIR);

ExceptionNode *exceptions = NULL;
load_exceptions(path, &exceptions);

ExceptionNode *current = exceptions;
ExceptionNode *prev = NULL;
int found = 0;

while (current) {
if (strcmp(current->pattern, pattern) == 0) {
if (prev) prev->next = current->next;
else exceptions = current->next;
free(current);
found = 1;
break;
}
prev = current;
current = current->next;
}

save_exceptions(path, exceptions);
free_exceptions(exceptions);

if (found) {
printf("✓ Exception removed: %s (global)\n", pattern);
} else {
printf("✓ Exception not found: %s (global)\n", pattern);
}
}

void list_exceptions(void) {
const char *home = getenv("HOME");
if (!home) home = "/tmp";

char path[PATH_MAX];
snprintf(path, sizeof(path), "%s%s/exceptions", home, RULES_DIR);

ExceptionNode *exceptions = NULL;
load_exceptions(path, &exceptions);

printf("\nGlobal exceptions:\n");
printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");

if (!exceptions) {
printf(" (no exceptions)\n");
} else {
ExceptionNode *current = exceptions;
while (current) {
printf(" %s\n", current->pattern);
current = current->next;
}
}
printf("\n");

free_exceptions(exceptions);
}

void reset_exceptions(void) {
const char *home = getenv("HOME");
if (!home) home = "/tmp";

char path[PATH_MAX];
snprintf(path, sizeof(path), "%s%s/exceptions", home, RULES_DIR);

if (remove(path) == 0) {
printf("✓ Global exceptions reset\n");
} else {
printf("✓ No global exceptions to reset\n");
}
}

// ============================================================================
// Exception Management — Project-level (stored in .git/gitw_exceptions)
// ============================================================================

int is_exception_project(int argc, char **argv, const char *repo_path) {
if (argc < 2 || !repo_path) return 0;

ExceptionNode *exceptions = NULL;
char path[PATH_MAX];
snprintf(path, sizeof(path), "%s/.git/gitw_exceptions", repo_path);

load_exceptions(path, &exceptions);

int match = 0;
ExceptionNode *current = exceptions;
while (current && !match) {
char full_cmd[512] = {0};
for (int i = 1; i < argc; i++) {
if (i > 1) strcat(full_cmd, " ");
strncat(full_cmd, argv[i], sizeof(full_cmd) - strlen(full_cmd) - 1);
}

regex_t regex;
int ret = regcomp(&regex, current->pattern, REG_EXTENDED | REG_NOSUB);
if (ret == 0) {
ret = regexec(&regex, full_cmd, 0, NULL, 0);
if (ret == 0) match = 1;
regfree(&regex);
}
current = current->next;
}

free_exceptions(exceptions);
return match;
}

void add_exception_project(const char *pattern, const char *repo_path) {
char path[PATH_MAX];
snprintf(path, sizeof(path), "%s/.git/gitw_exceptions", repo_path);

ExceptionNode *exceptions = NULL;
load_exceptions(path, &exceptions);

ExceptionNode *current = exceptions;
while (current) {
if (strcmp(current->pattern, pattern) == 0) {
printf("✓ Exception exists: %s (project)\n", pattern);
free_exceptions(exceptions);
return;
}
current = current->next;
}

ExceptionNode *node = malloc(sizeof(ExceptionNode));
if (!node) return;

strncpy(node->pattern, pattern, sizeof(node->pattern) - 1);
node->pattern[sizeof(node->pattern) - 1] = '\0';
node->next = exceptions;
exceptions = node;

save_exceptions(path, exceptions);
free_exceptions(exceptions);
printf("✓ Exception added: %s (project)\n", pattern);
}

void remove_exception_project(const char *pattern, const char *repo_path) {
char path[PATH_MAX];
snprintf(path, sizeof(path), "%s/.git/gitw_exceptions", repo_path);

ExceptionNode *exceptions = NULL;
load_exceptions(path, &exceptions);

ExceptionNode *current = exceptions;
ExceptionNode *prev = NULL;
int found = 0;

while (current) {
if (strcmp(current->pattern, pattern) == 0) {
if (prev) prev->next = current->next;
else exceptions = current->next;
free(current);
found = 1;
break;
}
prev = current;
current = current->next;
}

save_exceptions(path, exceptions);
free_exceptions(exceptions);

if (found) {
printf("✓ Exception removed: %s (project)\n", pattern);
} else {
printf("✓ Exception not found: %s (project)\n", pattern);
}
}

void list_project_exceptions(const char *repo_path) {
char path[PATH_MAX];
snprintf(path, sizeof(path), "%s/.git/gitw_exceptions", repo_path);

ExceptionNode *exceptions = NULL;
load_exceptions(path, &exceptions);

printf("\nProject exceptions:\n");
printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");

if (!exceptions) {
printf(" (no project exceptions)\n");
} else {
ExceptionNode *current = exceptions;
while (current) {
printf(" %s\n", current->pattern);
current = current->next;
}
}
printf("\n");

free_exceptions(exceptions);
}

void reset_project_exceptions(const char *repo_path) {
char path[PATH_MAX];
snprintf(path, sizeof(path), "%s/.git/gitw_exceptions", repo_path);

if (remove(path) == 0) {
printf("✓ Project exceptions reset\n");
} else {
printf("✓ No project exceptions to reset\n");
}
}
