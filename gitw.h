#ifndef GITW_H
#define GITW_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <ctype.h>
#include <time.h>

#define VERSION "2.3.0"
#define REAL_GIT "/usr/lib/.git-real/git"
#define RULES_DIR "/.config/gitw"

// ============================================================================
// Rule Node (for allow/block lists)
// ============================================================================

typedef struct RuleNode {
char command[64];
int allowed;
struct RuleNode *next;
} RuleNode;

// ============================================================================
// Override Node (command substitution)
// ============================================================================

typedef struct OverrideNode {
char from_cmd[64];
char to_cmd[64];
struct OverrideNode *next;
} OverrideNode;

// ============================================================================
// Message Node (custom output messages)
// ============================================================================

typedef struct MessageNode {
char command[64];
char message[256];
int append;
struct MessageNode *next;
} MessageNode;

// ============================================================================
// Suffix Node (auto-append arguments)
// ============================================================================

typedef struct SuffixNode {
char command[64];
char suffix[128];
int is_global;
struct SuffixNode *next;
} SuffixNode;

// ============================================================================
// Exception Node (override bypass patterns)
// ============================================================================

typedef struct ExceptionNode {
char pattern[128];
struct ExceptionNode *next;
} ExceptionNode;

// ============================================================================
// Core Functions
// ============================================================================

int exec_real_git(int argc, char **argv);
int find_git_dir(char *buf, size_t bufsize);
int find_repo_root(char *buf, size_t bufsize);
int is_dangerous_command(const char *cmd, const char *repo_path);
void ensure_dir(const char *path);
void get_rules_path(char *buf, size_t bufsize);
int install_wrapper(void);
int uninstall_wrapper(void);
char *strip_ai_attribution(const char *message);
int should_strip_line(const char *line);

// ============================================================================
// Protection (project: stored in .git/gitw.cfg as protect:0/1)
// ============================================================================

int get_protection_status(const char *repo_path);
void set_protection(const char *repo_path, int protected);

// ============================================================================
// Rule Management — Global
// ============================================================================

void load_rules(const char *path, RuleNode **head);
void save_rules(const char *path, RuleNode *head);
void free_rules(RuleNode *head);
int is_command_allowed(const char *cmd);
void add_rule(const char *cmd, int allowed);
void list_rules(void);
void reset_rules(void);

// ============================================================================
// Rule Management — Project
// ============================================================================

int is_command_allowed_project(const char *cmd, const char *repo_path);
void add_project_rule(const char *cmd, int allowed, const char *repo_path);
void list_project_rules(const char *repo_path);

// ============================================================================
// Default Blocked Commands
// ============================================================================

void load_blocked_config(RuleNode **head);
int is_default_blocked(const char *cmd);

// ============================================================================
// Override Management — Global
// ============================================================================

void load_overrides(const char *path, OverrideNode **head);
void save_overrides(const char *path, OverrideNode *head);
void free_overrides(OverrideNode *head);
int get_override(const char *cmd, char *out, size_t out_size);
void add_override(const char *from, const char *to);
void list_overrides(void);
void reset_overrides(void);

// ============================================================================
// Override Management — Project
// ============================================================================

int get_override_project(const char *cmd, char *out, size_t out_size, const char *repo_path);
void add_override_project(const char *from, const char *to, const char *repo_path);
void list_project_overrides(const char *repo_path);
void reset_project_overrides(const char *repo_path);

// ============================================================================
// Exception Management — Global
// ============================================================================

void load_exceptions(const char *path, ExceptionNode **head);
void save_exceptions(const char *path, ExceptionNode *head);
void free_exceptions(ExceptionNode *head);
int is_exception(int argc, char **argv);
void add_exception(const char *pattern);
void remove_exception(const char *pattern);
void list_exceptions(void);
void reset_exceptions(void);

// ============================================================================
// Exception Management — Project
// ============================================================================

int is_exception_project(int argc, char **argv, const char *repo_path);
void add_exception_project(const char *pattern, const char *repo_path);
void remove_exception_project(const char *pattern, const char *repo_path);
void list_project_exceptions(const char *repo_path);
void reset_project_exceptions(const char *repo_path);

// ============================================================================
// Logging
// ============================================================================

void log_command(const char *cmd, int argc, char **argv, const char *repo_path);
int is_mutable_command(const char *cmd);
void log_changes(const char *repo_path, const char *cmd);
void log_blocked(const char *cmd, const char *repo_path, const char *reason);
void log_overriden(const char *from_cmd, const char *to_cmd, const char *repo_path);

// ============================================================================
// Custom Messages
// ============================================================================

void load_messages(const char *path, MessageNode **head);
void save_messages(const char *path, MessageNode *head);
void free_messages(MessageNode *head);
int get_message(const char *cmd, char *out, size_t out_size, int *append);
void add_message(const char *cmd, const char *message, int append);
void list_messages(void);
void reset_messages(void);

// ============================================================================
// Custom Block/Help Messages
// ============================================================================

int load_block_message(char *out, size_t out_size);
void show_blocked_message(const char *cmd, const char *reason);
int load_help_message(char *out, size_t out_size);
void show_custom_help(void);

// ============================================================================
// Suffix Management
// ============================================================================

void load_suffixes(const char *path, SuffixNode **head);
void save_suffixes(const char *path, SuffixNode *head);
void free_suffixes(SuffixNode *head);
void get_suffix(const char *cmd, char *out, size_t out_size);
void add_suffix(const char *cmd, const char *suffix);
void remove_suffix(const char *cmd);
void list_suffixes(void);
void reset_suffixes(void);

// ============================================================================
// View Logs
// ============================================================================

void view_log_file(const char *filename, const char *description, const char *filter);

// ============================================================================
// AI Attribution Patterns
// ============================================================================

extern const char *strip_patterns[];

// ============================================================================
// Default Blocked Commands List
// ============================================================================

extern const char *default_blocked[];

#endif // GITW_H
