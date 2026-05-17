#include "gitw.h"
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>

static int scan_global_flag(int *argc, char *argv[]) {
    int use_global = 0;
    for (int i = 2; i < *argc; i++) {
        if (strcmp(argv[i], "-g") == 0) {
            use_global = 1;
            for (int j = i; j < *argc - 1; j++) argv[j] = argv[j + 1];
            (*argc)--;
            break;
        }
    }
    return use_global;
}

int main(int argc, char *argv[]) {
    if (getenv("GITW_PASSTHROUGH")) {
        unsetenv("GITW_PASSTHROUGH");
        return exec_real_git(argc, argv);
    }

    char repo_path[PATH_MAX];
int in_repo = find_git_dir(repo_path, sizeof(repo_path));

if (argc < 2) {
return exec_real_git(argc, argv);
}

if (strcmp(argv[1], "--install") == 0) return install_wrapper();
if (strcmp(argv[1], "--uninstall") == 0) return uninstall_wrapper();
if (strcmp(argv[1], "--protect-help") == 0 || strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "help") == 0) {
show_custom_help();
return 0;
}
if (strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-v") == 0) {
printf("gitw version %s\n", VERSION);
return exec_real_git(argc, argv);
}

if (strcmp(argv[1], "commit") == 0) {
for (int i = 2; i < argc; i++) {
if (strcmp(argv[i], "-m") == 0 && i + 1 < argc) {
char *original = argv[i + 1];
char *cleaned = strip_ai_attribution(original);

if (strcmp(original, cleaned) != 0 && strlen(cleaned) > 0) {
fprintf(stderr, "🧹 Stripped AI attribution\n");
argv[i + 1] = cleaned;
} else if (strlen(cleaned) == 0 && strlen(original) > 0) {
fprintf(stderr, "❌ Message was only AI attribution\n");
free(cleaned);
return 1;
} else {
free(cleaned);
}
break;
}
}
}

if (strcmp(argv[1], "rules") == 0) {
    if (argc < 3) {
        fprintf(stderr, "Usage: git rules [-g] {add|allow|block|list|reset} [command]\n");
        return 1;
    }

    int use_global = scan_global_flag(&argc, argv);
    int cmd_idx = 2;

    if (argc < 3) {
        fprintf(stderr, "Usage: git rules [-g] {add|allow|block|list|reset} [cmd]\n");
        return 1;
    }

if (!use_global && !in_repo) {
if (strcmp(argv[cmd_idx], "list") == 0) {
list_rules();
return 0;
}
fprintf(stderr, "Not in a git repository (use -g for global rules)\n");
return 1;
}

if ((strcmp(argv[cmd_idx], "add") == 0 || strcmp(argv[cmd_idx], "allow") == 0) && argc >= cmd_idx + 2) {
        if (use_global) add_rule(argv[cmd_idx + 1], 1);
        else add_project_rule(argv[cmd_idx + 1], 1, repo_path);
    } else if (strcmp(argv[cmd_idx], "block") == 0 && argc >= cmd_idx + 2) {
if (use_global) add_rule(argv[cmd_idx + 1], 0);
else add_project_rule(argv[cmd_idx + 1], 0, repo_path);
} else if (strcmp(argv[cmd_idx], "list") == 0) {
if (use_global) list_rules();
else {
list_project_rules(repo_path);
printf("---\n");
list_rules();
}
} else if (strcmp(argv[cmd_idx], "reset") == 0) {
if (use_global) reset_rules();
else {
char cfg_path[PATH_MAX];
snprintf(cfg_path, sizeof(cfg_path), "%s/.git/gitw.cfg", repo_path);
if (remove(cfg_path) == 0) printf("✓ Project rules reset\n");
else printf("✓ No project rules to reset\n");
}
} else {
fprintf(stderr, "Unknown: git rules [-g] {add|allow|block|list|reset} [cmd]\n");
return 1;
}
return 0;
}

if (strcmp(argv[1], "message") == 0) {
if (argc < 3) {
fprintf(stderr, "Usage: git message <cmd> \"<message>\"\n");
return 1;
}
if (strcmp(argv[2], "list") == 0) {
list_messages();
} else if (strcmp(argv[2], "reset") == 0) {
reset_messages();
} else if (argc >= 4) {
add_message(argv[2], argv[3], 0);
} else {
fprintf(stderr, "Usage: git message <cmd> \"<message>\"\n");
return 1;
}
return 0;
}

if (strcmp(argv[1], "message-append") == 0) {
if (argc < 4) {
fprintf(stderr, "Usage: git message-append <cmd> \"<message>\"\n");
return 1;
}
add_message(argv[2], argv[3], 1);
return 0;
}

