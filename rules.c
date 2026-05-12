#include "gitw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// ============================================================================
// Rule Management (global only, stored in ~/.config/gitw/rules)
// ============================================================================

void load_rules(const char *path, RuleNode **head) {
    FILE *f = fopen(path, "r");
    if (!f) return;
    
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) == 0) continue;
        
        char *colon = strchr(line, ':');
        if (!colon) continue;
        
        *colon = '\0';
        char *cmd = line;
        char *allowed_str = colon + 1;
        
        while (isspace(*cmd)) cmd++;
        char *end = cmd + strlen(cmd) - 1;
        while (end > cmd && isspace(*end)) end--;
        end[1] = '\0';
        
        for (char *p = cmd; *p; p++) *p = tolower(*p);
        
        RuleNode *node = malloc(sizeof(RuleNode));
        if (!node) continue;
        
        strncpy(node->command, cmd, sizeof(node->command) - 1);
        node->command[sizeof(node->command) - 1] = '\0';
        node->allowed = (strcmp(allowed_str, "allow") == 0);
        node->next = *head;
        *head = node;
    }
    fclose(f);
}

void save_rules(const char *path, RuleNode *head) {
    FILE *f = fopen(path, "w");
    if (!f) return;
    
    RuleNode *current = head;
    while (current) {
        fprintf(f, "%s:%s\n", current->command, current->allowed ? "allow" : "block");
        current = current->next;
    }
    fclose(f);
}

void free_rules(RuleNode *head) {
    while (head) {
        RuleNode *next = head->next;
        free(head);
        head = next;
    }
}

int is_command_allowed(const char *cmd) {
    char lower[64];
    strncpy(lower, cmd, sizeof(lower) - 1);
    lower[sizeof(lower) - 1] = '\0';
    for (char *p = lower; *p; p++) *p = tolower(*p);
    
    char rules_path[PATH_MAX];
    get_rules_path(rules_path, sizeof(rules_path));
    
    RuleNode *rules = NULL;
    load_rules(rules_path, &rules);
    
    RuleNode *current = rules;
    while (current) {
        if (strcmp(current->command, lower) == 0) {
            int allowed = current->allowed;
            free_rules(rules);
            return allowed;
        }
        current = current->next;
    }
    
    free_rules(rules);
    return 1; // Default: allowed
}

void add_rule(const char *cmd, int allowed) {
    char lower[64];
    strncpy(lower, cmd, sizeof(lower) - 1);
    lower[sizeof(lower) - 1] = '\0';
    for (char *p = lower; *p; p++) *p = tolower(*p);
    
    char rules_path[PATH_MAX];
    get_rules_path(rules_path, sizeof(rules_path));
    
    RuleNode *rules = NULL;
    load_rules(rules_path, &rules);
    
    RuleNode *current = rules;
    while (current) {
        if (strcmp(current->command, lower) == 0) {
            current->allowed = allowed;
            save_rules(rules_path, rules);
            free_rules(rules);
            printf("✓ %s: %s (global)\n", lower, allowed ? "allowed" : "blocked");
            return;
        }
        current = current->next;
    }
    
    RuleNode *node = malloc(sizeof(RuleNode));
    if (!node) return;
    
    strncpy(node->command, lower, sizeof(node->command) - 1);
    node->command[sizeof(node->command) - 1] = '\0';
    node->allowed = allowed;
    node->next = rules;
    rules = node;
    
    save_rules(rules_path, rules);
    free_rules(rules);
    printf("✓ %s: %s (global)\n", lower, allowed ? "allowed" : "blocked");
}

void list_rules(void) {
    char rules_path[PATH_MAX];
    get_rules_path(rules_path, sizeof(rules_path));
    
    RuleNode *rules = NULL;
    load_rules(rules_path, &rules);
    
    printf("\nGlobal rules:\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    
    if (!rules) {
        printf("  (no custom rules)\n");
    } else {
        RuleNode *current = rules;
        while (current) {
            printf("  %-15s → %s\n", current->command, current->allowed ? "✅ allowed" : "❌ blocked");
            current = current->next;
        }
    }
    printf("\n");
    
    free_rules(rules);
}

void reset_rules(void) {
    char rules_path[PATH_MAX];
    get_rules_path(rules_path, sizeof(rules_path));
    
    if (remove(rules_path) == 0) {
        printf("✓ Rules reset to defaults\n");
    } else {
        printf("✓ No custom rules to reset\n");
    }
}

// ============================================================================
// Per-project rules
// ============================================================================

int is_command_allowed_project(const char *cmd, const char *git_dir) {
    char lower[64];
    strncpy(lower, cmd, sizeof(lower) - 1);
    lower[sizeof(lower) - 1] = '\0';
    for (char *p = lower; *p; p++) *p = tolower(*p);
    
    char rules_path[PATH_MAX];
    snprintf(rules_path, sizeof(rules_path), "%s/.git/gitw.cfg", git_dir);
    
    RuleNode *rules = NULL;
    load_rules(rules_path, &rules);
    
    RuleNode *current = rules;
    while (current) {
        if (strcmp(current->command, lower) == 0) {
            int allowed = current->allowed;
            free_rules(rules);
            return allowed;
        }
        current = current->next;
    }
    
    free_rules(rules);
    return -1; // No project rule
}

void add_project_rule(const char *cmd, int allowed, const char *git_dir) {
    char lower[64];
    strncpy(lower, cmd, sizeof(lower) - 1);
    lower[sizeof(lower) - 1] = '\0';
    for (char *p = lower; *p; p++) *p = tolower(*p);
    
    char rules_path[PATH_MAX];
    snprintf(rules_path, sizeof(rules_path), "%s/.git/gitw.cfg", git_dir);
    
    RuleNode *rules = NULL;
    load_rules(rules_path, &rules);
    
    RuleNode *current = rules;
    while (current) {
        if (strcmp(current->command, lower) == 0) {
            current->allowed = allowed;
            save_rules(rules_path, rules);
            free_rules(rules);
            printf("✓ %s: %s (project)\n", lower, allowed ? "allowed" : "blocked");
            return;
        }
        current = current->next;
    }
    
    RuleNode *node = malloc(sizeof(RuleNode));
    if (!node) return;
    
    strncpy(node->command, lower, sizeof(node->command) - 1);
    node->command[sizeof(node->command) - 1] = '\0';
    node->allowed = allowed;
    node->next = rules;
    rules = node;
    
    save_rules(rules_path, rules);
    free_rules(rules);
    printf("✓ %s: %s (project)\n", lower, allowed ? "allowed" : "blocked");
}

void list_project_rules(const char *git_dir) {
    char rules_path[PATH_MAX];
    snprintf(rules_path, sizeof(rules_path), "%s/.git/gitw.cfg", git_dir);
    
    RuleNode *rules = NULL;
    load_rules(rules_path, &rules);
    
    printf("\nProject rules:\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    
    if (!rules) {
        printf("  (no project rules)\n");
    } else {
        RuleNode *current = rules;
        while (current) {
            printf("  %-15s → %s\n", current->command, current->allowed ? "✅ allowed" : "❌ blocked");
            current = current->next;
        }
    }
    printf("\n");
    
    free_rules(rules);
}