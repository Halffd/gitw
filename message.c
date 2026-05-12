#include "gitw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

// ============================================================================
// Default blocked commands config
// ============================================================================

void load_blocked_config(RuleNode **head) {
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char config_path[PATH_MAX];
    snprintf(config_path, sizeof(config_path), "%s%s/blocked", home, RULES_DIR);
    
    FILE *f = fopen(config_path, "r");
    if (!f) return;
    
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) == 0) continue;
        
        char *cmd = line;
        while (isspace(*cmd)) cmd++;
        char *end = cmd + strlen(cmd) - 1;
        while (end > cmd && isspace(*end)) end--;
        end[1] = '\0';
        
        if (*cmd == '#' || *cmd == '\0') continue;
        
        for (char *p = cmd; *p; p++) *p = tolower(*p);
        
        RuleNode *node = malloc(sizeof(RuleNode));
        if (!node) continue;
        
        strncpy(node->command, cmd, sizeof(node->command) - 1);
        node->command[sizeof(node->command) - 1] = '\0';
        node->allowed = 0;
        node->next = *head;
        *head = node;
    }
    fclose(f);
}

int is_default_blocked(const char *cmd) {
    char lower[64];
    strncpy(lower, cmd, sizeof(lower) - 1);
    lower[sizeof(lower) - 1] = '\0';
    for (char *p = lower; *p; p++) *p = tolower(*p);
    
    RuleNode *custom = NULL;
    load_blocked_config(&custom);
    
    RuleNode *current = custom;
    while (current) {
        if (strcmp(current->command, lower) == 0) {
            free_rules(custom);
            return 1;
        }
        current = current->next;
    }
    free_rules(custom);
    
    for (int i = 0; default_blocked[i]; i++) {
        if (strcmp(lower, default_blocked[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

// ============================================================================
// Custom block/help messages
// ============================================================================

int load_block_message(char *out, size_t out_size) {
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s%s/block_message", home, RULES_DIR);
    
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    
    char line[512];
    size_t total = 0;
    out[0] = '\0';
    
    while (fgets(line, sizeof(line), f)) {
        size_t len = strlen(line);
        if (total + len < out_size) {
            strcat(out, line);
            total += len;
        }
    }
    fclose(f);
    
    return (total > 0);
}

void show_blocked_message(const char *cmd, const char *reason) {
    char custom_msg[1024] = {0};
    
    if (load_block_message(custom_msg, sizeof(custom_msg))) {
        printf("\n%s\n", custom_msg);
    } else {
        printf("\n╔══════════════════════════════════════════════════════╗\n");
        printf("║  🚫 %-46s ║\n", "");
        printf("║  Blocked: %-40s ║\n", cmd);
        printf("║  Reason: %-41s ║\n", reason);
        printf("╚══════════════════════════════════════════════════════╝\n\n");
    }
}

int load_help_message(char *out, size_t out_size) {
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s%s/help_message", home, RULES_DIR);
    
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    
    char line[512];
    size_t total = 0;
    out[0] = '\0';
    
    while (fgets(line, sizeof(line), f)) {
        size_t len = strlen(line);
        if (total + len < out_size) {
            strcat(out, line);
            total += len;
        }
    }
    fclose(f);
    
    return (total > 0);
}

// ============================================================================
// Custom message substitution
// ============================================================================

void load_messages(const char *path, MessageNode **head) {
    FILE *f = fopen(path, "r");
    if (!f) return;
    
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) == 0) continue;
        
        char *pipe = strchr(line, '|');
        if (!pipe) continue;
        
        *pipe = '\0';
        char *cmd = line;
        char *rest = pipe + 1;
        
        while (isspace(*cmd)) cmd++;
        char *end = cmd + strlen(cmd) - 1;
        while (end > cmd && isspace(*end)) end--;
        end[1] = '\0';
        
        if (*cmd == '#' || *cmd == '\0') continue;
        
        int append = 0;
        if (strncmp(rest, "append:", 7) == 0) {
            append = 1;
            rest += 7;
        }
        
        while (isspace(*rest)) rest++;
        
        for (char *p = cmd; *p; p++) *p = tolower(*p);
        
        MessageNode *node = malloc(sizeof(MessageNode));
        if (!node) continue;
        
        strncpy(node->command, cmd, sizeof(node->command) - 1);
        node->command[sizeof(node->command) - 1] = '\0';
        strncpy(node->message, rest, sizeof(node->message) - 1);
        node->message[sizeof(node->message) - 1] = '\0';
        node->append = append;
        node->next = *head;
        *head = node;
    }
    fclose(f);
}

void save_messages(const char *path, MessageNode *head) {
    FILE *f = fopen(path, "w");
    if (!f) return;
    
    MessageNode *current = head;
    while (current) {
        fprintf(f, "%s|%s%s\n", current->command, current->append ? "append:" : "", current->message);
        current = current->next;
    }
    fclose(f);
}

void free_messages(MessageNode *head) {
    while (head) {
        MessageNode *next = head->next;
        free(head);
        head = next;
    }
}

int get_message(const char *cmd, char *out, size_t out_size, int *append) {
    char lower[64];
    strncpy(lower, cmd, sizeof(lower) - 1);
    lower[sizeof(lower) - 1] = '\0';
    for (char *p = lower; *p; p++) *p = tolower(*p);
    
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char msg_path[PATH_MAX];
    snprintf(msg_path, sizeof(msg_path), "%s%s/messages", home, RULES_DIR);
    
    MessageNode *messages = NULL;
    load_messages(msg_path, &messages);
    
    MessageNode *current = messages;
    while (current) {
        if (strcmp(current->command, lower) == 0) {
            strncpy(out, current->message, out_size - 1);
            out[out_size - 1] = '\0';
            if (append) *append = current->append;
            free_messages(messages);
            return 1;
        }
        current = current->next;
    }
    
    free_messages(messages);
    return 0;
}

void add_message(const char *cmd, const char *message, int append) {
    char cmd_lower[64];
    strncpy(cmd_lower, cmd, sizeof(cmd_lower) - 1);
    cmd_lower[sizeof(cmd_lower) - 1] = '\0';
    for (char *p = cmd_lower; *p; p++) *p = tolower(*p);
    
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char msg_path[PATH_MAX];
    snprintf(msg_path, sizeof(msg_path), "%s%s/messages", home, RULES_DIR);
    
    char *last = strrchr(msg_path, '/');
    if (last) *last = '\0';
    ensure_dir(msg_path);
    if (last) *last = '/';
    
    MessageNode *messages = NULL;
    load_messages(msg_path, &messages);
    
    MessageNode *current = messages;
    while (current) {
        if (strcmp(current->command, cmd_lower) == 0) {
            strncpy(current->message, message, sizeof(current->message) - 1);
            current->message[sizeof(current->message) - 1] = '\0';
            current->append = append;
            save_messages(msg_path, messages);
            free_messages(messages);
            printf("✓ Message for %s: %s%s\n", cmd_lower, append ? "[append] " : "", message);
            return;
        }
        current = current->next;
    }
    
    MessageNode *node = malloc(sizeof(MessageNode));
    if (!node) return;
    
    strncpy(node->command, cmd_lower, sizeof(node->command) - 1);
    node->command[sizeof(node->command) - 1] = '\0';
    strncpy(node->message, message, sizeof(node->message) - 1);
    node->message[sizeof(node->message) - 1] = '\0';
    node->append = append;
    node->next = messages;
    messages = node;
    
    save_messages(msg_path, messages);
    free_messages(messages);
    printf("✓ Message for %s: %s%s\n", cmd_lower, append ? "[append] " : "", message);
}

void list_messages(void) {
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char msg_path[PATH_MAX];
    snprintf(msg_path, sizeof(msg_path), "%s%s/messages", home, RULES_DIR);
    
    MessageNode *messages = NULL;
    load_messages(msg_path, &messages);
    
    printf("\nMessages:\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    
    if (!messages) {
        printf("  (no custom messages)\n");
    } else {
        MessageNode *current = messages;
        while (current) {
            printf("  %-12s → %s%s\n", current->command, current->append ? "[append] " : "", current->message);
            current = current->next;
        }
    }
    printf("\n");
    
    free_messages(messages);
}

void reset_messages(void) {
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char msg_path[PATH_MAX];
    snprintf(msg_path, sizeof(msg_path), "%s%s/messages", home, RULES_DIR);
    
    if (remove(msg_path) == 0) {
        printf("✓ Messages reset\n");
    } else {
        printf("✓ No messages to reset\n");
    }
}