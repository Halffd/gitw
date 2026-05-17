#include "gitw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>

// ============================================================================
// Helper: extract repo basename from path
// ============================================================================

static const char *repo_basename(const char *repo_path) {
if (!repo_path) return "unknown";
const char *p = strrchr(repo_path, '/');
return p ? p + 1 : repo_path;
}

// ============================================================================
// Helper: build per-project log directory path
// ============================================================================

static void get_project_log_dir(char *buf, size_t bufsize, const char *repo_path) {
const char *home = getenv("HOME");
if (!home) home = "/tmp";
snprintf(buf, bufsize, "%s%s/logs/%s", home, RULES_DIR, repo_basename(repo_path));
}

// ============================================================================
// Logging (per-project, stored in ~/.config/gitw/logs/<basename>/)
// ============================================================================

void log_command(const char *cmd, int argc, char **argv, const char *repo_path) {
(void)cmd;

const char *home = getenv("HOME");
if (!home) home = "/tmp";

char log_dir[PATH_MAX];
snprintf(log_dir, sizeof(log_dir), "%s%s/logs", home, RULES_DIR);
ensure_dir(log_dir);

if (repo_path && repo_path[0]) {
char proj_dir[PATH_MAX];
get_project_log_dir(proj_dir, sizeof(proj_dir), repo_path);
ensure_dir(proj_dir);
}

char log_path[PATH_MAX];
if (repo_path && repo_path[0]) {
get_project_log_dir(log_path, sizeof(log_path), repo_path);
size_t dlen = strlen(log_path);
snprintf(log_path + dlen, sizeof(log_path) - dlen, "/git.log");
} else {
snprintf(log_path, sizeof(log_path), "%s%s/logs/git.log", home, RULES_DIR);
}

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

char log_dir[PATH_MAX];
snprintf(log_dir, sizeof(log_dir), "%s%s/logs", home, RULES_DIR);
ensure_dir(log_dir);

if (repo_path && repo_path[0]) {
char proj_dir[PATH_MAX];
get_project_log_dir(proj_dir, sizeof(proj_dir), repo_path);
ensure_dir(proj_dir);
}

char changes_path[PATH_MAX];
if (repo_path && repo_path[0]) {
get_project_log_dir(changes_path, sizeof(changes_path), repo_path);
size_t dlen = strlen(changes_path);
snprintf(changes_path + dlen, sizeof(changes_path) - dlen, "/changes.log");
} else {
snprintf(changes_path, sizeof(changes_path), "%s%s/logs/changes.log", home, RULES_DIR);
}

FILE *f = fopen(changes_path, "a");
if (!f) return;

time_t now = time(NULL);
char time_str[64];
strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", localtime(&now));

fprintf(f, "\n=== [%s] git %s ===\n", time_str, cmd);

char diff_cmd[PATH_MAX * 2];

snprintf(diff_cmd, sizeof(diff_cmd), "cd '%s' && GIT_PAGER=cat git diff --name-only 2>/dev/null", repo_path);
FILE *diff_pipe = popen(diff_cmd, "r");
if (diff_pipe) {
char line[512];
while (fgets(line, sizeof(line), diff_pipe)) {
fprintf(f, "MODIFIED: %s", line);
}
pclose(diff_pipe);
}

snprintf(diff_cmd, sizeof(diff_cmd), "cd '%s' && GIT_PAGER=cat git diff --staged --name-only 2>/dev/null", repo_path);
diff_pipe = popen(diff_cmd, "r");
if (diff_pipe) {
char line[512];
while (fgets(line, sizeof(line), diff_pipe)) {
fprintf(f, "STAGED: %s", line);
}
pclose(diff_pipe);
}

snprintf(diff_cmd, sizeof(diff_cmd), "cd '%s' && GIT_PAGER=cat git diff 2>/dev/null", repo_path);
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

char log_dir[PATH_MAX];
snprintf(log_dir, sizeof(log_dir), "%s%s/logs", home, RULES_DIR);
ensure_dir(log_dir);

if (repo_path && repo_path[0]) {
char proj_dir[PATH_MAX];
get_project_log_dir(proj_dir, sizeof(proj_dir), repo_path);
ensure_dir(proj_dir);
}

char log_path[PATH_MAX];
if (repo_path && repo_path[0]) {
get_project_log_dir(log_path, sizeof(log_path), repo_path);
size_t dlen = strlen(log_path);
snprintf(log_path + dlen, sizeof(log_path) - dlen, "/blocked.log");
} else {
snprintf(log_path, sizeof(log_path), "%s%s/logs/blocked.log", home, RULES_DIR);
}

FILE *f = fopen(log_path, "a");
if (!f) return;

time_t now = time(NULL);
char time_str[64];
strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", localtime(&now));

fprintf(f, "[%s] BLOCKED: git %s (%s)\n", time_str, cmd, reason);
fclose(f);
}

