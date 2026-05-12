#include "gitw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// ============================================================================
// Override Management
// ============================================================================

void load_overrides(const char *path, OverrideNode **head) {
    FILE *f = fopen(path, "r");
    if (!f) return;
    
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) == 0) continue;
        
        char *space = strchr(line, ' ');
        if (!space) continue;
        
        *space = '\0';
        char *from = line;
        char *to = space + 1;
        
        while (isspace(*from)) from++;
        while (isspace(*to)) to++;
        
        char *end = from + strlen(from) - 1;
        while (end > from && isspace(*end)) end--;
        end[1] = '\0';
        
        end = to + strlen(to) - 1;
        while (end > to && isspace(*end)) end--;
        end[1] = '\0';
        
        if (*from == '#' || *from == '\0' || *to == '\0') continue;
        
        for (char *p = from; *p; p++) *p = tolower(*p);
        for (char *p = to; *p; p++) *p = tolower(*p);
        
        OverrideNode *node = malloc(sizeof(OverrideNode));
        if (!node) continue;
        
        strncpy(node->from_cmd, from, sizeof(node->from_cmd) - 1);
        node->from_cmd[sizeof(node->from_cmd) - 1] = '\0';
        strncpy(node->to_cmd, to, sizeof(node->to_cmd) - 1);
        node->to_cmd[sizeof(node->to_cmd) - 1] = '\0';
        node->next = *head;
        *head = node;
    }
    fclose(f);
}

void save_overrides(const char *path, OverrideNode *head) {
    FILE *f = fopen(path, "w");
    if (!f) return;
    
    OverrideNode *current = head;
    while (current) {
        fprintf(f, "%s %s\n", current->from_cmd, current->to_cmd);
        current = current->next;
    }
    fclose(f);
}

void free_overrides(OverrideNode *head) {
    while (head) {
        OverrideNode *next = head->next;
        free(head);
        head = next;
    }
}

int get_override(const char *cmd, char *out, size_t out_size) {
    char lower[64];
    strncpy(lower, cmd, sizeof(lower) - 1);
    lower[sizeof(lower) - 1] = '\0';
    for (char *p = lower; *p; p++) *p = tolower(*p);
    
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char override_path[PATH_MAX];
    snprintf(override_path, sizeof(override_path), "%s%s/override", home, RULES_DIR);
    
    OverrideNode *overrides = NULL;
    load_overrides(override_path, &overrides);
    
    OverrideNode *current = overrides;
    while (current) {
        if (strcmp(current->from_cmd, lower) == 0) {
            strncpy(out, current->to_cmd, out_size - 1);
            out[out_size - 1] = '\0';
            free_overrides(overrides);
            return 1;
        }
        current = current->next;
    }
    
    free_overrides(overrides);
    return 0;
}

void add_override(const char *from, const char *to) {
    char from_lower[64], to_lower[64];
    strncpy(from_lower, from, sizeof(from_lower) - 1);
    from_lower[sizeof(from_lower) - 1] = '\0';
    strncpy(to_lower, to, sizeof(to_lower) - 1);
    to_lower[sizeof(to_lower) - 1] = '\0';
    for (char *p = from_lower; *p; p++) *p = tolower(*p);
    for (char *p = to_lower; *p; p++) *p = tolower(*p);
    
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char override_path[PATH_MAX];
    snprintf(override_path, sizeof(override_path), "%s%s/override", home, RULES_DIR);
    
    char *last = strrchr(override_path, '/');
    if (last) *last = '\0';
    ensure_dir(override_path);
    if (last) *last = '/';
    
    OverrideNode *overrides = NULL;
    load_overrides(override_path, &overrides);
    
    OverrideNode *current = overrides;
    while (current) {
        if (strcmp(current->from_cmd, from_lower) == 0) {
            strncpy(current->to_cmd, to_lower, sizeof(current->to_cmd) - 1);
            current->to_cmd[sizeof(current->to_cmd) - 1] = '\0';
            save_overrides(override_path, overrides);
            free_overrides(overrides);
            printf("✓ Override: %s -> %s\n", from_lower, to_lower);
            return;
        }
        current = current->next;
    }
    
    OverrideNode *node = malloc(sizeof(OverrideNode));
    if (!node) return;
    
    strncpy(node->from_cmd, from_lower, sizeof(node->from_cmd) - 1);
    node->from_cmd[sizeof(node->from_cmd) - 1] = '\0';
    strncpy(node->to_cmd, to_lower, sizeof(node->to_cmd) - 1);
    node->to_cmd[sizeof(node->to_cmd) - 1] = '\0';
    node->next = overrides;
    overrides = node;
    
    save_overrides(override_path, overrides);
    free_overrides(overrides);
    printf("✓ Override: %s -> %s\n", from_lower, to_lower);
}

void list_overrides(void) {
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char override_path[PATH_MAX];
    snprintf(override_path, sizeof(override_path), "%s%s/override", home, RULES_DIR);
    
    OverrideNode *overrides = NULL;
    load_overrides(override_path, &overrides);
    
    printf("\nOverrides:\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    
    if (!overrides) {
        printf("  (no overrides)\n");
    } else {
        OverrideNode *current = overrides;
        while (current) {
            printf("  %-12s → %s\n", current->from_cmd, current->to_cmd);
            current = current->next;
        }
    }
    printf("\n");
    
    free_overrides(overrides);
}

void reset_overrides(void) {
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char override_path[PATH_MAX];
    snprintf(override_path, sizeof(override_path), "%s%s/override", home, RULES_DIR);
    
    if (remove(override_path) == 0) {
        printf("✓ Overrides reset\n");
    } else {
        printf("✓ No overrides to reset\n");
    }
}