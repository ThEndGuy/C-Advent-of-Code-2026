#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NOB_IMPLEMENTATION
#include "nob.h"

void add_compiler(Cmd *cmd) {
    cmd_append(cmd, "gcc");
}

void add_cflags(Cmd *cmd) {
    cmd_append(cmd, "-Wall");
    cmd_append(cmd, "-Wextra");
    cmd_append(cmd, "-pedantic");
    cmd_append(cmd, "-Wno-discarded-qualifiers");
    cmd_append(cmd, "-ggdb");
}

void add_deps(Cmd *cmd) {
    return;
}

#define DBG(fmt, var) printf(#var" = "fmt"\n", var)

void usage(const char* program_name) {
    printf("Usage:\n");
    printf("  %s build <number>|all\n", program_name);
    printf("    - Builds that day's file or ALL files\n");
    printf("  %s run <number>\n", program_name);
    printf("    - Builds and runs that day's file\n");
    printf("  %s dbg <number>\n", program_name);
    printf("    - Opens it with gf2\n");
}

bool build_file(char *file) {

    if (strcmp(file, "all") == 0) {
        assert(false && "Building all is not implemented yet");
    }

    char *dir = temp_sprintf("day%s", file);
    char *file_w_ext = temp_sprintf("%s/%s.c", dir, file);
    char *output = temp_sprintf("%s/%s", dir, dir);
    mkdir_if_not_exists(dir);

    Cmd cmd = {0};
    add_compiler(&cmd);
    add_cflags(&cmd);
    add_deps(&cmd);
    cmd_append(&cmd, "-o");
    cmd_append(&cmd, output);
    cmd_append(&cmd, file_w_ext);
    bool result;

    if (!cmd_run(&cmd)) return_defer(false);
    return_defer(true);

defer:
    cmd_free(cmd);
    return result;
}

bool run_file(char *file) {
    if (strcmp(file, "all") == 0) {
        nob_log(NOB_ERROR, "Running with `all` is not available. Use `all` only when building");
        return false;
    }
    if (!build_file(file)) return false;
    Cmd cmd = {0};

    char *exec_cmd = temp_sprintf("./day%s", file);
    set_current_dir(exec_cmd);
    nob_log(NOB_INFO, "CMD: cd %s", exec_cmd);


    bool result;
    cmd_append(&cmd, exec_cmd);
    if (!cmd_run(&cmd)) return_defer(false);
    return_defer(true);

defer:
    cmd_free(cmd);
    return result;
}

bool dbg_file(char *file) {
    if (strcmp(file, "all") == 0) {
        nob_log(NOB_ERROR, "Running with `all` is not available. Use `all` only when building");
        return false;
    }

    if (!build_file(file)) return false;
    Cmd cmd = {0};
    char *exec_cmd = temp_sprintf("./day%s", file);
    set_current_dir(exec_cmd);
    nob_log(NOB_INFO, "CMD: cd %s", exec_cmd);
    cmd_append(&cmd, "gf2");
    cmd_append(&cmd, exec_cmd);
    if (!cmd_run(&cmd)) return false;
    return true;

}

int main(int argc, char** argv) {

    char *nob_path = temp_running_executable_path();
    argv[0] = nob_path;

    char *nob_dir_path = temp_dir_name(nob_path);
    if (!set_current_dir(nob_dir_path)) {
        nob_log(NOB_ERROR, "Couldn't change the directory to %s\n", nob_dir_path);
        exit(1);
    }

    NOB_GO_REBUILD_URSELF(argc, argv);


    char *full_program_name = shift(argv, argc);
    const char *program_name = path_name(full_program_name);

    if (argc <= 0) {
        usage(program_name);
        nob_log(NOB_ERROR, "Please provide a command\n");
        exit(1);
    }

    char *flag = shift(argv, argc);
    if (argc <= 0) {
        usage(program_name);
        nob_log(NOB_ERROR, "Please provide a specific file (1-...) or `all`\n");
        exit(1);
    }

    char *file = shift(argv, argc);

    if (strcmp(flag, "build") == 0) {
        build_file(file);
    } else if (strcmp(flag, "run") == 0) {
        run_file(file);
    } else if (strcmp(flag, "dbg") == 0) {
        dbg_file(file);
    } else {
        usage(program_name);
        nob_log(NOB_ERROR, "Invalid command %s\n", flag);
        exit(1);
    }
}
