#include "source/shell.h"
#include "drivers/framebuffer.h"
#include "drivers/input.h"
#include "drivers/io.h"

#define LINE_SIZE 128
#define OS_VERSION "tinyOS version 0.1"

struct command {
    const char *name;
    const char *help;
    void (*function)(char *args);
};

static void cmd_help(char *args);
static void cmd_echo(char *args);
static void cmd_clear(char *args);
static void cmd_version(char *args);
static void cmd_colour(char *args);
static void cmd_add(char *args);
static void cmd_shutdown(char *args);

static struct command commands[] = {
    { "help",     "show this list",                    cmd_help },
    { "echo",     "echo [text]  print the text",       cmd_echo },
    { "clear",    "clear the screen",                  cmd_clear },
    { "version",  "show the OS version",               cmd_version },
    { "colour",   "colour [green|red|yellow|white]",   cmd_colour },
    { "add",      "add [a] [b]  add two numbers",      cmd_add },
    { "shutdown", "turn the machine off",              cmd_shutdown },
};

#define COMMAND_COUNT (sizeof(commands) / sizeof(commands[0]))

static unsigned char text_colour = FB_LIGHT_GREEN;

static int str_equal(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static char *skip_spaces(char *s)
{
    while (*s == ' ') {
        s++;
    }
    return s;
}

static int parse_int(char **s, int *result)
{
    char *p = skip_spaces(*s);
    int sign = 1;
    int value = 0;
    int digits = 0;

    if (*p == '-') {
        sign = -1;
        p++;
    }
    while (*p >= '0' && *p <= '9') {
        value = value * 10 + (*p - '0');
        p++;
        digits++;
    }
    *s = p;
    *result = value * sign;
    return digits > 0;
}

static void cmd_help(char *args)
{
    unsigned int i;
    (void) args;

    fb_write_string("Commands:\n");
    for (i = 0; i < COMMAND_COUNT; i++) {
        fb_write_string("  ");
        fb_write_string(commands[i].name);
        fb_write_string(" - ");
        fb_write_string(commands[i].help);
        fb_write_string("\n");
    }
}

static void cmd_echo(char *args)
{
    fb_write_string(args);
    fb_write_string("\n");
}

static void cmd_clear(char *args)
{
    (void) args;
    fb_clear();
}

static void cmd_version(char *args)
{
    (void) args;
    fb_write_string(OS_VERSION);
    fb_write_string("\n");
}

static void cmd_colour(char *args)
{
    if (str_equal(args, "green")) {
        text_colour = FB_LIGHT_GREEN;
    } else if (str_equal(args, "red")) {
        text_colour = FB_LIGHT_RED;
    } else if (str_equal(args, "yellow")) {
        text_colour = FB_YELLOW;
    } else if (str_equal(args, "white")) {
        text_colour = FB_WHITE;
    } else {
        fb_write_string("Usage: colour [green|red|yellow|white]\n");
        return;
    }
    fb_set_colour(text_colour, FB_BLACK);
    fb_write_string("Colour changed.\n");
}

static void cmd_add(char *args)
{
    int a;
    int b;

    if (!parse_int(&args, &a) || !parse_int(&args, &b)) {
        fb_write_string("Usage: add [a] [b]\n");
        return;
    }
    fb_write_int(a);
    fb_write_string(" + ");
    fb_write_int(b);
    fb_write_string(" = ");
    fb_write_int(a + b);
    fb_write_string("\n");
}

static void cmd_shutdown(char *args)
{
    (void) args;
    fb_write_string("Shutting down. Bye!\n");
    outw(0x604, 0x2000);
    fb_write_string("It is now safe to close qemu.\n");
    __asm__ volatile ("cli");
    while (1) {
        __asm__ volatile ("hlt");
    }
}

static void run_command(char *line)
{
    char *name;
    char *args;
    unsigned int i;

    name = skip_spaces(line);
    if (*name == '\0') {
        return;
    }

    args = name;
    while (*args != ' ' && *args != '\0') {
        args++;
    }
    if (*args == ' ') {
        *args = '\0';
        args = skip_spaces(args + 1);
    }

    for (i = 0; i < COMMAND_COUNT; i++) {
        if (str_equal(name, commands[i].name)) {
            commands[i].function(args);
            return;
        }
    }

    fb_set_colour(FB_LIGHT_RED, FB_BLACK);
    fb_write_string("Unknown command: ");
    fb_write_string(name);
    fb_write_string(". Type help to see the commands.\n");
}

void shell_run(void)
{
    char line[LINE_SIZE];

    while (1) {
        fb_set_colour(FB_LIGHT_CYAN, FB_BLACK);
        fb_write_string("myos> ");
        fb_set_colour(text_colour, FB_BLACK);
        readline(line, LINE_SIZE);
        run_command(line);
    }
}