void log_overriden(const char *from_cmd, const char *to_cmd, const char *repo_path) {
const char *home = getenv("HOME");
if (!home) home = "/tmp";

char log_dir[PATH_MAX];
snprintf(log_dir, sizeof(log_dir), "%s%s/logs", home, RULES_DIR);
ensure_dir(log_dir);

if (repo_path && repo_path[0]) {
char proj_dir[PATH_MAX];
get_project_log_dir(proj_dir, sizeof(proj_dir), repo_path);
ensure_dir(proj_dir);
}

char log_path[PATH_MAX];
if (repo_path && repo_path[0]) {
get_project_log_dir(log_path, sizeof(log_path), repo_path);
size_t dlen = strlen(log_path);
snprintf(log_path + dlen, sizeof(log_path) - dlen, "/overriden.log");
} else {
snprintf(log_path, sizeof(log_path), "%s%s/logs/overriden.log", home, RULES_DIR);
}

FILE *f = fopen(log_path, "a");
if (!f) return;

time_t now = time(NULL);
char time_str[64];
strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", localtime(&now));

fprintf(f, "[%s] OVERRIDE: git %s -> git %s\n", time_str, from_cmd, to_cmd);
fclose(f);
}

// ============================================================================
// View log commands — per-project with optional filter
// ============================================================================

static void print_log_file(const char *path, const char *label) {
FILE *f = fopen(path, "r");
if (!f) return;

fseek(f, 0, SEEK_END);
long len = ftell(f);
if (len == 0) { fclose(f); return; }
fseek(f, 0, SEEK_SET);

printf("\n%s:\n", label);
printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");

char line[1024];
while (fgets(line, sizeof(line), f)) {
printf("%s", line);
}
printf("\n");

fclose(f);
}

void view_log_file(const char *filename, const char *description, const char *filter) {
const char *home = getenv("HOME");
if (!home) home = "/tmp";

char logs_dir[PATH_MAX];
snprintf(logs_dir, sizeof(logs_dir), "%s%s/logs", home, RULES_DIR);

if (filter) {
char proj_path[PATH_MAX];
snprintf(proj_path, sizeof(proj_path), "%s/%s/%s", logs_dir, filter, filename);
print_log_file(proj_path, description);
return;
}

DIR *d = opendir(logs_dir);
if (!d) {
printf("%s: (no logs yet)\n", description);
return;
}

struct dirent *ent;
int found = 0;
while ((ent = readdir(d)) != NULL) {
if (ent->d_name[0] == '.') continue;

char subdir[PATH_MAX];
snprintf(subdir, sizeof(subdir), "%s/%s", logs_dir, ent->d_name);

struct stat st;
if (stat(subdir, &st) != 0 || !S_ISDIR(st.st_mode)) continue;

char log_path[PATH_MAX];
snprintf(log_path, sizeof(log_path), "%s/%s", subdir, filename);

FILE *f = fopen(log_path, "r");
if (!f) continue;
fseek(f, 0, SEEK_END);
long flen = ftell(f);
fclose(f);
if (flen == 0) continue;

char label[256];
snprintf(label, sizeof(label), "%s [%s]", description, ent->d_name);
print_log_file(log_path, label);
found = 1;
}

closedir(d);

if (!found) {
printf("%s: (empty or not found)\n", description);
}
}
