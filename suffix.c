#include "gitw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// ============================================================================
// Suffix (auto-append arguments)
// ============================================================================

void load_suffixes(const char *path, SuffixNode **head) {
    FILE *f = fopen(path, "r");
    if (!f) return;
    
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) == 0) continue;
        
        if (line[0] == '#') continue;
        
        char *space = strchr(line, ' ');
        if (!space) continue;
        
        *space = '\0';
        char *cmd = line;
        char *suffix = space + 1;
        
        while (isspace(*cmd)) cmd++;
        while (isspace(*suffix)) suffix++;
        
        char *end = cmd + strlen(cmd) - 1;
        while (end > cmd && isspace(*end)) end--;
        end[1] = '\0';
        
        end = suffix + strlen(suffix) - 1;
        while (end > suffix && isspace(*end)) end--;
        end[1] = '\0';
        
        if (*cmd == '\0' || *suffix == '\0') continue;
        
        int is_global = (strcmp(cmd, "*") == 0);
        if (!is_global) {
            for (char *p = cmd; *p; p++) *p = tolower(*p);
        }
        
        SuffixNode *node = malloc(sizeof(SuffixNode));
        if (!node) continue;
        
        strncpy(node->command, cmd, sizeof(node->command) - 1);
        node->command[sizeof(node->command) - 1] = '\0';
        strncpy(node->suffix, suffix, sizeof(node->suffix) - 1);
        node->suffix[sizeof(node->suffix) - 1] = '\0';
        node->is_global = is_global;
        node->next = *head;
        *head = node;
    }
    fclose(f);
}

void save_suffixes(const char *path, SuffixNode *head) {
    FILE *f = fopen(path, "w");
    if (!f) return;
    
    SuffixNode *current = head;
    while (current) {
        fprintf(f, "%s %s\n", current->command, current->suffix);
        current = current->next;
    }
    fclose(f);
}

void free_suffixes(SuffixNode *head) {
    while (head) {
        SuffixNode *next = head->next;
        free(head);
        head = next;
    }
}

void get_suffix(const char *cmd, char *out, size_t out_size) {
    char lower[64];
    strncpy(lower, cmd, sizeof(lower) - 1);
    lower[sizeof(lower) - 1] = '\0';
    for (char *p = lower; *p; p++) *p = tolower(*p);
    
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char suffix_path[PATH_MAX];
    snprintf(suffix_path, sizeof(suffix_path), "%s%s/suffix", home, RULES_DIR);
    
    SuffixNode *suffixes = NULL;
    load_suffixes(suffix_path, &suffixes);
    
    // Check for global suffix first
    SuffixNode *current = suffixes;
    while (current) {
        if (current->is_global) {
            strncpy(out, current->suffix, out_size - 1);
            out[out_size - 1] = '\0';
            free_suffixes(suffixes);
            return;
        }
        current = current->next;
    }
    
    // Check for command-specific suffix
    current = suffixes;
    while (current) {
        if (!current->is_global && strcmp(current->command, lower) == 0) {
            strncpy(out, current->suffix, out_size - 1);
            out[out_size - 1] = '\0';
            free_suffixes(suffixes);
            return;
        }
        current = current->next;
    }
    
    free_suffixes(suffixes);
    out[0] = '\0';
}

