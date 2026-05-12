#include "gitw.h"
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(int argc, char *argv[]) {
    char repo_path[PATH_MAX];
    int in_repo = find_git_dir(repo_path, sizeof(repo_path));
    
    if (argc < 2) {
        return exec_real_git(argc, argv);
    }
    
    if (strcmp(argv[1], "--install") == 0) return install_wrapper();
    if (strcmp(argv[1], "--uninstall") == 0) return uninstall_wrapper();
    if (strcmp(argv[1], "--protect-help") == 0 || strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "help") == 0) { show_custom_help(); return 0; }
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
            fprintf(stderr, "Usage: git rules {add|block|list|reset} [command]\n");
            fprintf(stderr, "       git rules project {add|block|list|reset} [command]\n");
            return 1;
        }
        
        if (strcmp(argv[2], "project") == 0) {
            if (!in_repo) { fprintf(stderr, "Not in a git repository\n"); return 1; }
            if (argc < 4) {
                fprintf(stderr, "Usage: git rules project {add|block|list|reset} [command]\n");
                return 1;
            }
            if (strcmp(argv[3], "add") == 0 && argc >= 5) {
                add_project_rule(argv[4], 1, repo_path);
            } else if (strcmp(argv[3], "block") == 0 && argc >= 5) {
                add_project_rule(argv[4], 0, repo_path);
            } else if (strcmp(argv[3], "list") == 0) {
                list_project_rules(repo_path);
            } else if (strcmp(argv[3], "reset") == 0) {
                char cfg_path[PATH_MAX];
                snprintf(cfg_path, sizeof(cfg_path), "%s/.git/gitw.cfg", repo_path);
                if (remove(cfg_path) == 0) printf("✓ Project rules reset\n");
                else printf("✓ No project rules to reset\n");
            } else {
                fprintf(stderr, "Unknown: git rules project {add|block|list|reset} [cmd]\n");
                return 1;
            }
            return 0;
        }
        
        if (strcmp(argv[2], "add") == 0 && argc >= 4) {
            add_rule(argv[3], 1);
        } else if (strcmp(argv[2], "block") == 0 && argc >= 4) {
            add_rule(argv[3], 0);
        } else if (strcmp(argv[2], "list") == 0) {
            list_rules();
            if (in_repo) list_project_rules(repo_path);
        } else if (strcmp(argv[2], "reset") == 0) {
            reset_rules();
        } else {
            fprintf(stderr, "Unknown: git rules {add|block|list|reset} [cmd]\n");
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
            fprintf(stderr, "       git suffix add --global <suffix>\n");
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
    
    if (strcmp(argv[1], "viewlog") == 0) {
        view_log_file("git.log", "Git Command Log");
        return 0;
    }
    if (strcmp(argv[1], "viewchanged") == 0) {
        view_log_file("changes.log", "Changes Log");
        return 0;
    }
    if (strcmp(argv[1], "viewblocked") == 0) {
        view_log_file("blocked.log", "Blocked Commands Log");
        return 0;
    }
    if (strcmp(argv[1], "viewoverriden") == 0) {
        view_log_file("overriden.log", "Overriden Commands Log");
        return 0;
    }
    if (strcmp(argv[1], "viewmessages") == 0) {
        list_messages();
        return 0;
    }
    
    if (strcmp(argv[1], "override") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Usage: git override {add|list|reset} <from> [to]\n");
            return 1;
        }
        
        if (strcmp(argv[2], "add") == 0 && argc >= 5) {
            add_override(argv[3], argv[4]);
        } else if (strcmp(argv[2], "list") == 0) {
            list_overrides();
        } else if (strcmp(argv[2], "reset") == 0) {
            reset_overrides();
        } else {
            fprintf(stderr, "Unknown: git override {add|list|reset} <from> [to]\n");
            return 1;
        }
        return 0;
    }
    
    if (strcmp(argv[1], "exceptions") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Usage: git exceptions {add|remove|list|reset} [pattern]\n");
            return 1;
        }
        if (strcmp(argv[2], "add") == 0 && argc >= 4) {
            add_exception(argv[3]);
        } else if (strcmp(argv[2], "remove") == 0 && argc >= 4) {
            remove_exception(argv[3]);
        } else if (strcmp(argv[2], "list") == 0) {
            list_exceptions();
        } else if (strcmp(argv[2], "reset") == 0) {
            reset_exceptions();
        } else {
            fprintf(stderr, "Usage: git exceptions {add|remove|list|reset} [pattern]\n");
            return 1;
        }
        return 0;
    }
    
    if (strcmp(argv[1], "protect") == 0) {
        if (argc < 3) { fprintf(stderr, "Usage: git protect on|off|toggle [-g]\n"); return 1; }

        int global = 0;
        int toggle_idx = 2;
        if (argc > 3 && strcmp(argv[2], "-g") == 0) {
            global = 1;
            toggle_idx = 3;
        } else if (argc > 2 && strcmp(argv[2], "-g") == 0) {
            global = 1;
            toggle_idx = 2;
        }

        char target_path[PATH_MAX];
        if (global) {
            const char *home = getenv("HOME");
            if (!home) home = "/tmp";
            snprintf(target_path, sizeof(target_path), "%s/.config/gitw/global_protect", home);
        } else {
            if (!in_repo) { fprintf(stderr, "Not in a git repository (or use -g for global)\n"); return 1; }
            snprintf(target_path, sizeof(target_path), "%s/.gitw_protect", repo_path);
        }

        if (strcmp(argv[toggle_idx], "off") == 0) {
            FILE *f = fopen(target_path, "w");
            if (f) { fprintf(f, "0\n"); fclose(f); }
            printf("🔓 Protection disabled%s\n", global ? " (global)" : "");
        } else if (strcmp(argv[toggle_idx], "on") == 0) {
            FILE *f = fopen(target_path, "w");
            if (f) { fprintf(f, "1\n"); fclose(f); }
            printf("🔒 Protection enabled%s\n", global ? " (global)" : "");
        } else if (strcmp(argv[toggle_idx], "toggle") == 0) {
            int current = 0;
            FILE *f = fopen(target_path, "r");
            if (f) { fscanf(f, "%d", &current); fclose(f); }
            int next = current ? 0 : 1;
            f = fopen(target_path, "w");
            if (f) { fprintf(f, "%d\n", next); fclose(f); }
            printf("🔒 Protection %s\n", next ? "enabled" : "disabled");
        } else {
            fprintf(stderr, "Usage: git protect on|off|toggle [-g]\n");
            return 1;
        }
        return 0;
    }
    
    int global_protected = 0;
    int project_protected = 1;
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    char global_path[PATH_MAX];
    snprintf(global_path, sizeof(global_path), "%s/.config/gitw/global_protect", home);
    FILE *f = fopen(global_path, "r");
    if (f) { fscanf(f, "%d", &global_protected); fclose(f); }
    
    if (in_repo) {
        char project_path[PATH_MAX];
        snprintf(project_path, sizeof(project_path), "%s/.gitw_protect", repo_path);
        f = fopen(project_path, "r");
        if (f) { fscanf(f, "%d", &project_protected); fclose(f); }
    }
    
    int is_protected = global_protected || project_protected;
    
    if (strcmp(argv[1], "stat") == 0) {
        if (in_repo) {
            printf("Project: %s  Global: %s  →  %s\n", 
                   project_protected ? "🔒 ON" : "🔓 OFF", 
                   global_protected ? "🔒 ON" : "🔓 OFF",
                   is_protected ? "🔒 PROTECTED" : "🔓 UNPROTECTED");
        } else {
            printf("Global: %s  →  %s\n",
                   global_protected ? "🔒 ON" : "🔓 OFF",
                   is_protected ? "🔒 PROTECTED" : "🔓 UNPROTECTED");
        }
        return 0;
    }
    
    if (!is_protected) {
        return exec_real_git(argc, argv);
    }
    
    char override_cmd[64];
    const char *effective_cmd = argv[1];
    if (!is_exception(argc, argv) && get_override(argv[1], override_cmd, sizeof(override_cmd))) {
        printf("↹ Override: git %s → git %s\n", argv[1], override_cmd);
        if (in_repo) log_overriden(argv[1], override_cmd, repo_path);
        effective_cmd = override_cmd;
        argv[1] = override_cmd;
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