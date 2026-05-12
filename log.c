#include "gitw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ============================================================================
// Logging
// ============================================================================

void log_command(const char *cmd, int argc, char **argv, const char *repo_path) {
    (void)repo_path; // Unused in current implementation
    
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char log_path[PATH_MAX];
    snprintf(log_path, sizeof(log_path), "%s%s/git.log", home, RULES_DIR);
    
    char *last = strrchr(log_path, '/');
    if (last) *last = '\0';
    ensure_dir(log_path);
    if (last) *last = '/';
    
    FILE *f = fopen(log_path, "a");
    if (!f) return;
    
    time_t now = time(NULL);
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", localtime(&now));
    
    fprintf(f, "[%s] ", time_str);
    for (int i = 1; i < argc; i++) {
        fprintf(f, "%s ", argv[i]);
    }
    fprintf(f, "\n");
    fclose(f);
}

int is_mutable_command(const char *cmd) {
    const char *mutable[] = {
        "commit", "checkout", "reset", "rebase", "merge", "cherry-pick",
        "revert", "restore", "stash", "clean", "add", "rm", "mv", NULL
    };
    
    char lower[64];
    strncpy(lower, cmd, sizeof(lower) - 1);
    lower[sizeof(lower) - 1] = '\0';
    for (int i = 0; lower[i]; i++) lower[i] = tolower(lower[i]);
    
    for (int i = 0; mutable[i]; i++) {
        if (strcmp(lower, mutable[i]) == 0) return 1;
    }
    return 0;
}

void log_changes(const char *repo_path, const char *cmd) {
    if (!is_mutable_command(cmd)) return;
    
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char changes_path[PATH_MAX];
    snprintf(changes_path, sizeof(changes_path), "%s%s/changes.log", home, RULES_DIR);
    
    char *last = strrchr(changes_path, '/');
    if (last) *last = '\0';
    ensure_dir(changes_path);
    if (last) *last = '/';
    
    FILE *f = fopen(changes_path, "a");
    if (!f) return;
    
    time_t now = time(NULL);
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", localtime(&now));
    
    fprintf(f, "\n=== [%s] git %s ===\n", time_str, cmd);
    
    char diff_cmd[PATH_MAX * 2];
    
    snprintf(diff_cmd, sizeof(diff_cmd), "cd '%s' && git diff --name-only 2>/dev/null", repo_path);
    FILE *diff_pipe = popen(diff_cmd, "r");
    if (diff_pipe) {
        char line[512];
        while (fgets(line, sizeof(line), diff_pipe)) {
            fprintf(f, "MODIFIED: %s", line);
        }
        pclose(diff_pipe);
    }
    
    snprintf(diff_cmd, sizeof(diff_cmd), "cd '%s' && git diff --staged --name-only 2>/dev/null", repo_path);
    diff_pipe = popen(diff_cmd, "r");
    if (diff_pipe) {
        char line[512];
        while (fgets(line, sizeof(line), diff_pipe)) {
            fprintf(f, "STAGED: %s", line);
        }
        pclose(diff_pipe);
    }
    
    snprintf(diff_cmd, sizeof(diff_cmd), "cd '%s' && git diff 2>/dev/null", repo_path);
    diff_pipe = popen(diff_cmd, "r");
    if (diff_pipe) {
        char line[1024];
        int in_diff = 0;
        while (fgets(line, sizeof(line), diff_pipe)) {
            if (strncmp(line, "diff --git", 10) == 0) {
                in_diff = 1;
            }
            if (in_diff) {
                fputs(line, f);
            }
        }
        pclose(diff_pipe);
    }
    
    fclose(f);
}

void log_blocked(const char *cmd, const char *repo_path, const char *reason) {
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char log_path[PATH_MAX];
    snprintf(log_path, sizeof(log_path), "%s%s/blocked.log", home, RULES_DIR);
    
    char *last = strrchr(log_path, '/');
    if (last) *last = '\0';
    ensure_dir(log_path);
    if (last) *last = '/';
    
    FILE *f = fopen(log_path, "a");
    if (!f) return;
    
    time_t now = time(NULL);
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", localtime(&now));
    
    fprintf(f, "[%s] BLOCKED: git %s (%s) in %s\n", time_str, cmd, reason, repo_path);
    fclose(f);
}

void log_overriden(const char *from_cmd, const char *to_cmd, const char *repo_path) {
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char log_path[PATH_MAX];
    snprintf(log_path, sizeof(log_path), "%s%s/overriden.log", home, RULES_DIR);
    
    char *last = strrchr(log_path, '/');
    if (last) *last = '\0';
    ensure_dir(log_path);
    if (last) *last = '/';
    
    FILE *f = fopen(log_path, "a");
    if (!f) return;
    
    time_t now = time(NULL);
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", localtime(&now));
    
    fprintf(f, "[%s] OVERRIDE: git %s -> git %s in %s\n", time_str, from_cmd, to_cmd, repo_path);
    fclose(f);
}

// ============================================================================
// View log commands
// ============================================================================

void view_log_file(const char *filename, const char *description) {
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s%s/%s", home, RULES_DIR, filename);
    
    FILE *f = fopen(path, "r");
    if (!f) {
        printf("%s: (empty or not found)\n", description);
        return;
    }
    
    printf("\n%s:\n", description);
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        printf("%s", line);
    }
    printf("\n");
    
    fclose(f);
}