if (strcmp(argv[1], "suffix") == 0) {
if (argc < 3) {
fprintf(stderr, "Usage: git suffix {add|remove|list|reset} <cmd> [suffix]\n");
return 1;
}

if (strcmp(argv[2], "add") == 0 && argc >= 5) {
add_suffix(argv[3], argv[4]);
} else if (strcmp(argv[2], "remove") == 0 && argc >= 4) {
remove_suffix(argv[3]);
} else if (strcmp(argv[2], "list") == 0) {
list_suffixes();
} else if (strcmp(argv[2], "reset") == 0) {
reset_suffixes();
} else {
fprintf(stderr, "Usage: git suffix {add|remove|list|reset} <cmd> [suffix]\n");
return 1;
}
return 0;
}

if (strcmp(argv[1], "block-message") == 0) {
const char *home = getenv("HOME");
if (!home) home = "/tmp";
char path[PATH_MAX];
snprintf(path, sizeof(path), "%s%s/block_message", home, RULES_DIR);

if (argc < 3) {
char msg[1024] = {0};
if (load_block_message(msg, sizeof(msg))) {
printf("Current block message:\n%s\n", msg);
} else {
printf("No custom block message set\n");
}
} else if (strcmp(argv[2], "reset") == 0 || strcmp(argv[2], "clear") == 0) {
if (remove(path) == 0) printf("✓ Block message reset\n");
else printf("✓ No block message to reset\n");
} else if (strcmp(argv[2], "set") == 0 && argc >= 4) {
char *last = strrchr(path, '/');
if (last) *last = '\0';
ensure_dir(path);
if (last) *last = '/';

FILE *f = fopen(path, "w");
if (f) {
for (int i = 3; i < argc; i++) {
fprintf(f, "%s%s", argv[i], i < argc - 1 ? " " : "");
}
fprintf(f, "\n");
fclose(f);
printf("✓ Block message set\n");
} else {
printf("Failed to set block message\n");
}
} else {
fprintf(stderr, "Usage: git block-message {set|reset|clear}\n");
return 1;
}
return 0;
}

if (strcmp(argv[1], "help-message") == 0) {
const char *home = getenv("HOME");
if (!home) home = "/tmp";
char path[PATH_MAX];
snprintf(path, sizeof(path), "%s%s/help_message", home, RULES_DIR);

if (argc < 3) {
char msg[4096] = {0};
if (load_help_message(msg, sizeof(msg))) {
printf("Current help message:\n%s\n", msg);
} else {
printf("No custom help message set\n");
}
} else if (strcmp(argv[2], "reset") == 0 || strcmp(argv[2], "clear") == 0) {
if (remove(path) == 0) printf("✓ Help message reset\n");
else printf("✓ No help message to reset\n");
} else if (strcmp(argv[2], "set") == 0 && argc >= 4) {
char *last = strrchr(path, '/');
if (last) *last = '\0';
ensure_dir(path);
if (last) *last = '/';

FILE *f = fopen(path, "w");
if (f) {
for (int i = 3; i < argc; i++) {
fprintf(f, "%s%s", argv[i], i < argc - 1 ? " " : "");
}
fprintf(f, "\n");
fclose(f);
printf("✓ Help message set\n");
} else {
printf("Failed to set help message\n");
}
} else {
fprintf(stderr, "Usage: git help-message {set|reset|clear}\n");
return 1;
}
return 0;
}

if (strcmp(argv[1], "viewlog") == 0) { view_log_file("git.log", "Git Command Log", argc > 2 ? argv[2] : NULL); return 0; }
if (strcmp(argv[1], "viewchanged") == 0) { view_log_file("changes.log", "Changes Log", argc > 2 ? argv[2] : NULL); return 0; }
if (strcmp(argv[1], "viewblocked") == 0) { view_log_file("blocked.log", "Blocked Commands Log", argc > 2 ? argv[2] : NULL); return 0; }
if (strcmp(argv[1], "viewoverriden") == 0) { view_log_file("overriden.log", "Overriden Commands Log", argc > 2 ? argv[2] : NULL); return 0; }
if (strcmp(argv[1], "viewmessages") == 0) { list_messages(); return 0; }

if (strcmp(argv[1], "override") == 0) {
    if (argc < 3) {
        fprintf(stderr, "Usage: git override [-g] {add|list|reset} <from> [to]\n");
        return 1;
    }

    int use_global = scan_global_flag(&argc, argv);
    int cmd_idx = 2;

    if (argc < 3) {
        fprintf(stderr, "Usage: git override [-g] {add|list|reset} <from> [to]\n");
        return 1;
    }

if (!use_global && !in_repo) {
if (strcmp(argv[cmd_idx], "list") == 0) {
list_overrides();
return 0;
}
fprintf(stderr, "Not in a git repository (use -g for global overrides)\n");
return 1;
}

if (strcmp(argv[cmd_idx], "add") == 0 && argc >= cmd_idx + 3) {
if (use_global) add_override(argv[cmd_idx + 1], argv[cmd_idx + 2]);
else add_override_project(argv[cmd_idx + 1], argv[cmd_idx + 2], repo_path);
} else if (strcmp(argv[cmd_idx], "list") == 0) {
if (use_global) list_overrides();
else {
list_project_overrides(repo_path);
printf("---\n");
list_overrides();
}
} else if (strcmp(argv[cmd_idx], "reset") == 0) {
if (use_global) reset_overrides();
else reset_project_overrides(repo_path);
} else {
fprintf(stderr, "Unknown: git override [-g] {add|list|reset} <from> [to]\n");
return 1;
}
return 0;
}