void add_suffix(const char *cmd, const char *suffix) {
    char cmd_lower[64];
    strncpy(cmd_lower, cmd, sizeof(cmd_lower) - 1);
    cmd_lower[sizeof(cmd_lower) - 1] = '\0';
    
    int is_global = (strcmp(cmd, "--global") == 0 || strcmp(cmd, "*") == 0);
    if (!is_global) {
        for (char *p = cmd_lower; *p; p++) *p = tolower(*p);
    }
    
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char suffix_path[PATH_MAX];
    snprintf(suffix_path, sizeof(suffix_path), "%s%s/suffix", home, RULES_DIR);
    
    char *last = strrchr(suffix_path, '/');
    if (last) *last = '\0';
    ensure_dir(suffix_path);
    if (last) *last = '/';
    
    SuffixNode *suffixes = NULL;
    load_suffixes(suffix_path, &suffixes);
    
    SuffixNode *current = suffixes;
    while (current) {
        int match = is_global ? current->is_global : (strcmp(current->command, cmd_lower) == 0);
        if (match) {
            strncpy(current->suffix, suffix, sizeof(current->suffix) - 1);
            current->suffix[sizeof(current->suffix) - 1] = '\0';
            save_suffixes(suffix_path, suffixes);
            free_suffixes(suffixes);
            printf("✓ Suffix for %s: %s\n", is_global ? "(global)" : cmd_lower, suffix);
            return;
        }
        current = current->next;
    }
    
    SuffixNode *node = malloc(sizeof(SuffixNode));
    if (!node) return;
    
    strncpy(node->command, is_global ? "*" : cmd_lower, sizeof(node->command) - 1);
    node->command[sizeof(node->command) - 1] = '\0';
    strncpy(node->suffix, suffix, sizeof(node->suffix) - 1);
    node->suffix[sizeof(node->suffix) - 1] = '\0';
    node->is_global = is_global;
    node->next = suffixes;
    suffixes = node;
    
    save_suffixes(suffix_path, suffixes);
    free_suffixes(suffixes);
    printf("✓ Suffix for %s: %s\n", is_global ? "(global)" : cmd_lower, suffix);
}

void remove_suffix(const char *cmd) {
    char cmd_lower[64];
    strncpy(cmd_lower, cmd, sizeof(cmd_lower) - 1);
    cmd_lower[sizeof(cmd_lower) - 1] = '\0';
    
    int is_global = (strcmp(cmd, "--global") == 0 || strcmp(cmd, "*") == 0);
    if (!is_global) {
        for (char *p = cmd_lower; *p; p++) *p = tolower(*p);
    }
    
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char suffix_path[PATH_MAX];
    snprintf(suffix_path, sizeof(suffix_path), "%s%s/suffix", home, RULES_DIR);
    
    SuffixNode *suffixes = NULL;
    load_suffixes(suffix_path, &suffixes);
    
    SuffixNode *current = suffixes;
    SuffixNode *prev = NULL;
    int found = 0;
    
    while (current) {
        int match = is_global ? current->is_global : (strcmp(current->command, cmd_lower) == 0);
        if (match) {
            if (prev) prev->next = current->next;
            else suffixes = current->next;
            free(current);
            found = 1;
            break;
        }
        prev = current;
        current = current->next;
    }
    
    save_suffixes(suffix_path, suffixes);
    free_suffixes(suffixes);
    
    if (found) {
        printf("✓ Suffix removed for %s\n", is_global ? "(global)" : cmd_lower);
    } else {
        printf("✓ No suffix found for %s\n", is_global ? "(global)" : cmd_lower);
    }
}

void list_suffixes(void) {
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char suffix_path[PATH_MAX];
    snprintf(suffix_path, sizeof(suffix_path), "%s%s/suffix", home, RULES_DIR);
    
    SuffixNode *suffixes = NULL;
    load_suffixes(suffix_path, &suffixes);
    
    printf("\nSuffixes:\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    
    if (!suffixes) {
        printf("  (no suffixes)\n");
    } else {
        SuffixNode *current = suffixes;
        while (current) {
            printf("  %-12s → %s\n", current->is_global ? "(global)" : current->command, current->suffix);
            current = current->next;
        }
    }
    printf("\n");
    
    free_suffixes(suffixes);
}

void reset_suffixes(void) {
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char suffix_path[PATH_MAX];
    snprintf(suffix_path, sizeof(suffix_path), "%s%s/suffix", home, RULES_DIR);
    
    if (remove(suffix_path) == 0) {
        printf("✓ Suffixes reset\n");
    } else {
        printf("✓ No suffixes to reset\n");
    }
}