# gitw - Git Wrapper with Protection System

A git wrapper that provides command protection, logging, overrides, and customization for dangerous git operations.

## Features

- **Command Protection** - Block dangerous commands like `checkout`, `reset`, `rebase`, `stash`, `clean`
- **Rule System** - Global and per-project rules to allow/block specific commands
- **Command Override** - Substitute one git command for another
- **Custom Messages** - Replace or append output for any command
- **Auto-Append Suffixes** - Automatically add arguments to commands
- **AI Attribution Stripping** - Remove Co-authored-by lines from commit messages
- **Comprehensive Logging** - Track all git commands and changes

## Installation

```bash
# Build
clang -o gitw gitw_main.c rules.c override.c log.c message.c suffix.c gitw.c

# Install (requires root)
sudo ./gitw --install
```

## Uninstallation

```bash
sudo ./gitw --uninstall
```

## Usage

### Protection Commands

```bash
git protect on       # Enable protection
git protect off      # Disable protection
git stat             # Show protection status
```

### Rule Management

```bash
# Global rules (~/.config/gitw/rules)
git rules add <cmd>          # Allow command globally
git rules block <cmd>        # Block command globally
git rules list               # List all rules
git rules reset              # Reset global rules

# Project rules (.git/gitw.cfg)
git rules project add <cmd>      # Allow for this project
git rules project block <cmd>    # Block for this project
git rules project list           # List project rules
git rules project reset          # Reset project rules
```

### Command Override

```bash
git override add <from> <to>   # Replace <from> with <to>
git override list              # Show all overrides
git override reset            # Reset overrides
```

### Override Exceptions

Override patterns that bypass command substitution:

```bash
git exceptions add "<regex>"    # Add exception (regex pattern)
git exceptions remove "<regex>" # Remove exception
git exceptions list             # List all exceptions
git exceptions reset            # Reset all exceptions
```

Example:
```bash
git override add checkout stash        # checkout → stash
git exceptions add 'checkout --theirs' # but --theirs/--ours bypasses override
git exceptions add 'checkout --ours'
git checkout HEAD                       # overridden to stash
git checkout --theirs file.txt          # runs real checkout
```

### Custom Messages

```bash
# Replace command output
git message <cmd> "<message>"

# Append to command output
git message-append <cmd> "<message>"

git message list              # Show all messages
git message reset             # Reset messages
```

### Auto-Append Suffixes

```bash
# Add suffix to specific command
git suffix add <cmd> <suffix>

# Global suffix for all commands
git suffix add --global <suffix>

git suffix list                # List all suffixes
git suffix remove <cmd>       # Remove suffix
git suffix reset             # Reset all suffixes
```

### Custom Block/Help Messages

```bash
# Set custom block message
git block-message set <message>

# Show current block message
git block-message

# Reset to default
git block-message reset

# Same for help message
git help-message set <message>
git help-message
git help-message reset
```

### View Logs

```bash
git viewlog         # View git command log
git viewchanged     # View changes log
git viewblocked     # View blocked commands log
git viewoverriden   # View overridden commands log
```

## Default Blocked Commands

The following commands are blocked by default:
- `checkout`
- `reset`
- `rebase`
- `switch`
- `restore`
- `stash`
- `clean`

## Configuration Files

| File | Location | Description |
|------|----------|-------------|
| Global rules | `~/.config/gitw/rules` | Global allow/block rules |
| Project rules | `.git/gitw.cfg` | Per-repo rules |
| Blocked config | `~/.config/gitw/blocked` | Additional blocked commands |
| Overrides | `~/.config/gitw/override` | Command substitutions |
| Messages | `~/.config/gitw/messages` | Custom output messages |
| Suffixes | `~/.config/gitw/suffix` | Auto-append arguments |
| Block message | `~/.config/gitw/block_message` | Custom block output |
| Help message | `~/.config/gitw/help_message` | Custom help text |
| Git log | `~/.config/gitw/git.log` | All command logs |
| Changes log | `~/.config/gitw/changes.log` | Mutable command changes |
| Blocked log | `~/.config/gitw/blocked.log` | Blocked command attempts |
| Override log | `~/.config/gitw/overriden.log` | Override usage logs |

## AI Attribution Stripping

When committing with `-m`, the following patterns are automatically removed:
- `Co-authored-by: Qwen-Coder`, `Co-authored-by: ChatGPT`, etc.
- `Co-authored-by: Claude`, `Co-authored-by: Claude-Code`
- `Co-authored-by: GPT-4`, `Co-authored-by: OpenAI`
- `Co-authored-by: Sisyphus`, `Co-authored-by: Gemini`
- `Co-authored-by: DeepSeek`, `Ultraworked`
- Emoji: `🤖` and phrases like `generated by AI`, `AI-generated`

## File Structure

```
gitw/
├── gitw.h           # Header with all declarations
├── gitw_main.c      # Core functions, install, help
├── gitw.c           # Main entry point
├── rules.c          # Rule management
├── override.c       # Command substitution
├── log.c            # Logging functions
├── message.c        # Custom messages
├── suffix.c         # Auto-append suffixes
└── gitw_monolithic.c  # Original unsplit version
```

## Building

```bash
clang -o gitw gitw_main.c rules.c override.c log.c message.c suffix.c gitw.c
```

Requires: C99 or later

## Version

2.3.0