if (strcmp(argv[1], "exceptions") == 0) {
    if (argc < 3) {
        fprintf(stderr, "Usage: git exceptions [-g] {add|remove|list|reset} [pattern]\n");
        return 1;
    }

    int use_global = scan_global_flag(&argc, argv);
    int cmd_idx = 2;

    if (argc < 3) {
        fprintf(stderr, "Usage: git exceptions [-g] {add|remove|list|reset} [pattern]\n");
        return 1;
    }

if (!use_global && !in_repo) {
if (strcmp(argv[cmd_idx], "list") == 0) {
list_exceptions();
return 0;
}
fprintf(stderr, "Not in a git repository (use -g for global exceptions)\n");
return 1;
}

if (strcmp(argv[cmd_idx], "add") == 0 && argc >= cmd_idx + 2) {
if (use_global) add_exception(argv[cmd_idx + 1]);
else add_exception_project(argv[cmd_idx + 1], repo_path);
} else if (strcmp(argv[cmd_idx], "remove") == 0 && argc >= cmd_idx + 2) {
if (use_global) remove_exception(argv[cmd_idx + 1]);
else remove_exception_project(argv[cmd_idx + 1], repo_path);
} else if (strcmp(argv[cmd_idx], "list") == 0) {
if (use_global) list_exceptions();
else {
list_project_exceptions(repo_path);
printf("---\n");
list_exceptions();
}
} else if (strcmp(argv[cmd_idx], "reset") == 0) {
if (use_global) reset_exceptions();
else reset_project_exceptions(repo_path);
} else {
fprintf(stderr, "Unknown: git exceptions [-g] {add|remove|list|reset} [pattern]\n");
return 1;
}
return 0;
}

if (strcmp(argv[1], "protect") == 0) {
    if (argc < 3) {
        fprintf(stderr, "Usage: git protect [-g] on|off|toggle\n");
        return 1;
    }

    int use_global = scan_global_flag(&argc, argv);
    int val_idx = 2;

    if (argc < 3) {
        fprintf(stderr, "Usage: git protect [-g] on|off|toggle\n");
        return 1;
    }

if (!use_global && !in_repo) {
fprintf(stderr, "Not in a git repository (use -g for global protection)\n");
return 1;
}

if (use_global) {
const char *home = getenv("HOME");
if (!home) home = "/tmp";
char gpath[PATH_MAX];
snprintf(gpath, sizeof(gpath), "%s/.config/gitw/global_protect", home);

int current = 0;
FILE *f = fopen(gpath, "r");
if (f) { fscanf(f, "%d", &current); fclose(f); }

if (strcmp(argv[val_idx], "on") == 0) current = 1;
else if (strcmp(argv[val_idx], "off") == 0) current = 0;
else if (strcmp(argv[val_idx], "toggle") == 0) current = !current;
else { fprintf(stderr, "Usage: git protect [-g] on|off|toggle\n"); return 1; }

f = fopen(gpath, "w");
if (f) { fprintf(f, "%d\n", current); fclose(f); }
printf("🔒 Global protection %s\n", current ? "enabled" : "disabled");
} else {
int current = get_protection_status(repo_path);

if (strcmp(argv[val_idx], "on") == 0) current = 1;
else if (strcmp(argv[val_idx], "off") == 0) current = 0;
else if (strcmp(argv[val_idx], "toggle") == 0) current = !current;
else { fprintf(stderr, "Usage: git protect [-g] on|off|toggle\n"); return 1; }

set_protection(repo_path, current);
printf("🔒 Project protection %s\n", current ? "enabled" : "disabled");
}
return 0;
}

// ========================================================================
// Enforcement flow: check user rules BEFORE protection early-return
// ========================================================================

int project_protected = in_repo ? get_protection_status(repo_path) : 0;

int global_protected = 0;
{
const char *home = getenv("HOME");
if (!home) home = "/tmp";
char gpath[PATH_MAX];
snprintf(gpath, sizeof(gpath), "%s/.config/gitw/global_protect", home);
FILE *f = fopen(gpath, "r");
if (f) { fscanf(f, "%d", &global_protected); fclose(f); }
}

int is_protected = global_protected || project_protected;

if (strcmp(argv[1], "stat") == 0) {
if (in_repo) {
printf("Project: %s Global: %s → %s\n",
project_protected ? "🔒 ON" : "🔓 OFF",
global_protected ? "🔒 ON" : "🔓 OFF",
is_protected ? "🔒 PROTECTED" : "🔓 UNPROTECTED");
} else {
printf("Global: %s → %s\n",
global_protected ? "🔒 ON" : "🔓 OFF",
is_protected ? "🔒 PROTECTED" : "🔓 UNPROTECTED");
}
return 0;
}

// Check user rules (project takes priority) — enforced regardless of protection
if (in_repo) {
int proj_rule = is_command_allowed_project(argv[1], repo_path);
if (proj_rule == 0) {
log_blocked(argv[1], repo_path, "project rule");
show_blocked_message(argv[1], "project rule");
return 1;
}
if (proj_rule == 1) goto execute_git;
}

{
int glob_rule = is_command_allowed(argv[1]);
if (glob_rule == 0) {
if (in_repo) log_blocked(argv[1], repo_path, "global rule");
show_blocked_message(argv[1], "global rule");
return 1;
}
}

if (!is_protected) {
        return exec_real_git(argc, argv);
    }

execute_git:

// Check project override first, then global
{
char override_cmd[64];
int overridden = 0;

if (in_repo) {
int proj_exc = is_exception_project(argc, argv, repo_path);
if (!proj_exc && get_override_project(argv[1], override_cmd, sizeof(override_cmd), repo_path)) {
printf("↹ Override (project): git %s → git %s\n", argv[1], override_cmd);
log_overriden(argv[1], override_cmd, repo_path);
argv[1] = override_cmd;
overridden = 1;
}
}

if (!overridden) {
int glob_exc = is_exception(argc, argv);
if (!glob_exc && get_override(argv[1], override_cmd, sizeof(override_cmd))) {
printf("↹ Override (global): git %s → git %s\n", argv[1], override_cmd);
if (in_repo) log_overriden(argv[1], override_cmd, repo_path);
argv[1] = override_cmd;
}
}
}

if (in_repo && is_dangerous_command(argv[1], repo_path)) {
log_blocked(argv[1], repo_path, "protection");
show_blocked_message(argv[1], "protection");
return 1;
}

if (in_repo) {
log_command(argv[1], argc, argv, repo_path);
}

char custom_msg[256];
int msg_append = 0;
int has_message = get_message(argv[1], custom_msg, sizeof(custom_msg), &msg_append);

char suffix_str[128];
get_suffix(argv[1], suffix_str, sizeof(suffix_str));
int has_suffix = (suffix_str[0] != '\0');

char **new_argv = argv;
if (has_suffix) {
char suffix_copy[128];
strncpy(suffix_copy, suffix_str, sizeof(suffix_copy) - 1);
suffix_copy[sizeof(suffix_copy) - 1] = '\0';

int suffix_argc = 0;
char *suffix_args[32];
char *token = strtok(suffix_copy, " ");
while (token && suffix_argc < 31) {
suffix_args[suffix_argc++] = token;
token = strtok(NULL, " ");
}

new_argv = malloc(sizeof(char*) * (argc + suffix_argc));
new_argv[0] = argv[0];

for (int i = 0; i < suffix_argc; i++) {
new_argv[1 + i] = suffix_args[i];
}

for (int i = 1; i < argc; i++) {
new_argv[i + suffix_argc] = argv[i];
}

argc += suffix_argc;
argv = new_argv;
}

int pipefd[2];
    if (has_message) {
        if (pipe(pipefd) == -1) {
            perror("pipe failed");
            return 1;
        }
    }

pid_t pid = fork();
    if (pid == 0) {
        if (has_message) {
close(pipefd[0]);
dup2(pipefd[1], STDOUT_FILENO);
dup2(pipefd[1], STDERR_FILENO);
close(pipefd[1]);
}
exec_real_git(argc, argv);
_exit(1);
} else if (pid > 0) {
int status;

if (has_message) {
close(pipefd[1]);

char buffer[8192];
ssize_t bytes_read = read(pipefd[0], buffer, sizeof(buffer) - 1);
close(pipefd[0]);

waitpid(pid, &status, 0);

if (bytes_read > 0) {
buffer[bytes_read] = '\0';

if (msg_append) {
printf("%s\n%s\n", buffer, custom_msg);
} else {
printf("%s\n", custom_msg);
}
} else {
if (msg_append) {
printf("%s\n", custom_msg);
} else {
printf("%s\n", custom_msg);
}
}
} else {
waitpid(pid, &status, 0);
}

if (in_repo && WIFEXITED(status) && WEXITSTATUS(status) == 0) {
log_changes(repo_path, argv[1]);
}

return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
} else {
perror("fork failed");
return 1;
}
}
